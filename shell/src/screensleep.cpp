#include "screensleep.h"

#include <QStandardPaths>

namespace {

QString program(const char *variable, const char *name)
{
    const QString own = qEnvironmentVariable(variable);
    return own.isEmpty() ? QStandardPaths::findExecutable(QString::fromLatin1(name)) : own;
}

QString swayidle() { return program("ALBATROSS_SWAYIDLE", "swayidle"); }

}

ScreenSleep::ScreenSleep(QObject *parent) : QObject(parent) {}

ScreenSleep::~ScreenSleep()
{
    stop();
    if (m_dark)
        screen(true);
}

bool ScreenSleep::available()
{
    // Only under Wayland, where the compositor tells; the tests say so themselves.
    return !swayidle().isEmpty()
           && (qEnvironmentVariableIsSet("ALBATROSS_SWAYIDLE") || qEnvironmentVariableIsSet("WAYLAND_DISPLAY"));
}

void ScreenSleep::setMinutes(int minutes)
{
    minutes = qMax(0, minutes);
    if (minutes == m_minutes)
        return;
    m_minutes = minutes;
    emit minutesChanged();
    restart();
}

void ScreenSleep::stop()
{
    if (!m_watch)
        return;
    m_watch->disconnect(this);
    m_watch->kill();
    m_watch->waitForFinished(1000);
    delete m_watch;
    m_watch = nullptr;
}

void ScreenSleep::restart()
{
    stop();
    if (m_minutes == 0 || !available())
        return;
    m_watch = new QProcess(this);
    m_watch->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    // swayidle runs the words through sh; what they print comes here.
    connect(m_watch, &QProcess::readyReadStandardOutput, this, [this] {
        m_line += m_watch->readAllStandardOutput();
        int end;
        while ((end = m_line.indexOf('\n')) >= 0) {
            const QByteArray word = m_line.left(end).trimmed();
            m_line.remove(0, end + 1);
            if (word == "idle" && !m_dark) {
                m_dark = true;
                emit idle();
                screen(false);
            } else if (word == "resume" && m_dark) {
                m_dark = false;
                screen(true);
                emit resumed();
            }
        }
    });
    m_watch->start(swayidle(), {QStringLiteral("timeout"), QString::number(m_minutes * 60),
                                QStringLiteral("echo idle"), QStringLiteral("resume"),
                                QStringLiteral("echo resume")});
}

void ScreenSleep::screen(bool on)
{
    const QString wlopm = program("ALBATROSS_WLOPM", "wlopm");
    if (!wlopm.isEmpty())
        QProcess::startDetached(wlopm, {on ? QStringLiteral("--on") : QStringLiteral("--off"),
                                        QStringLiteral("*")});
}
