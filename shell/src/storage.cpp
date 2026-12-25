#include "storage.h"

#include <QDir>
#include <QPointer>
#include <QStorageInfo>
#include <QThread>

#include <QFile>
#include <QFileInfo>
#include <fts.h>
#ifdef __linux__
#include <sys/sysmacros.h>
#endif
#include <set>
#include <sys/stat.h>
#include <utility>

namespace {
// Whether a block device was made by cryptsetup ("CRYPT-" begins its device-mapper uuid),
// or lies on one that was, as LVM does on an encrypted disk.
bool madeByCryptsetup(const QString &block, int depth)
{
    if (depth > 8)
        return false;
    QFile uuid(QLatin1String("/sys/block/") + block + QLatin1String("/dm/uuid"));
    if (uuid.open(QIODevice::ReadOnly) && uuid.readAll().startsWith("CRYPT-"))
        return true;
    const QStringList below = QDir(QLatin1String("/sys/block/") + block + QLatin1String("/slaves"))
                                      .entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &other : below) {
        if (madeByCryptsetup(other, depth + 1))
            return true;
    }
    return false;
}

// The device of the root folder, followed in /sys. ALBATROSS_DISK_ENCRYPTED says it for
// the tests: 1 or 0.
bool rootEncrypted()
{
    const QByteArray told = qgetenv("ALBATROSS_DISK_ENCRYPTED");
    if (!told.isEmpty())
        return told == "1";
    struct stat root;
    if (stat("/", &root) != 0)
        return false;
    const QString device = QFileInfo(QStringLiteral("/sys/dev/block/%1:%2")
                                             .arg(major(root.st_dev))
                                             .arg(minor(root.st_dev)))
                                   .canonicalFilePath();
    return !device.isEmpty() && madeByCryptsetup(QFileInfo(device).fileName(), 0);
}
} // namespace

Storage::Storage(QObject *parent)
    : QObject(parent)
    , m_encrypted(rootEncrypted())
{
}

Storage::~Storage()
{
    m_stop = true;
    if (m_thread) {
        m_thread->wait();
        delete m_thread;
    }
}

qint64 Storage::sizeOf(const QStringList &folders, const std::atomic_bool &stop)
{
    qint64 bytes = 0;
    std::set<std::pair<dev_t, ino_t>> linked;
    for (const QString &folder : folders) {
        if (!QFileInfo::exists(folder))
            continue;
        const QByteArray path = QFile::encodeName(folder);
        char *paths[] = {const_cast<char *>(path.constData()), nullptr};
        FTS *tree = fts_open(paths, FTS_PHYSICAL | FTS_NOCHDIR | FTS_XDEV, nullptr);
        if (!tree)
            continue;
        while (FTSENT *entry = fts_read(tree)) {
            if (stop)
                break;
            // A folder is met twice, and some cannot be read.
            if (entry->fts_info == FTS_DP || entry->fts_info == FTS_ERR
                || entry->fts_info == FTS_DNR || entry->fts_info == FTS_NS)
                continue;
            const struct stat *info = entry->fts_statp;
            if (!info)
                continue;
            // Files with several names are counted once.
            if (!S_ISDIR(info->st_mode) && info->st_nlink > 1
                    && !linked.insert({info->st_dev, info->st_ino}).second)
                continue;
            bytes += qint64(info->st_blocks) * 512;
        }
        fts_close(tree);
    }
    return bytes;
}

void Storage::refresh()
{
    if (m_measuring)
        return;
    const QString home = QDir::homePath();
    const QStorageInfo disk(home);
    m_free = disk.isValid() ? disk.bytesAvailable() : 0;
    // Linux keeps some of the disk back for itself. Nothing lies there and nobody
    // can use it, so it is left out, or it would be counted as Albatross's.
    m_total = disk.isValid() ? disk.bytesTotal() - (disk.bytesFree() - disk.bytesAvailable()) : 0;
    m_measuring = true;
    emit measuringChanged();
    emit changed();

    if (m_thread) {
        m_thread->wait();
        delete m_thread;
    }
    m_stop = false;
    QPointer<Storage> self(this);
    m_thread = QThread::create([self, home, this] {
        // Diggy is the folder Albatross keeps documents in. The apps are those from
        // Flathub, with the room they take for themselves and for what they need.
        const qint64 diggy = sizeOf({home + QStringLiteral("/Albatross")}, m_stop);
        const qint64 apps = sizeOf({home + QStringLiteral("/.local/share/flatpak"),
                                    home + QStringLiteral("/.var/app")}, m_stop);
        if (m_stop)
            return;
        QMetaObject::invokeMethod(self.data(), [self, diggy, apps] {
            if (!self)
                return;
            self->m_diggy = diggy;
            self->m_apps = apps;
            const qint64 used = qMax<qint64>(0, self->m_total - self->m_free);
            self->m_albatross = qMax<qint64>(0, used - diggy - apps);
            self->m_measuring = false;
            emit self->changed();
            emit self->measuringChanged();
        }, Qt::QueuedConnection);
    });
    m_thread->start();
}
