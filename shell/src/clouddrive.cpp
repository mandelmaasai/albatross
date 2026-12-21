#include "clouddrive.h"

#include "foldermodel.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QSaveFile>
#include <memory>

namespace {

// Larger files are left to the company's own tools.
constexpr qint64 largestFile = 500 * 1024 * 1024;

const QString graph = QStringLiteral("https://graph.microsoft.com/v1.0/me/drive");
const QString google = QStringLiteral("https://www.googleapis.com/drive/v3/files");
const QString googleUpload = QStringLiteral("https://www.googleapis.com/upload/drive/v3/files");
const QString dropbox = QStringLiteral("https://api.dropboxapi.com/2/files/");
const QString dropboxContent = QStringLiteral("https://content.dropboxapi.com/2/files/");
const QString googleFolder = QStringLiteral("application/vnd.google-apps.folder");
const QString wordType = QStringLiteral(
        "application/vnd.openxmlformats-officedocument.wordprocessingml.document");
const QString sheetType = QStringLiteral(
        "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet");

QString encoded(const QString &text)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(text));
}

QByteArray json(const QJsonObject &object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

// Dropbox takes this in a header, which may only hold plain letters.
QByteArray headerJson(const QJsonObject &object)
{
    const QString text = QString::fromUtf8(json(object));
    QByteArray result;
    for (const QChar character : text) {
        if (character.unicode() < 127)
            result += char(character.unicode());
        else
            result += "\\u" + QByteArray::number(character.unicode(), 16).rightJustified(4, '0');
    }
    return result;
}

// A name from the net must not lead anywhere but into the folder it is put in.
QString safeName(const QString &name)
{
    static const QRegularExpression unsafe(QStringLiteral("[/\\\\\\x00-\\x1f]"));
    QString result = name;
    result.replace(unsafe, QStringLiteral("_"));
    while (result.startsWith(QLatin1Char('.')))
        result.remove(0, 1);
    const QString suffix = QFileInfo(result).suffix().left(12);
    if (result.toUtf8().size() > 200) {
        result.truncate(60);
        if (!suffix.isEmpty())
            result += QLatin1Char('.') + suffix;
    }
    return result.trimmed().isEmpty() ? QStringLiteral("File") : result;
}

// A name in the folder that nothing has yet: "Name copy.docx".
QString freeName(const QString &folder, const QString &name)
{
    const QFileInfo parts(name);
    const QString suffix = parts.suffix().isEmpty() ? QString()
                                                    : QLatin1Char('.') + parts.suffix();
    const QString base = name.left(name.size() - suffix.size());
    QString result = name;
    for (int i = 1; QFileInfo::exists(folder + QLatin1Char('/') + result); ++i)
        result = base + (i == 1 ? QStringLiteral(" copy") : QStringLiteral(" copy %1").arg(i))
                 + suffix;
    return result;
}

// Makes a folder inside the document area. Empty if a link leads it elsewhere.
QString folderIn(const QString &below)
{
    const QString area = FolderModel::documentArea();
    const QString folder = below.isEmpty() ? area : area + QLatin1Char('/') + below;
    QDir().mkpath(folder);
    const QString real = QFileInfo(folder).canonicalFilePath();
    return real == area || real.startsWith(area + QLatin1Char('/')) ? folder : QString();
}

QByteArray hashOf(const QString &path)
{
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!file.open(QIODevice::ReadOnly) || !hash.addData(&file))
        return {};
    return hash.result();
}

} // namespace

CloudDrive::CloudDrive(QObject *parent)
    : QObject(parent)
{
}

void CloudDrive::setProvider(const QString &provider)
{
    if (m_auth || provider == m_provider)
        return;
    m_provider = provider;
    OAuth::Provider oauth;
    if (provider == QLatin1String("onedrive")) {
        oauth = OAuth::microsoft(QStringLiteral("Files.ReadWrite"));
    } else if (provider == QLatin1String("googledrive")) {
        oauth = {QStringLiteral("google"),
                 QStringLiteral("https://accounts.google.com/o/oauth2/v2/auth"),
                 QStringLiteral("https://oauth2.googleapis.com/token"),
                 QStringLiteral("https://www.googleapis.com/auth/drive"),
                 {{QStringLiteral("access_type"), QStringLiteral("offline")},
                  {QStringLiteral("prompt"), QStringLiteral("consent")}}};
    } else {
        oauth = {QStringLiteral("dropbox"),
                 QStringLiteral("https://www.dropbox.com/oauth2/authorize"),
                 QStringLiteral("https://api.dropboxapi.com/oauth2/token"), QString(),
                 {{QStringLiteral("token_access_type"), QStringLiteral("offline")}},
                 // Dropbox only accepts the very address that is registered, with its port.
                 QStringLiteral("localhost"), 27351};
    }
    m_auth = new OAuth(provider, oauth, &m_network, this);
    connect(m_auth, &OAuth::waiting, this, [this](const QUrl &page) {
        m_waiting = true;
        m_signInPage = page;
        say(QString());
        emit stateChanged();
    });
    connect(m_auth, &OAuth::backAsked, this, &CloudDrive::backAsked);
    connect(m_auth, &OAuth::succeeded, this, [this] {
        m_waiting = false;
        say(QString());
        emit stateChanged();
        goTo(0);
    });
    connect(m_auth, &OAuth::failed, this, [this](const QString &message) {
        m_waiting = false;
        say(message);
        emit stateChanged();
    });
    emit stateChanged();
}

