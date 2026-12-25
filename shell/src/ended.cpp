#include "ended.h"

#include <QDir>
#include <QFile>

#include <unistd.h>

Ended::Ended(QObject *parent)
    : QObject(parent)
{
    m_folder = qEnvironmentVariable("ALBATROSS_ENDED");
    if (m_folder.isEmpty())
        m_folder = QStringLiteral("/run/albatross-earlyoom");
    if (!QFileInfo::exists(m_folder))
        return;
    // What was ended before Albatross started is not told.
    for (const QString &name : QDir(m_folder).entryList(QDir::Files))
        m_seen.insert(name);
    m_watcher.addPath(m_folder);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &Ended::look);
}

void Ended::look()
{
    const QString own = QString::number(::getuid());
    for (const QString &name : QDir(m_folder).entryList(QDir::Files, QDir::Name)) {
        // Written whole first, under another name.
        if (name.endsWith(QLatin1String(".new")) || m_seen.contains(name))
            continue;
        m_seen.insert(name);
        QFile file(m_folder + u'/' + name);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QString line = QString::fromUtf8(file.readLine(200)).trimmed();
        const QString uid = line.section(u' ', 0, 0);
        if (uid == own)
            emit ended(line.section(u' ', 1).trimmed());
    }
}
