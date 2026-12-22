#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

// How far a program that installs has come, from what it writes while it works.
namespace progress {

// Takes the whole lines out of "rest", which keeps what is not finished.
inline QList<QByteArray> lines(QByteArray &rest, const QByteArray &more)
{
    rest += more;
    QList<QByteArray> result;
    for (qsizetype end = rest.indexOf('\n'); end >= 0; end = rest.indexOf('\n')) {
        result.append(rest.left(end));
        rest.remove(0, end + 1);
    }
    return result;
}

// The last line in what was written that says something to whoever uses it,
// which is what went wrong: not one of those that tell how far it has come.
inline QString lastWords(const QString &output)
{
    const QStringList all = output.split(u'\n', Qt::SkipEmptyParts);
    for (auto it = all.crbegin(); it != all.crend(); ++it) {
        if (!it->startsWith(u"progress ") && !it->startsWith(u"dlstatus:")
            && !it->startsWith(u"pmstatus:") && !it->startsWith(u"part "))
            return *it;
    }
    return {};
}

// What apt writes with APT::Status-Fd, as one number from 0 to 100: fetching is
// the first half and installing the second. -1 for any other line.
inline int fromApt(const QByteArray &line)
{
    const bool fetching = line.startsWith("dlstatus:");
    if (!fetching && !line.startsWith("pmstatus:"))
        return -1;
    const QList<QByteArray> fields = line.split(':');
    // A package can be named with its processor, "name:amd64", before the number.
    for (qsizetype i = 2; i < fields.size(); ++i) {
        bool ok = false;
        const double part = fields.at(i).toDouble(&ok);
        if (ok)
            return int((fetching ? 0 : 50) + qBound(0.0, part, 100.0) / 2);
    }
    return -1;
}

// "progress 45", which Albatross's own programs write. -1 for any other line.
inline int own(const QByteArray &line)
{
    if (!line.startsWith("progress "))
        return -1;
    bool ok = false;
    const int percent = line.mid(9).trimmed().toInt(&ok);
    return ok ? qBound(0, percent, 100) : -1;
}

} // namespace progress
