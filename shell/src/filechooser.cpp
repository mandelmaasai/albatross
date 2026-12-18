#include "filechooser.h"

#include "foldermodel.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDir>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QUrl>

namespace {

const QString serviceName = QStringLiteral("org.freedesktop.impl.portal.desktop.albatross");
const QString portalPath = QStringLiteral("/org/freedesktop/portal/desktop");

// A filter as the portal sends it, "(sa(us))": a name and patterns, each either a
// glob (0) or a kind of file (1), which is made into globs here.
// The argument is const: only then do begin and end read, and not write.
QVariantMap readFilter(const QDBusArgument &argument)
{
    const QMimeDatabase kinds;
    QString name;
    QStringList patterns;
    argument.beginStructure();
    argument >> name;
    argument.beginArray();
    while (!argument.atEnd()) {
        uint type = 0;
        QString pattern;
        argument.beginStructure();
        argument >> type >> pattern;
        argument.endStructure();
        if (type == 1)
            patterns << kinds.mimeTypeForName(pattern).globPatterns();
        else
            patterns << pattern;
    }
    argument.endArray();
    argument.endStructure();
    return {{QStringLiteral("name"), name}, {QStringLiteral("patterns"), patterns}};
}

// "a(sa(us))".
QVariantList readFilters(const QVariant &value)
{
    QVariantList filters;
    if (!value.canConvert<QDBusArgument>())
        return filters;
    const QDBusArgument argument = value.value<QDBusArgument>();
    argument.beginArray();
    while (!argument.atEnd())
        filters.append(readFilter(argument));
    argument.endArray();
    return filters;
}

QVariantMap readOneFilter(const QVariant &value)
{
    if (!value.canConvert<QDBusArgument>())
        return {};
    const QDBusArgument argument = value.value<QDBusArgument>();
    return readFilter(argument);
}

// A path that is sent as bytes with an ending zero.
QString readPath(const QVariant &value)
{
    QString path = QString::fromUtf8(value.toByteArray());
    if (path.endsWith(QChar(0)))
        path.chop(1);
    return path;
}

// "_Open" is how GTK marks the key for a button.
QString plainLabel(QString label)
{
    label.remove(QLatin1Char('_'));
    return label;
}

}

FileChooser::FileChooser(QObject *parent) : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    // Without a bus, as in the tests and on the Mac, nobody asks.
    if (!bus.isConnected() || qEnvironmentVariableIsSet("ALBATROSS_NO_PORTAL"))
        return;
    new FileChooserAdaptor(this);
    if (bus.registerObject(portalPath, this, QDBusConnection::ExportAdaptors))
        bus.registerService(serviceName);
}

int FileChooser::ask(const QVariantMap &request)
{
    return begin(request, {});
}

int FileChooser::begin(const QVariantMap &request, const Pending &pending)
{
    const int id = m_next++;
    QVariantMap made = request;
    made.insert(QStringLiteral("id"), id);
    m_pending.insert(id, pending);
    emit asked(made);
    return id;
}

bool FileChooser::exists(const QString &path) const
{
    return QFileInfo::exists(path);
}

void FileChooser::answer(int id, const QStringList &paths)
{
    QStringList uris;
    const QString area = FolderModel::documentArea();
    for (const QString &path : paths) {
        // The sandbox only reaches the document area, so nothing else is handed out.
        if (path == area || path.startsWith(area + QLatin1Char('/')))
            uris << QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded);
    }
    reply(id, uris.isEmpty() ? 1 : 0, uris);
}

void FileChooser::cancel(int id)
{
    reply(id, 1, {});
}

void FileChooser::reply(int id, int response, const QStringList &uris)
{
    const auto found = m_pending.find(id);
    if (found == m_pending.end())
        return;
    const Pending pending = found.value();
    m_pending.erase(found);
    if (pending.fromBus) {
        QDBusConnection bus = QDBusConnection::sessionBus();
        bus.unregisterObject(pending.handle);
        bus.send(pending.message.createReply(
                QVariantList{QVariant::fromValue(uint(response)),
                             QVariant::fromValue(QVariantMap{{QStringLiteral("uris"), uris}})}));
    }
    emit finished(id, response, uris);
}

void FileChooser::fromBus(const QString &kind, const QDBusObjectPath &handle, const QString &appId,
                          const QString &title, const QVariantMap &options,
                          const QDBusMessage &message)
{
    message.setDelayedReply(true);
    QString name = options.value(QStringLiteral("current_name")).toString();
    QString folder = readPath(options.value(QStringLiteral("current_folder")));
    const QString file = readPath(options.value(QStringLiteral("current_file")));
    if (!file.isEmpty()) {
        name = QFileInfo(file).fileName();
        folder = QFileInfo(file).path();
    }
    const QVariantList filters = readFilters(options.value(QStringLiteral("filters")));
    // The one to start with is named, and is among the others.
    int filter = 0;
    const QString first = readOneFilter(options.value(QStringLiteral("current_filter")))
                                  .value(QStringLiteral("name")).toString();
    for (int i = 0; i < filters.size(); ++i) {
        if (filters.at(i).toMap().value(QStringLiteral("name")).toString() == first)
            filter = i;
    }
    QVariantMap request{
        {QStringLiteral("kind"), kind},
        {QStringLiteral("appId"), appId},
        {QStringLiteral("title"), title},
        {QStringLiteral("accept"), plainLabel(options.value(QStringLiteral("accept_label")).toString())},
        {QStringLiteral("multiple"), options.value(QStringLiteral("multiple")).toBool()},
        {QStringLiteral("directory"), options.value(QStringLiteral("directory")).toBool()},
        {QStringLiteral("name"), name},
        {QStringLiteral("folder"), folder},
        {QStringLiteral("filters"), filters},
        {QStringLiteral("filter"), filter}};
    const int id = m_next;
    // The program can say it has given up.
    auto *requestObject = new QObject(this);
    auto *adaptor = new RequestAdaptor(requestObject);
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerObject(handle.path(), requestObject, QDBusConnection::ExportAdaptors);
    connect(adaptor, &RequestAdaptor::closeAsked, this, [this, id] {
        emit withdrawn(id);
        reply(id, 2, {});
    });
    connect(this, &FileChooser::finished, requestObject, [requestObject, id](int done) {
        if (done == id)
            requestObject->deleteLater();
    });
    begin(request, {message, handle.path(), true});
}

FileChooserAdaptor::FileChooserAdaptor(FileChooser *chooser)
    : QDBusAbstractAdaptor(chooser), m_chooser(chooser)
{
}

void FileChooserAdaptor::OpenFile(const QDBusObjectPath &handle, const QString &appId,
                                  const QString &, const QString &title,
                                  const QVariantMap &options, const QDBusMessage &message)
{
    m_chooser->fromBus(QStringLiteral("open"), handle, appId, title, options, message);
}

void FileChooserAdaptor::SaveFile(const QDBusObjectPath &handle, const QString &appId,
                                  const QString &, const QString &title,
                                  const QVariantMap &options, const QDBusMessage &message)
{
    m_chooser->fromBus(QStringLiteral("save"), handle, appId, title, options, message);
}

void FileChooserAdaptor::SaveFiles(const QDBusObjectPath &handle, const QString &appId,
                                   const QString &, const QString &title,
                                   const QVariantMap &options, const QDBusMessage &message)
{
    m_chooser->fromBus(QStringLiteral("folders"), handle, appId, title, options, message);
}