QString CloudDrive::state() const
{
    if (m_waiting)
        return QStringLiteral("waiting");
    return m_auth && m_auth->signedIn() ? QStringLiteral("ready") : QStringLiteral("signedout");
}

QString CloudDrive::clientId() const
{
    return m_auth ? m_auth->clientId() : QString();
}

bool CloudDrive::registered() const
{
    return m_auth && m_auth->hasRegistered();
}

void CloudDrive::say(const QString &message)
{
    if (message == m_message)
        return;
    m_message = message;
    emit messageChanged();
}

void CloudDrive::setBusy(bool busy)
{
    const bool was = m_busy > 0;
    m_busy += busy ? 1 : -1;
    if (was != (m_busy > 0))
        emit busyChanged();
}

void CloudDrive::signIn(const QString &clientId, const QString &clientSecret)
{
    say(QString());
    if (m_auth)
        m_auth->start(clientId, clientSecret);
}

void CloudDrive::cancelSignIn()
{
    if (m_auth)
        m_auth->cancel();
    m_waiting = false;
    say(QString());
    emit stateChanged();
}

void CloudDrive::signOut()
{
    if (!m_auth)
        return;
    m_auth->signOut();
    ++m_listing;
    m_entries.clear();
    m_trail.clear();
    m_known.clear();
    say(QString());
    emit entriesChanged();
    emit foldersChanged();
    emit stateChanged();
}

QString CloudDrive::topId() const
{
    return m_provider == QLatin1String("googledrive") ? QStringLiteral("root") : QString();
}

QString CloudDrive::folderId() const
{
    return m_trail.isEmpty() ? topId() : m_trail.last().toMap().value(QStringLiteral("id")).toString();
}

QVariantList CloudDrive::folderTree() const
{
    QVariantList rows;
    addBelow(topId(), {}, rows);
    return rows;
}

void CloudDrive::addBelow(const QString &folder, const QVariantList &trail, QVariantList &rows) const
{
    const int depth = trail.size();
    if (depth > 30)
        return;
    const auto idOf = [](const QVariant &step) {
        return step.toMap().value(QStringLiteral("id")).toString();
    };
    // The way to the folder shown is drawn also where what is above it has not
    // been opened, as when coming from On Deck.
    bool onTheWay = m_trail.size() > depth;
    for (int i = 0; onTheWay && i < depth; ++i)
        onTheWay = idOf(m_trail[i]) == idOf(trail[i]);
    QVariantList children = m_known.value(folder);
    if (onTheWay && std::none_of(children.cbegin(), children.cend(), [&](const QVariant &child) {
            return idOf(child) == idOf(m_trail[depth]);
        }))
        children.append(m_trail[depth]);

    for (const QVariant &child : std::as_const(children)) {
        const QString id = idOf(child);
        const bool listed = m_known.contains(id);
        const bool passed = onTheWay && id == idOf(m_trail[depth]);
        QVariantList below = trail;
        below.append(child);
        QVariantMap row = child.toMap();
        row.insert(QStringLiteral("depth"), depth);
        row.insert(QStringLiteral("trail"), below);
        row.insert(QStringLiteral("listed"), listed);
        row.insert(QStringLiteral("hasChildren"), !listed || !m_known.value(id).isEmpty());
        rows.append(row);
        if (listed || passed)
            addBelow(id, below, rows);
    }
}

void CloudDrive::openFolder(const QString &id, const QString &name)
{
    m_trail.append(QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("name"), name}});
    m_entries.clear();
    emit entriesChanged();
    emit foldersChanged();
    refresh();
}

void CloudDrive::goTo(int depth)
{
    while (m_trail.size() > qMax(0, depth))
        m_trail.removeLast();
    m_entries.clear();
    emit entriesChanged();
    emit foldersChanged();
    refresh();
}

