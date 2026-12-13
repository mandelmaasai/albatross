#include "power.h"

#include <QCoreApplication>
#ifdef Q_OS_LINUX
#include <QProcess>
#else
#include "profiles.h"
#endif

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
