#include "machine.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStorageInfo>
#include <QSysInfo>

#include <cstdint>

#ifdef Q_OS_MACOS
#include <sys/sysctl.h>
#endif

namespace {

#ifndef Q_OS_MACOS
// The serial number, as systemd-hostnamed gives it to a profile that a polkit
// rule lets (distro/package/network.rules). Linux lets only root read the file,
// so that no program, an app from Flathub neither, gets it by itself.
QString hardwareSerial()
{
    QDBusMessage ask = QDBusMessage::createMethodCall(
            QStringLiteral("org.freedesktop.hostname1"), QStringLiteral("/org/freedesktop/hostname1"),
            QStringLiteral("org.freedesktop.hostname1"), QStringLiteral("GetHardwareSerial"));
    // Without asking for a password: the rule says yes, or it is not shown.
    ask.setInteractiveAuthorizationAllowed(false);
    const QDBusReply<QString> reply = QDBusConnection::systemBus().call(ask, QDBus::Block, 2000);
    return reply.isValid() ? reply.value().trimmed() : QString();
}

// The value after "key:" in a file such as /proc/cpuinfo, or "".
QString field(const QString &path, const QString &key)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    // Read whole: the files in /proc say that they are empty, so atEnd() is true
    // before anything has been read.
    const QStringList lines = QString::fromUtf8(file.readAll()).split(u'\n');
    for (const QString &line : lines) {
        const qsizetype colon = line.indexOf(u':');
        if (colon > 0 && line.left(colon).trimmed() == key)
            return line.mid(colon + 1).trimmed();
    }
    return {};
}

// Makers who do not fill in the serial number write something like this instead.
bool placeholder(const QString &serial)
{
    static const QRegularExpression filler(
        QStringLiteral("^(0+|x+|none|default string|not specified|not applicable|"
                       "to be filled.*|system serial number|chassis serial number|"
                       "serial number|0123456789|123456789|n/a)$"),
        QRegularExpression::CaseInsensitiveOption);
    return serial.isEmpty() || filler.match(serial).hasMatch();
}
#else
QByteArray sysctlText(const char *name)
{
    size_t size = 0;
    if (sysctlbyname(name, nullptr, &size, nullptr, 0) != 0 || size == 0)
        return {};
    QByteArray text(qsizetype(size), '\0');
    if (sysctlbyname(name, text.data(), &size, nullptr, 0) != 0)
        return {};
    return text.left(qsizetype(qstrnlen(text.constData(), size)));
}
#endif

} // namespace

QString Machine::tidy(QString processor)
{
    static const QRegularExpression marks(QStringLiteral("\\((R|TM|tm|r)\\)"));
    static const QRegularExpression speed(QStringLiteral("\\s*@.*$"));
    static const QRegularExpression words(
        QStringLiteral("\\b(CPU|Processor|\\d+-Core)\\b"), QRegularExpression::CaseInsensitiveOption);
    processor.remove(marks);
    processor.remove(speed);
    processor.remove(words);
    return processor.simplified();
}

qint64 Machine::ownDisk(const QString &blocks, const QString &stick)
{
    static const QRegularExpression notDisks(QStringLiteral("^(loop|ram|zram|sr|dm-|md)"));
    qint64 largest = 0;
    const QStringList names = QDir(blocks).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &name : names) {
        const QString folder = blocks + u'/' + name;
        if (notDisks.match(name).hasMatch() || name == stick
            || (!stick.isEmpty() && QFileInfo::exists(folder + u'/' + stick)))
            continue;
        QFile removable(folder + QStringLiteral("/removable"));
        if (removable.open(QIODevice::ReadOnly) && removable.readAll().trimmed() == "1")
            continue;
        QFile size(folder + QStringLiteral("/size"));
        if (!size.open(QIODevice::ReadOnly))
            continue;
        // In parts of 512 bytes, whatever the disk's own.
        largest = qMax(largest, size.readAll().trimmed().toLongLong() * 512);
    }
    return largest;
}

Machine::Machine(QObject *parent)
    : QObject(parent)
    , m_name(QSysInfo::machineHostName())
{
#ifdef Q_OS_MACOS
    std::int64_t bytes = 0;
    size_t size = sizeof bytes;
    if (sysctlbyname("hw.memsize", &bytes, &size, nullptr, 0) == 0)
        m_memory = bytes;
    m_processor = tidy(QString::fromUtf8(sysctlText("machdep.cpu.brand_string")));
#else
    // In kB. A little of it is kept by the computer itself before Linux starts.
    m_memory = field(QStringLiteral("/proc/meminfo"), QStringLiteral("MemTotal"))
                   .section(u' ', 0, 0).toLongLong() * 1024;
    m_processor = tidy(field(QStringLiteral("/proc/cpuinfo"), QStringLiteral("model name")));
    const QString serial = hardwareSerial();
    m_serial = placeholder(serial) ? QString() : serial;
#endif
    // live-boot puts the stick there. ALBATROSS_FROM_STICK is for the tests.
    const QString medium = QStringLiteral("/run/live/medium");
    m_fromStick = qEnvironmentVariableIsSet("ALBATROSS_FROM_STICK")
                      ? qEnvironmentVariableIntValue("ALBATROSS_FROM_STICK") != 0
                      : QFileInfo::exists(medium);
    if (m_fromStick) {
        // The home folder is then in memory, so its size says nothing of the disk.
        const QString stick = QString::fromUtf8(QStorageInfo(medium).device()).section(u'/', -1);
        m_disk = ownDisk(QStringLiteral("/sys/block"), stick);
        return;
    }
    const QStorageInfo disk(QDir::homePath());
    m_disk = disk.isValid() ? disk.bytesTotal() : 0;
}

QString Machine::firewall()
{
    const QString systemd = QStringLiteral("org.freedesktop.systemd1");
    QDBusMessage unit = QDBusMessage::createMethodCall(systemd, QStringLiteral("/org/freedesktop/systemd1"),
                                                       QStringLiteral("org.freedesktop.systemd1.Manager"),
                                                       QStringLiteral("GetUnit"));
    unit << QStringLiteral("albatross-firewall.service");
    const QDBusReply<QDBusObjectPath> path = QDBusConnection::systemBus().call(unit, QDBus::Block, 2000);
    if (!path.isValid()) {
        // Not loaded, as a unit that is neither running nor wanted.
        return path.error().name() == QLatin1String("org.freedesktop.systemd1.NoSuchUnit")
                ? QStringLiteral("off") : QString();
    }
    QDBusMessage state = QDBusMessage::createMethodCall(systemd, path.value().path(),
                                                        QStringLiteral("org.freedesktop.DBus.Properties"),
                                                        QStringLiteral("Get"));
    state << QStringLiteral("org.freedesktop.systemd1.Unit") << QStringLiteral("ActiveState");
    const QDBusReply<QDBusVariant> active = QDBusConnection::systemBus().call(state, QDBus::Block, 2000);
    if (!active.isValid())
        return {};
    return active.value().variant().toString() == QLatin1String("active") ? QStringLiteral("on")
                                                                         : QStringLiteral("off");
}