void CloudDrive::showTrail(const QVariantList &trail)
{
    m_trail = trail;
    m_entries.clear();
    emit entriesChanged();
    emit foldersChanged();
    refresh();
}

void CloudDrive::refresh()
{
    if (state() != QLatin1String("ready"))
        return;
    setBusy(true);
    list(folderId(), QString(), {}, ++m_listing);
}

void CloudDrive::call(const QByteArray &verb, const QString &address, const QByteArray &body,
                      Answer done)
{
    m_auth->token(this, [this, verb, address, body, done](const QString &token, const QString &error) {
        if (!error.isEmpty()) {
            emit stateChanged(); // Perhaps signed out.
            done({}, error);
            return;
        }
        QNetworkRequest request = Net::request(Net::url(address), token);
        if (!body.isEmpty())
            request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        Net::send(&m_network, request, verb, body, this,
                  [this, done](int status, const QByteArray &answer, QNetworkReply *reply) {
            if (status == 401)
                m_auth->forgetToken();
            if (status < 200 || status >= 300 || reply->error() != QNetworkReply::NoError)
                done({}, Net::errorText(status, answer, tr("That did not work.")));
            else
                done(QJsonDocument::fromJson(answer).object(), QString());
        });
    });
}

// Fetches a folder, page by page.
void CloudDrive::list(const QString &folder, const QString &next, const QVariantList &found,
                      int attempt)
{
    QByteArray verb = "GET";
    QByteArray body;
    QString address;
    if (m_provider == QLatin1String("onedrive")) {
        address = !next.isEmpty() ? next
                : graph + (folder.isEmpty() ? QStringLiteral("/root")
                                            : QStringLiteral("/items/") + encoded(folder))
                  + QStringLiteral("/children?$top=200&$select=id,name,folder,size,"
                                   "lastModifiedDateTime,cTag");
    } else if (m_provider == QLatin1String("googledrive")) {
        QString id = folder;
        id.replace(QLatin1Char('\''), QLatin1String("\\'"));
        address = google + QStringLiteral("?pageSize=200&fields=")
                  + encoded(QStringLiteral("nextPageToken,files(id,name,mimeType,size,"
                                           "modifiedTime,headRevisionId)"))
                  + QStringLiteral("&q=")
                  + encoded(QStringLiteral("'%1' in parents and trashed = false").arg(id));
        if (!next.isEmpty())
            address += QStringLiteral("&pageToken=") + encoded(next);
    } else {
        verb = "POST";
        address = dropbox + (next.isEmpty() ? QStringLiteral("list_folder")
                                            : QStringLiteral("list_folder/continue"));
        body = next.isEmpty() ? json({{QStringLiteral("path"), folder}})
                              : json({{QStringLiteral("cursor"), next}});
    }

    call(verb, address, body, [this, folder, found, attempt](const QJsonObject &answer,
                                                             const QString &error) {
        // Another folder has been chosen since.
        if (attempt != m_listing) {
            setBusy(false);
            return;
        }
        if (!error.isEmpty()) {
            say(error);
            setBusy(false);
            return;
        }
        QVariantList result = found;
        QString more;
        const bool isGoogle = m_provider == QLatin1String("googledrive");
        const bool isDropbox = m_provider == QLatin1String("dropbox");
        const QJsonArray items = answer.value(isGoogle ? QLatin1String("files")
                                              : isDropbox ? QLatin1String("entries")
                                                          : QLatin1String("value")).toArray();
        for (const QJsonValue &value : items) {
            const QJsonObject item = value.toObject();
            const QString name = item.value(QLatin1String("name")).toString();
            QVariantMap entry{{QStringLiteral("name"), name},
                              {QStringLiteral("size"), item.value(QLatin1String("size")).toVariant()}};
            QString id = item.value(QLatin1String("id")).toString();
            QString rev;
            QString modified;
            bool isFolder = false;
            QString exportType;
            if (isGoogle) {
                const QString type = item.value(QLatin1String("mimeType")).toString();
                isFolder = type == googleFolder;
                if (type == QLatin1String("application/vnd.google-apps.document"))
                    exportType = wordType;
                else if (type == QLatin1String("application/vnd.google-apps.spreadsheet"))
                    exportType = sheetType;
                else if (!isFolder && type.startsWith(QLatin1String("application/vnd.google-apps")))
                    continue; // Such as forms, which are not files.
                rev = item.value(QLatin1String("headRevisionId")).toString();
                modified = item.value(QLatin1String("modifiedTime")).toString();
            } else if (isDropbox) {
                id = item.value(QLatin1String("path_display")).toString();
                isFolder = item.value(QLatin1String(".tag")).toString() == QLatin1String("folder");
                rev = item.value(QLatin1String("rev")).toString();
                modified = item.value(QLatin1String("server_modified")).toString();
            } else {
                isFolder = item.contains(QLatin1String("folder"));
                rev = item.value(QLatin1String("cTag")).toString();
                modified = item.value(QLatin1String("lastModifiedDateTime")).toString();
            }
            // The name the file gets here.
            QString local = name;
            if (exportType == wordType)
                local += QStringLiteral(".docx");
            else if (exportType == sheetType)
                local += QStringLiteral(".xlsx");
            entry.insert(QStringLiteral("id"), id);
            entry.insert(QStringLiteral("folder"), isFolder);
            entry.insert(QStringLiteral("rev"), rev);
            entry.insert(QStringLiteral("modified"), QDateTime::fromString(modified, Qt::ISODate));
            entry.insert(QStringLiteral("exportType"), exportType);
            entry.insert(QStringLiteral("fileName"), safeName(local));
            result.append(entry);
        }
        if (isGoogle)
            more = answer.value(QLatin1String("nextPageToken")).toString();
        else if (isDropbox && answer.value(QLatin1String("has_more")).toBool())
            more = answer.value(QLatin1String("cursor")).toString();
        else if (!isDropbox)
            more = answer.value(QLatin1String("@odata.nextLink")).toString();
        // The next page is only asked for from Microsoft's own address.
        if (!isGoogle && !isDropbox && !more.isEmpty()
                && QUrl(more).host() != Net::url(graph).host())
            more.clear();

        if (!more.isEmpty() && result.size() < 2000) {
            list(folder, more, result, attempt);
            return;
        }
        // Folders first, then by name.
        std::sort(result.begin(), result.end(), [](const QVariant &a, const QVariant &b) {
            const QVariantMap x = a.toMap();
            const QVariantMap y = b.toMap();
            if (x.value(QStringLiteral("folder")).toBool() != y.value(QStringLiteral("folder")).toBool())
                return x.value(QStringLiteral("folder")).toBool();
            return QString::localeAwareCompare(x.value(QStringLiteral("name")).toString(),
                                               y.value(QStringLiteral("name")).toString()) < 0;
        });
        m_entries = result;
        QVariantList folders;
        for (const QVariant &entry : std::as_const(result)) {
            const QVariantMap map = entry.toMap();
            if (map.value(QStringLiteral("folder")).toBool())
                folders.append(QVariantMap{{QStringLiteral("id"), map.value(QStringLiteral("id"))},
                                           {QStringLiteral("name"), map.value(QStringLiteral("name"))}});
        }
        m_known.insert(folder, folders);
        emit entriesChanged();
        emit foldersChanged();
        setBusy(false);
    });
}

