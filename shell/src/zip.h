#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>

// Just enough of the zip format for DOCX and XLSX files, which are zip files
// with XML inside. Uses zlib, which Qt needs anyway.
namespace Zip {

struct File
{
    QString name;
    QByteArray data;
};

QByteArray write(const QList<File> &files);

class Reader
{
public:
    explicit Reader(const QByteArray &bytes);

    bool isValid() const { return !m_entries.isEmpty(); }
    bool has(const QString &name) const { return m_entries.contains(name); }
    // A null array if the file is missing, damaged or unreasonably large.
    QByteArray read(const QString &name) const;

private:
    struct Entry
    {
        quint32 offset = 0;
        quint32 packed = 0;
        quint32 size = 0;
        quint32 checksum = 0;
        quint16 method = 0;
    };
    QByteArray m_bytes;
    QHash<QString, Entry> m_entries;
    // How much may still be unpacked, so that a small file cannot fill the memory.
    mutable qsizetype m_budget;
};

} // namespace Zip
