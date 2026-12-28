#include "switchkey.h"

#include <QDir>
#include <QFile>

SwitchKey::SwitchKey(QObject *parent) : QObject(parent)
{
    m_file = qEnvironmentVariable("ALBATROSS_SWITCH_FILE");
    if (m_file.isEmpty()) {
        m_file = qEnvironmentVariable("XDG_RUNTIME_DIR", QDir::tempPath())
                + QLatin1String("/albatross-switch");
    }
    // It has to be there to be watched.
    QFile file(m_file);
    if (file.open(QIODevice::WriteOnly | QIODevice::Append))
        file.close();
    m_watcher.addPath(m_file);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &SwitchKey::changed);
}

void SwitchKey::changed()
{
    // Watched anew, also if it was put there as a new file.
    if (!m_watcher.files().contains(m_file))
        m_watcher.addPath(m_file);
    if (QFile::exists(m_file))
        emit pressed();
}