// Writes what is fetched to the file as it arrives, not all at once.
void CloudDrive::fetch(const QNetworkRequest &request, const QByteArray &verb, const QString &path,
                       std::function<void(const QString &, const QString &)> done)
{
    auto file = std::make_shared<QSaveFile>(path);
    if (!file->open(QIODevice::WriteOnly)) {
        done(QString(), tr("The file could not be written."));
        return;
    }
    QNetworkReply *reply = m_network.sendCustomRequest(request, verb);
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    connect(reply, &QNetworkReply::readyRead, this, [reply, file] {
        file->write(reply->readAll());
        if (file->size() > largestFile)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, file, path, done] {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError || status != 200) {
            file->cancelWriting();
            done(QString(), Net::errorText(status, {}, tr("The file could not be fetched.")));
            return;
        }
        file->write(reply->readAll());
        if (file->commit())
            done(path, QString());
        else
            done(QString(), tr("The file could not be written."));
    });
}

void CloudDrive::download(const QVariantMap &entry, const QString &folder, const QString &name,
                          std::function<void(const QString &, const QString &)> done)
{
    if (folder.isEmpty()) {
        done(QString(), tr("The file could not be written."));
        return;
    }
    if (entry.value(QStringLiteral("size")).toLongLong() > largestFile) {
        done(QString(), tr("The file is too large."));
        return;
    }
    const QString id = entry.value(QStringLiteral("id")).toString();
    const QString path = folder + QLatin1Char('/') + name;

    if (m_provider == QLatin1String("onedrive")) {
        // Asks where the content is, and fetches it there without the token.
        call("GET", graph + QStringLiteral("/items/") + encoded(id), {},
             [this, path, done](const QJsonObject &answer, const QString &error) {
            const QUrl content(answer.value(QLatin1String("@microsoft.graph.downloadUrl")).toString());
            if (!error.isEmpty() || !content.isValid() || content.isEmpty()
                    || (content.scheme() != QLatin1String("https")
                        && content.host() != Net::url(graph).host())) {
                done(QString(), error.isEmpty() ? tr("The file could not be fetched.") : error);
                return;
            }
            fetch(Net::request(content), "GET", path, done);
        });
        return;
    }
    m_auth->token(this, [this, entry, id, path, done](const QString &token, const QString &error) {
        if (!error.isEmpty()) {
            done(QString(), error);
            return;
        }
        if (m_provider == QLatin1String("googledrive")) {
            const QString type = entry.value(QStringLiteral("exportType")).toString();
            const QString address = google + QLatin1Char('/') + encoded(id)
                    + (type.isEmpty() ? QStringLiteral("?alt=media")
                                      : QStringLiteral("/export?mimeType=") + encoded(type));
            fetch(Net::request(Net::url(address), token), "GET", path, done);
        } else {
            QNetworkRequest request = Net::request(
                    Net::url(dropboxContent + QStringLiteral("download")), token);
            request.setRawHeader("Dropbox-API-Arg", headerJson({{QStringLiteral("path"), id}}));
            fetch(request, "POST", path, done);
        }
    });
}

