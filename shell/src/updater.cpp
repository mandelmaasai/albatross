#include "updater.h"

#include "profiles.h"
#include "progress.h"

#include <QProcess>

namespace {

// The tests name a program of their own.
QString own() { return qEnvironmentVariable("ALBATROSS_UPDATER"); }

}

bool Updater::available() const { return Profiles::system() || !own().isEmpty(); }

void Updater::setState(const QString &state)
{
    m_state = state;
    emit changed();
}

void Updater::setPercent(int percent)
{
    if (m_percent == percent)
        return;
    m_percent = percent;
    emit percentChanged();
}

// Fetching Albatross is the first two fifths, and installing it the rest.
void Updater::follow(const QByteArray &line)
{
    if (line == "begun") {
        m_begun = true;
        return;
    }
    const int fetched = progress::own(line);
    const int installed = progress::fromApt(line);
    if (fetched >= 0)
        setPercent(qMax(m_percent, fetched * 2 / 5));
    else if (installed >= 0)
        setPercent(qMax(m_percent, 40 + installed * 3 / 5));
}

void Updater::check()
{
    if (m_process)
        return;
    m_problem.clear();
    m_version.clear();
    m_notes.clear();
    setState(QStringLiteral("checking"));
    run(QStringLiteral("check"));
}

void Updater::install(const QString &password)
{
    if (m_process || m_state != u"found")
        return;
    m_problem.clear();
    m_begun = false;
    setPercent(-1);
    setState(QStringLiteral("installing"));
    run(QStringLiteral("install"), password);
}

void Updater::run(const QString &command, const QString &password)
{
    QString program = own().isEmpty() ? QStringLiteral("/usr/libexec/albatross/update") : own();
    QStringList arguments{command};
    // Installing is for the administrator, which sudo lets through for this alone.
    if (command == u"install" && own().isEmpty()) {
        arguments.prepend(program);
        arguments.prepend(QStringLiteral("-n"));
        program = QStringLiteral("sudo");
    }
    m_process = new QProcess(this);
    // What apt and the like say goes on to the journal.
    m_process->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    m_written.clear();
    m_line.clear();
    connect(m_process, &QProcess::readyReadStandardOutput, this, [this] {
        const QByteArray more = m_process->readAllStandardOutput();
        m_written += more;
        const QList<QByteArray> lines = progress::lines(m_line, more);
        for (const QByteArray &line : lines)
            follow(line);
    });
    connect(m_process, &QProcess::finished, this,
            [this, command](int code, QProcess::ExitStatus status) {
                // What was written just before it ended.
                const QByteArray last = m_process->readAllStandardOutput();
                const QList<QByteArray> lines = progress::lines(m_line, last);
                for (const QByteArray &line : lines)
                    follow(line);
                const QString output = QString::fromUtf8(m_written + last);
                m_process->deleteLater();
                m_process = nullptr;
                finished(command, status == QProcess::NormalExit && code == 0, output);
            });
    connect(m_process, &QProcess::errorOccurred, this, [this, command](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        m_process->deleteLater();
        m_process = nullptr;
        finished(command, false, {});
    });
    m_process->start(program, arguments);
    if (m_process && command == u"install") {
        m_process->write(password.toUtf8() + '\n');
        m_process->closeWriteChannel();
    }
}

void Updater::finished(const QString &command, bool ok, const QString &output)
{
    const QStringList lines = output.split(u'\n', Qt::SkipEmptyParts);
    const bool begun = m_begun;
    m_begun = false;
    setPercent(-1);
    if (!ok) {
        // What is wrong comes last.
        const QString words = progress::lastWords(output);
        m_problem = words.isEmpty() ? QStringLiteral("That did not work.") : words;
        // After a wrong password one can try again.
        setState(command == u"install" ? QStringLiteral("found") : QString());
        if (begun)
            emit finishedInstalling(false);
        return;
    }
    if (command == u"install") {
        setState(QStringLiteral("installed"));
        if (begun)
            emit finishedInstalling(true);
        return;
    }
    for (const QString &line : lines) {
        if (line.startsWith(u"available "))
            m_version = line.mid(10);
        else if (line.startsWith(u"note "))
            m_notes.append(line.mid(5));
    }
    setState(m_version.isEmpty() ? QStringLiteral("current") : QStringLiteral("found"));
}
