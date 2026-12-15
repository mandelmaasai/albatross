#include "created.h"

#include <QFile>
#include <QFileInfo>

#include <sys/types.h>
#include <sys/xattr.h>

namespace {

const char attribute[] = "user.albatross.created";

}

QDateTime Created::of(const QString &path)
{
    const QByteArray name = QFile::encodeName(path);
    char value[32] = {};
#ifdef __APPLE__
    const ssize_t length = getxattr(name.constData(), attribute, value, sizeof value - 1, 0, 0);
#else
    const ssize_t length = getxattr(name.constData(), attribute, value, sizeof value - 1);
#endif
    if (length > 0) {
        bool ok = false;
        const qint64 kept = QByteArray(value, length).toLongLong(&ok);
        if (ok)
            return QDateTime::fromMSecsSinceEpoch(kept);
    }
    return QFileInfo(path).birthTime();
}

void Created::keep(const QString &path, const QDateTime &when)
{
    if (!when.isValid())
        return;
    const QByteArray name = QFile::encodeName(path);
    const QByteArray value = QByteArray::number(when.toMSecsSinceEpoch());
    // A disk without attributes only loses the date.
#ifdef __APPLE__
    setxattr(name.constData(), attribute, value.constData(), value.size(), 0, 0);
#else
    setxattr(name.constData(), attribute, value.constData(), value.size(), 0);
#endif
}