void CloudDrive::openFile(const QVariantMap &entry)
{
    const QString id = entry.value(QStringLiteral("id")).toString();
    const QString name = entry.value(QStringLiteral("fileName")).toString();
    const QString key = QString::fromLatin1(
            QCryptographicHash::hash(id.toUtf8(), QCryptographicHash::Sha1).toHex().left(16));
    const QString folder = folderIn(QStringLiteral(".cloud/") + m_provider + QLatin1Char('/') + key);
    if (folder.isEmpty() || busy())
        return;
    // Something left from before was never sent. It is kept where it is seen,
    // unless it is just as it was fetched.
    const QStringList left = QDir(folder).entryList(QDir::Files | QDir::NoSymLinks);
    const Opened before = m_opened.take(folder);
    if (left == QStringList{before.name} && hashOf(folder + QLatin1Char('/') + before.name) == before.hash)
        QFile::remove(folder + QLatin1Char('/') + before.name);
    else if (!left.isEmpty())
        finishSync(folder, left, tr("A change from before was not sent."));

    const QString parent = folderId();
    say(tr("Fetching “%1”...").arg(name));
    setBusy(true);
    download(entry, folder, name, [this, entry, id, name, folder, parent](const QString &path,
                                                                          const QString &error) {
        setBusy(false);
        say(error);
        if (path.isEmpty())
            return;
        folderIn(QStringLiteral(".cloud/") + m_provider);
        m_opened.insert(folder, {id, parent, name, entry.value(QStringLiteral("rev")).toString(),
                                 hashOf(path),
                                 !entry.value(QStringLiteral("exportType")).toString().isEmpty()});
        emit downloaded(path);
    });
}

QString CloudDrive::newArea()
{
    if (state() != QLatin1String("ready"))
        return {};
    const QString folder = folderIn(QStringLiteral(".cloud/") + m_provider + QStringLiteral("/new"));
    if (folder.isEmpty()) {
        say(tr("The file could not be written."));
        return {};
    }
    // One that was never sent, as after a power cut, is kept where it is seen.
    const QStringList left = QDir(folder).entryList(QDir::Files | QDir::NoSymLinks);
    m_opened.remove(folder);
    if (!left.isEmpty())
        finishSync(folder, left, tr("A change from before was not sent."));
    return folder;
}

QString CloudDrive::adopt(const QString &path)
{
    const QFileInfo made(path);
    if (path.isEmpty() || !made.isFile()) {
        say(tr("The file could not be written."));
        return {};
    }
    // Not the name of one that is in the folder already.
    QStringList taken;
    for (const QVariant &entry : std::as_const(m_entries))
        taken.append(entry.toMap().value(QStringLiteral("fileName")).toString());
    QString name = made.fileName();
    for (int number = 2; taken.contains(name, Qt::CaseInsensitive); ++number)
        name = QStringLiteral("%1 %2.%3").arg(made.completeBaseName()).arg(number).arg(made.suffix());
    const QString folder = made.absolutePath();
    const QString result = folder + QLatin1Char('/') + name;
    if (name != made.fileName() && !QFile::rename(path, result)) {
        say(tr("The file could not be written."));
        return {};
    }
    say(QString());
    // No id: it is not on the drive yet.
    m_opened.insert(folder, {QString(), folderId(), name, QString(), QByteArray(), false});
    return result;
}

