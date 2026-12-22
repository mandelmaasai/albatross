#include "machine.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QStorageInfo>
#include <QSysInfo>

#include <cstdint>

#ifdef Q_OS_MACOS
#include <sys/sysctl.h>
#endif

namespace {

#ifndef Q_OS_MACOS
QString firstLine(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readLine()).trimmed();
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
    const QString serial = firstLine(QStringLiteral("/sys/class/dmi/id/product_serial"));
    m_serial = placeholder(serial) ? QString() : serial;
#endif
    const QStorageInfo disk(QDir::homePath());
    m_disk = disk.isValid() ? disk.bytesTotal() : 0;
}
