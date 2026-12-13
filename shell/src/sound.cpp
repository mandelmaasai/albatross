#include "sound.h"

#include <QDir>
#include <QFile>
#include <QProcess>

Sound::Sound(QObject *parent) : QObject(parent)
{
    m_file = qEnvironmentVariable("ALBATROSS_VOLUME_FILE");
    if (m_file.isEmpty()) {
        m_file = qEnvironmentVariable("XDG_RUNTIME_DIR", QDir::tempPath())
                + QLatin1String("/albatross-volume");
    }
    // It has to be there to be watched.
    QFile file(m_file);
    if (file.open(QIODevice::WriteOnly | QIODevice::Append))
        file.close();
    m_watcher.addPath(m_file);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &Sound::read);
}

void Sound::change(const QString &direction)
{
    const QString own = qEnvironmentVariable("ALBATROSS_VOLUME");
    QProcess::startDetached(own.isEmpty() ? QStringLiteral("/usr/libexec/albatross/volume") : own,
                            {direction});
}

void Sound::read()
{
    // Watched anew, also if it was put there as a new file.
    if (!m_watcher.files().contains(m_file))
        m_watcher.addPath(m_file);
    QFile file(m_file);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QList<QByteArray> parts = file.readAll().trimmed().split(' ');
    bool read = false;
    const int level = parts.value(0).toInt(&read);
    // Empty while it is being written.
    if (read)
        emit changed(level, parts.value(1) == "1");
}