void CloudDrive::copyToHardDrive(const QVariantMap &entry)
{
    const QString area = folderIn(QString());
    const QString name = freeName(area, entry.value(QStringLiteral("fileName")).toString());
    say(tr("Fetching “%1”...").arg(name));
    setBusy(true);
    download(entry, area, name, [this, name](const QString &path, const QString &error) {
        setBusy(false);
        say(path.isEmpty() ? error : tr("“%1” is now on the hard drive.").arg(name));
    });
}

void CloudDrive::takeCopy(const QVariantMap &entry)
{
    const QString id = entry.value(QStringLiteral("id")).toString();
    const QString name = entry.value(QStringLiteral("fileName")).toString();
    if (!m_copies)
        m_copies = std::make_unique<QTemporaryDir>();
    // One folder for each, as two files can have the same name.
    const QString folder = m_copies->filePath(QString::number(++m_taken));
    say(tr("Fetching “%1”...").arg(name));
    setBusy(true);
    download(entry, m_copies->isValid() && QDir().mkpath(folder) ? folder : QString(), name,
             [this, id](const QString &path, const QString &error) {
        setBusy(false);
        say(error);
        emit copyTaken(id, path);
    });
}

void CloudDrive::dropCopies()
{
    m_copies.reset();
}

// Puts what could not be sent where it can be found, or removes what was sent.
void CloudDrive::finishSync(const QString &folder, const QStringList &files, const QString &error)
{
    if (error.isEmpty()) {
        QDir(folder).removeRecursively();
        return;
    }
    const QString kept = folderIn(QStringLiteral("Not uploaded"));
    for (const QString &file : files) {
        if (!kept.isEmpty())
            QFile::rename(folder + QLatin1Char('/') + file,
                          kept + QLatin1Char('/') + freeName(kept, file));
    }
    say(error + QLatin1Char(' ') + tr("Your file is on the hard drive, in “Not uploaded”."));
}

void CloudDrive::sync(const QString &path)
{
    const QString folder = QFileInfo(path).absolutePath();
    const auto found = m_opened.constFind(folder);
    if (found == m_opened.constEnd())
        return;
    const Opened opened = *found;
    m_opened.remove(folder);

    const QStringList files = QDir(folder).entryList(QDir::Files | QDir::NoSymLinks);
    const QString main = folder + QLatin1Char('/') + opened.name;
    const bool kept = files.contains(opened.name);
    const bool changed = kept && hashOf(main) != opened.hash;
    QStringList others = files; // A new name, a copy or another format.
    others.removeAll(opened.name);
    if (!changed && others.isEmpty()) {
        finishSync(folder, files, QString());
        return;
    }

    // One thing at a time; the first that fails ends it.
    auto steps = std::make_shared<QList<std::function<void(Done)>>>();
    if (changed) {
        steps->append([this, opened, folder, main](Done done) {
            const auto asNew = [this, opened, folder, main, done] {
                create(opened.folder, freeName(folder, opened.name), main, done);
            };
            if (opened.id.isEmpty()) {
                create(opened.folder, opened.name, main, done); // Made here.
                return;
            }
            if (opened.exported) {
                asNew(); // A Google document is not written over.
                return;
            }
            revision(opened.id, [this, opened, main, asNew, done](const QString &rev,
                                                                  const QString &error) {
                if (!error.isEmpty())
                    done(error);
                else if (rev != opened.rev)
                    asNew(); // Changed there meanwhile, so both are kept.
                else
                    update(opened.id, main, done);
            });
        });
    }
    for (const QString &other : std::as_const(others)) {
        steps->append([this, opened, folder, other](Done done) {
            create(opened.folder, other, folder + QLatin1Char('/') + other, done);
        });
    }
    // Given a new name: the old one goes to the drive's trash.
    if (!kept && !others.isEmpty() && !opened.exported && !opened.id.isEmpty())
        steps->append([this, opened](Done done) { removeItem(opened.id, done); });

    say(tr("Saving to the drive..."));
    setBusy(true);
    auto next = std::make_shared<Done>();
    *next = [this, steps, next, folder, files](const QString &error) {
        if (error.isEmpty() && !steps->isEmpty()) {
            steps->takeFirst()(*next);
            return;
        }
        say(error.isEmpty() ? tr("Saved to the drive.") : error);
        finishSync(folder, files, error);
        setBusy(false);
        refresh();
        // Lets go of the function that holds itself.
        QMetaObject::invokeMethod(this, [next] { *next = nullptr; }, Qt::QueuedConnection);
    };
    (*next)(QString());
}

