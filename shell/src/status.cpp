#include "status.h"

#include <QDir>
#include <QFile>
#include <QNetworkInterface>

namespace {

// The tests keep files of their own under another root.
QString root() { return qEnvironmentVariable("ALBATROSS_SYSTEM_ROOT"); }

QString contents(const QString &path)
{
    QFile file(path);
    // Such files have no size, so they are read to their end.
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()).trimmed() : QString();
}

// The network interface that leads out, or nothing.
QString outwards()
{
    const QStringList lines = contents(root() + QLatin1String("/proc/net/route")).split(u'\n');
    for (const QString &line : lines) {
        const QStringList fields = line.split(u'\t', Qt::SkipEmptyParts);
        // Where all goes that is not for the own network, and in use.
        if (fields.size() > 3 && fields[1] == u"00000000"
            && (fields[3].toInt(nullptr, 16) & 1)) {
            return fields[0].trimmed();
        }
    }
    return {};
}

int strengthOf(const QString &interface)
{
    const QStringList lines = contents(root() + QLatin1String("/proc/net/wireless")).split(u'\n');
    for (const QString &line : lines) {
        const QStringList fields = line.simplified().split(u' ');
        if (fields.size() > 2 && fields[0] == interface + u':') {
            // The quality of the link, of 70.
            const double quality = QString(fields[2]).remove(u'.').toDouble();
            return qBound(1, 1 + static_cast<int>(quality * 3 / 70), 3);
        }
    }
    return 3;
}

// Without Linux's files, as on the Mac: any network address at all.
bool anyAddress()
{
    const QList<QHostAddress> addresses = QNetworkInterface::allAddresses();
    for (const QHostAddress &address : addresses) {
        if (address.protocol() == QAbstractSocket::IPv4Protocol && !address.isLoopback())
            return true;
    }
    return false;
}

}

Status::Status(QObject *parent) : QObject(parent)
{
    connect(&m_timer, &QTimer::timeout, this, &Status::refresh);
    m_timer.start(5000);
    refresh();
}

void Status::refresh()
{
    bool online = false, wireless = false, mains = false, plugged = false, charging = false;
    int strength = 0, charge = -1;

#ifdef Q_OS_LINUX
    constexpr bool linux = true;
#else
    const bool linux = !root().isEmpty();
#endif
    if (linux) {
        const QString interface = outwards();
        online = !interface.isEmpty();
        wireless = online
                && QDir(root() + QLatin1String("/sys/class/net/") + interface
                        + QLatin1String("/wireless")).exists();
        if (wireless)
            strength = strengthOf(interface);
    } else {
        online = anyAddress();
    }

    const QDir supplies(root() + QLatin1String("/sys/class/power_supply"));
    const QStringList names = supplies.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &name : names) {
        const QString at = supplies.filePath(name) + u'/';
        const QString type = contents(at + QLatin1String("type"));
        // A wireless mouse has a battery too, which is not the computer's.
        if (contents(at + QLatin1String("scope")) == u"Device")
            continue;
        if (type == u"Battery") {
            bool read = false;
            const int capacity = contents(at + QLatin1String("capacity")).toInt(&read);
            if (read)
                charge = qBound(0, capacity, 100);
            const QString state = contents(at + QLatin1String("status"));
            charging = state == u"Charging" || state == u"Full";
        } else if (type == u"Mains" || type == u"USB") {
            mains = true;
            plugged = plugged || contents(at + QLatin1String("online")) == u"1";
        }
    }
    const bool pluggedIn = charge < 0 || (mains ? plugged : charging);

    if (online == m_online && wireless == m_wireless && strength == m_strength
        && pluggedIn == m_pluggedIn && charge == m_charge) {
        return;
    }
    m_online = online;
    m_wireless = wireless;
    m_strength = strength;
    m_pluggedIn = pluggedIn;
    m_charge = charge;
    emit changed();
}
