#include "showinfolder.h"

#include <QDBusConnection>
#include <QFileInfo>
#include <QUrl>

namespace {

const QString serviceName = QStringLiteral("org.freedesktop.FileManager1");
const QString objectPath = QStringLiteral("/org/freedesktop/FileManager1");

}

ShowInFolder::ShowInFolder(QObject *parent) : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    // Without a bus, as in the tests and on the Mac, nobody asks.
    if (!bus.isConnected() || qEnvironmentVariableIsSet("ALBATROSS_NO_PORTAL"))
        return;
    new FileManagerAdaptor(this);
    if (bus.registerObject(objectPath, this, QDBusConnection::ExportAdaptors))
        bus.registerService(serviceName);
}

void ShowInFolder::show(const QStringList &uris)
{
    for (const QString &uri : uris) {
        const QUrl url(uri);
        if (!url.isLocalFile())
            continue;
        const QString path = QFileInfo(url.toLocalFile()).absoluteFilePath();
        if (!QFileInfo::exists(path))
            continue;
        emit asked(path);
        return;
    }
}

FileManagerAdaptor::FileManagerAdaptor(ShowInFolder *shower)
    : QDBusAbstractAdaptor(shower), m_shower(shower)
{
}

void FileManagerAdaptor::ShowFolders(const QStringList &uris, const QString &)
{
    m_shower->show(uris);
}

void FileManagerAdaptor::ShowItems(const QStringList &uris, const QString &)
{
    m_shower->show(uris);
}

void FileManagerAdaptor::ShowItemProperties(const QStringList &uris, const QString &)
{
    m_shower->show(uris);
}