void CloudDrive::sendFile(const QNetworkRequest &request, const QByteArray &verb,
                          const QString &path, Done done)
{
    auto *file = new QFile(path);
    if (!file->open(QIODevice::ReadOnly) || file->size() > largestFile) {
        delete file;
        done(tr("The file could not be read."));
        return;
    }
    QNetworkReply *reply = m_network.sendCustomRequest(request, verb, file);
    file->setParent(reply);
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    connect(reply, &QNetworkReply::finished, this, [this, reply, done] {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError || status < 200 || status >= 300)
            done(Net::errorText(status, reply->readAll(), tr("It could not be saved.")));
        else
            done(QString());
    });
}

// A new file on the drive. A name that is taken is left alone.
void CloudDrive::create(const QString &folder, const QString &name, const QString &path, Done done)
{
    m_auth->token(this, [this, folder, name, path, done](const QString &token, const QString &error) {
        if (!error.isEmpty()) {
            done(error);
            return;
        }
        if (m_provider == QLatin1String("onedrive")) {
            const QString place = folder.isEmpty() ? QStringLiteral("/root:/")
                    : QStringLiteral("/items/") + encoded(folder) + QStringLiteral(":/");
            QNetworkRequest request = Net::request(Net::url(
                    graph + place + encoded(name)
                    + QStringLiteral(":/content?@microsoft.graph.conflictBehavior=rename")), token);
            request.setHeader(QNetworkRequest::ContentTypeHeader,
                              QStringLiteral("application/octet-stream"));
            sendFile(request, "PUT", path, done);
        } else if (m_provider == QLatin1String("googledrive")) {
            // First what it is called, then the content to the address given.
            QNetworkRequest request = Net::request(
                    Net::url(googleUpload + QStringLiteral("?uploadType=resumable")), token);
            request.setHeader(QNetworkRequest::ContentTypeHeader,
                              QStringLiteral("application/json; charset=UTF-8"));
            const QByteArray about = json({{QStringLiteral("name"), name},
                                           {QStringLiteral("parents"), QJsonArray{folder}}});
            Net::send(&m_network, request, "POST", about, this,
                      [this, path, done](int status, const QByteArray &body, QNetworkReply *reply) {
                const QUrl to = QUrl::fromEncoded(reply->rawHeader("Location"));
                if (status != 200 || to.isEmpty()
                        || to.host() != Net::url(googleUpload).host()) {
                    done(Net::errorText(status, body, tr("It could not be saved.")));
                    return;
                }
                QNetworkRequest content = Net::request(to);
                content.setHeader(QNetworkRequest::ContentTypeHeader,
                                  QStringLiteral("application/octet-stream"));
                sendFile(content, "PUT", path, done);
            });
        } else {
            QNetworkRequest request = Net::request(
                    Net::url(dropboxContent + QStringLiteral("upload")), token);
            request.setHeader(QNetworkRequest::ContentTypeHeader,
                              QStringLiteral("application/octet-stream"));
            request.setRawHeader("Dropbox-API-Arg", headerJson(
                    {{QStringLiteral("path"), folder + QLatin1Char('/') + name},
                     {QStringLiteral("mode"), QStringLiteral("add")},
                     {QStringLiteral("autorename"), true}}));
            sendFile(request, "POST", path, done);
        }
    });
}

// New content for a file that is there.
void CloudDrive::update(const QString &id, const QString &path, Done done)
{
    m_auth->token(this, [this, id, path, done](const QString &token, const QString &error) {
        if (!error.isEmpty()) {
            done(error);
            return;
        }
        QNetworkRequest request;
        QByteArray verb = "PUT";
        if (m_provider == QLatin1String("onedrive")) {
            request = Net::request(Net::url(graph + QStringLiteral("/items/") + encoded(id)
                                            + QStringLiteral("/content")), token);
        } else if (m_provider == QLatin1String("googledrive")) {
            verb = "PATCH";
            request = Net::request(Net::url(googleUpload + QLatin1Char('/') + encoded(id)
                                            + QStringLiteral("?uploadType=media")), token);
        } else {
            verb = "POST";
            request = Net::request(Net::url(dropboxContent + QStringLiteral("upload")), token);
            request.setRawHeader("Dropbox-API-Arg", headerJson(
                    {{QStringLiteral("path"), id},
                     {QStringLiteral("mode"), QStringLiteral("overwrite")}}));
        }
        request.setHeader(QNetworkRequest::ContentTypeHeader,
                          QStringLiteral("application/octet-stream"));
        sendFile(request, verb, path, done);
    });
}

