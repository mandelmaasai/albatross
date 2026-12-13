#include "zip.h"

#include <QtEndian>

#include <zlib.h>

namespace {

constexpr quint32 localMark = 0x04034b50;
constexpr quint32 centralMark = 0x02014b50;
constexpr quint32 endMark = 0x06054b50;
constexpr qsizetype mostUnpacked = 48 * 1024 * 1024;

void put16(QByteArray &to, quint16 value)
{
    char bytes[2];
    qToLittleEndian(value, bytes);
    to.append(bytes, 2);
}

void put32(QByteArray &to, quint32 value)
{
    char bytes[4];
    qToLittleEndian(value, bytes);
    to.append(bytes, 4);
}

quint16 get16(const QByteArray &from, qsizetype at)
{
    return qFromLittleEndian<quint16>(from.constData() + at);
}

quint32 get32(const QByteArray &from, qsizetype at)
{
    return qFromLittleEndian<quint32>(from.constData() + at);
}

quint32 checksumOf(const QByteArray &data)
{
    return crc32(0, reinterpret_cast<const Bytef *>(data.constData()), uInt(data.size()));
}

// Raw deflate, without the zlib header, as zip files have it.
QByteArray deflated(const QByteArray &data)
{
    z_stream stream = {};
    if (deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED, -MAX_WBITS, 8,
                     Z_DEFAULT_STRATEGY) != Z_OK)
        return QByteArray();
    QByteArray result(qsizetype(deflateBound(&stream, uLong(data.size()))), Qt::Uninitialized);
    stream.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(data.constData()));
    stream.avail_in = uInt(data.size());
    stream.next_out = reinterpret_cast<Bytef *>(result.data());
    stream.avail_out = uInt(result.size());
    const bool done = deflate(&stream, Z_FINISH) == Z_STREAM_END;
    result.truncate(qsizetype(stream.total_out));
    deflateEnd(&stream);
    return done ? result : QByteArray();
}

} // namespace

QByteArray Zip::write(const QList<File> &files)
{
    QByteArray result;
    QByteArray directory;
    for (const File &file : files) {
        const QByteArray name = file.name.toUtf8();
        QByteArray packed = deflated(file.data);
        const bool stored = packed.isNull() || packed.size() >= file.data.size();
        if (stored)
            packed = file.data;

        // The part that the local header and the directory have in common.
        QByteArray shared;
        put16(shared, 20);           // version needed
        put16(shared, 0x0800);       // names are UTF-8
        put16(shared, stored ? 0 : 8);
        put16(shared, 0);            // time
        put16(shared, 0x0021);       // date: 1 January 1980
        put32(shared, checksumOf(file.data));
        put32(shared, quint32(packed.size()));
        put32(shared, quint32(file.data.size()));
        put16(shared, quint16(name.size()));
        put16(shared, 0);            // no extra field

        const quint32 offset = quint32(result.size());
        put32(result, localMark);
        result += shared + name + packed;

        put32(directory, centralMark);
        put16(directory, 20);        // version made by
        directory += shared;
        put16(directory, 0);         // comment
        put16(directory, 0);         // disk
        put16(directory, 0);         // internal attributes
        put32(directory, 0);         // external attributes
        put32(directory, offset);
        directory += name;
    }

    const quint32 start = quint32(result.size());
    result += directory;
    put32(result, endMark);
    put16(result, 0);
    put16(result, 0);
    put16(result, quint16(files.size()));
    put16(result, quint16(files.size()));
    put32(result, quint32(directory.size()));
    put32(result, start);
    put16(result, 0);
    return result;
}

Zip::Reader::Reader(const QByteArray &bytes)
    : m_bytes(bytes)
    , m_budget(mostUnpacked)
{
    // The end record is last, but may be followed by a comment.
    qsizetype end = -1;
    for (qsizetype at = bytes.size() - 22; at >= 0 && at >= bytes.size() - 22 - 65535; --at) {
        if (get32(bytes, at) == endMark) {
            end = at;
            break;
        }
    }
    if (end < 0)
        return;

    const int count = get16(bytes, end + 10);
    qsizetype at = get32(bytes, end + 16);
    for (int i = 0; i < count; ++i) {
        if (at < 0 || at + 46 > bytes.size() || get32(bytes, at) != centralMark) {
            m_entries.clear();
            return;
        }
        const quint16 flags = get16(bytes, at + 8);
        const quint16 nameLength = get16(bytes, at + 28);
        Entry entry;
        entry.method = get16(bytes, at + 10);
        entry.checksum = get32(bytes, at + 16);
        entry.packed = get32(bytes, at + 20);
        entry.size = get32(bytes, at + 24);
        entry.offset = get32(bytes, at + 42);
        // Encrypted files are left out.
        if (!(flags & 1) && at + 46 + nameLength <= bytes.size())
            m_entries.insert(QString::fromUtf8(bytes.mid(at + 46, nameLength)), entry);
        at += 46 + nameLength + get16(bytes, at + 30) + get16(bytes, at + 32);
    }
}

QByteArray Zip::Reader::read(const QString &name) const
{
    const auto found = m_entries.constFind(name);
    if (found == m_entries.constEnd())
        return QByteArray();
    const Entry &entry = *found;
    const qsizetype header = entry.offset;
    if (header + 30 > m_bytes.size() || get32(m_bytes, header) != localMark)
        return QByteArray();
    const qsizetype data = header + 30 + get16(m_bytes, header + 26) + get16(m_bytes, header + 28);
    if (data + qsizetype(entry.packed) > m_bytes.size() || qsizetype(entry.size) > m_budget)
        return QByteArray();

    QByteArray result;
    if (entry.method == 0 && entry.packed == entry.size) {
        result = m_bytes.mid(data, entry.size);
    } else if (entry.method == 8) {
        result = QByteArray(qsizetype(entry.size) + 1, Qt::Uninitialized);
        z_stream stream = {};
        if (inflateInit2(&stream, -MAX_WBITS) != Z_OK)
            return QByteArray();
        stream.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(m_bytes.constData() + data));
        stream.avail_in = entry.packed;
        stream.next_out = reinterpret_cast<Bytef *>(result.data());
        stream.avail_out = uInt(result.size());
        const bool done = inflate(&stream, Z_FINISH) == Z_STREAM_END
                && stream.total_out == entry.size;
        inflateEnd(&stream);
        if (!done)
            return QByteArray();
        result.truncate(entry.size);
    } else {
        return QByteArray();
    }
    if (checksumOf(result) != entry.checksum)
        return QByteArray();
    m_budget -= result.size();
    // Empty rather than null, as the file is there.
    return result.isNull() ? QByteArray("") : result;
}
