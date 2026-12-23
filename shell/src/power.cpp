#include "power.h"

#include <QCoreApplication>
#ifdef Q_OS_LINUX
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusUnixFileDescriptor>
#include <QProcess>
#include <unistd.h>
#else
#include "profiles.h"
#endif

#ifdef Q_OS_LINUX
namespace {
const QString login1 = QStringLiteral("org.freedesktop.login1");
const QString managerPath = QStringLiteral("/org/freedesktop/login1");
const QString manager = QStringLiteral("org.freedesktop.login1.Manager");
}
#endif

Power::~Power()
{
    readyToSleep();
}

void Power::setWatchesSleep(bool watches)
{
    if (watches == m_watchesSleep)
        return;
    m_watchesSleep = watches;
    emit watchesSleepChanged();
#ifdef Q_OS_LINUX
    QDBusConnection bus = QDBusConnection::systemBus();
    if (watches) {
        bus.connect(login1, managerPath, manager, QStringLiteral("PrepareForSleep"), this,
                    SLOT(prepareForSleep(bool)));
        holdSleep();
    } else {
        bus.disconnect(login1, managerPath, manager, QStringLiteral("PrepareForSleep"), this,
                       SLOT(prepareForSleep(bool)));
        readyToSleep();
    }
#endif
}

void Power::holdSleep()
{
#ifdef Q_OS_LINUX
    if (m_hold >= 0)
        return;
    // "delay": systemd waits until this is closed, or a few seconds at most, so
    // that nothing is kept from sleeping for long.
    QDBusMessage call = QDBusMessage::createMethodCall(login1, managerPath, manager,
                                                       QStringLiteral("Inhibit"));
    call << QStringLiteral("sleep") << QStringLiteral("Albatross")
         << QStringLiteral("The screen is locked first.") << QStringLiteral("delay");
    const QDBusReply<QDBusUnixFileDescriptor> reply =
            QDBusConnection::systemBus().call(call, QDBus::Block, 2000);
    // The reply closes its own copy.
    if (reply.isValid() && reply.value().isValid())
        m_hold = ::dup(reply.value().fileDescriptor());
#endif
}

void Power::readyToSleep()
{
#ifdef Q_OS_LINUX
    if (m_hold >= 0) {
        ::close(m_hold);
        m_hold = -1;
    }
#endif
}

void Power::prepareForSleep(bool starting)
{
    if (starting)
        emit sleeping();
    else
        holdSleep();
}

bool Power::pretending(const QString &what)
{
    emit asked(what);
    return qEnvironmentVariable("ALBATROSS_POWER") == QLatin1String("pretend");
}

void Power::shutDown()
{
    if (pretending(QStringLiteral("poweroff")))
        return;
#ifdef Q_OS_LINUX
    QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("poweroff")});
#else
    QCoreApplication::quit();
#endif
}

void Power::restart()
{
    if (pretending(QStringLiteral("reboot")))
        return;
#ifdef Q_OS_LINUX
    QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("reboot")});
#else
    // As after a restart, nobody is logged in.
    Profiles().logOut();
    QCoreApplication::exit(Profiles::restart);
#endif
}