// Which version the drive has now.
void CloudDrive::revision(const QString &id,
                          std::function<void(const QString &, const QString &)> done)
{
    QByteArray verb = "GET";
    QByteArray body;
    QString address;
    QString field;
    if (m_provider == QLatin1String("onedrive")) {
        address = graph + QStringLiteral("/items/") + encoded(id) + QStringLiteral("?$select=cTag");
        field = QStringLiteral("cTag");
    } else if (m_provider == QLatin1String("googledrive")) {
        address = google + QLatin1Char('/') + encoded(id) + QStringLiteral("?fields=headRevisionId");
        field = QStringLiteral("headRevisionId");
    } else {
        verb = "POST";
        address = dropbox + QStringLiteral("get_metadata");
        body = json({{QStringLiteral("path"), id}});
        field = QStringLiteral("rev");
    }
    call(verb, address, body, [field, done](const QJsonObject &answer, const QString &error) {
        done(answer.value(field).toString(), error);
    });
}

void CloudDrive::removeItem(const QString &id, Done done)
{
    QByteArray verb = "DELETE";
    QByteArray body;
    QString address;
    if (m_provider == QLatin1String("onedrive")) {
        address = graph + QStringLiteral("/items/") + encoded(id);
    } else if (m_provider == QLatin1String("googledrive")) {
        verb = "PATCH";
        address = google + QLatin1Char('/') + encoded(id);
        body = json({{QStringLiteral("trashed"), true}});
    } else {
        verb = "POST";
        address = dropbox + QStringLiteral("delete_v2");
        body = json({{QStringLiteral("path"), id}});
    }
    call(verb, address, body, [done](const QJsonObject &, const QString &error) { done(error); });
}

void CloudDrive::makeFolder(const QString &name)
{
    if (name.trimmed().isEmpty() || name.contains(QLatin1Char('/'))) {
        say(tr("That name cannot be used."));
        return;
    }
    const QString parent = folderId();
    QString address;
    QByteArray body;
    if (m_provider == QLatin1String("onedrive")) {
        address = graph + (parent.isEmpty() ? QStringLiteral("/root")
                                            : QStringLiteral("/items/") + encoded(parent))
                  + QStringLiteral("/children");
        body = json({{QStringLiteral("name"), name.trimmed()},
                     {QStringLiteral("folder"), QJsonObject()},
                     {QStringLiteral("@microsoft.graph.conflictBehavior"), QStringLiteral("fail")}});
    } else if (m_provider == QLatin1String("googledrive")) {
        address = google;
        body = json({{QStringLiteral("name"), name.trimmed()},
                     {QStringLiteral("mimeType"), googleFolder},
                     {QStringLiteral("parents"), QJsonArray{parent}}});
    } else {
        address = dropbox + QStringLiteral("create_folder_v2");
        body = json({{QStringLiteral("path"), parent + QLatin1Char('/') + name.trimmed()}});
    }
    setBusy(true);
    call("POST", address, body, [this](const QJsonObject &, const QString &error) {
        setBusy(false);
        say(error);
        refresh();
    });
}

void CloudDrive::rename(const QVariantMap &entry, const QString &name)
{
    if (name.trimmed().isEmpty() || name.contains(QLatin1Char('/'))) {
        say(tr("That name cannot be used."));
        return;
    }
    const QString id = entry.value(QStringLiteral("id")).toString();
    QByteArray verb = "PATCH";
    QByteArray body = json({{QStringLiteral("name"), name.trimmed()}});
    QString address;
    if (m_provider == QLatin1String("onedrive")) {
        address = graph + QStringLiteral("/items/") + encoded(id);
    } else if (m_provider == QLatin1String("googledrive")) {
        address = google + QLatin1Char('/') + encoded(id);
    } else {
        verb = "POST";
        address = dropbox + QStringLiteral("move_v2");
        body = json({{QStringLiteral("from_path"), id},
                     {QStringLiteral("to_path"), id.left(id.lastIndexOf(QLatin1Char('/')) + 1)
                                                 + name.trimmed()}});
    }
    setBusy(true);
    call(verb, address, body, [this](const QJsonObject &, const QString &error) {
        setBusy(false);
        say(error);
        refresh();
    });
}

void CloudDrive::remove(const QVariantMap &entry)
{
    const QString name = entry.value(QStringLiteral("name")).toString();
    setBusy(true);
    removeItem(entry.value(QStringLiteral("id")).toString(), [this, name](const QString &error) {
        setBusy(false);
        say(error.isEmpty() ? tr("“%1” was moved to the drive's trash.").arg(name) : error);
        refresh();
    });
}
