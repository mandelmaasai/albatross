#include "foldermodel.h"
#include "created.h"
#include "document.h"
#include "spreadsheet.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <functional>

namespace {

// Where the things in the trash came from, by their name in the trash. The name
// starts with a dot, which nothing of the user's does.
QString originsFile(const QString &bin)
{
    return bin + QStringLiteral("/.origins.json");
}

QJsonObject readOrigins(const QString &bin)
{
    QFile file(originsFile(bin));
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object()
                                          : QJsonObject();
}

void writeOrigins(const QString &bin, const QJsonObject &origins)
{
    QSaveFile file(originsFile(bin));
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(origins).toJson());
        file.commit();
    }
}

// What a file is, in everyday words, by the ending of its name.
QString kindOf(const QString &ending)
{
    static const QHash<QString, QString> kinds = [] {
        const QList<std::pair<QString, QString>> words = {
            {QStringLiteral("Picture"), QStringLiteral("png jpg jpeg gif bmp webp svg heic tif tiff")},
            {QStringLiteral("Video"), QStringLiteral("mp4 mov mkv webm avi")},
            {QStringLiteral("Music or sound"), QStringLiteral("mp3 ogg oga wav flac m4a aac opus")},
            {QStringLiteral("Document"), QStringLiteral("docx doc odt rtf html htm pages")},
            {QStringLiteral("Spreadsheet"), QStringLiteral("xlsx xls ods csv numbers")},
            {QStringLiteral("Text"), QStringLiteral("txt md")},
            {QStringLiteral("PDF"), QStringLiteral("pdf")},
            {QStringLiteral("Packed files"), QStringLiteral("zip tar gz tgz bz2 xz 7z rar")}};
        QHash<QString, QString> result;
        for (const auto &[kind, endings] : words) {
            const QStringList all = endings.split(u' ');
            for (const QString &one : all)
                result.insert(one, kind);
        }
        return result;
    }();
    if (ending.isEmpty())
        return QStringLiteral("File");
    const auto found = kinds.constFind(ending.toLower());
    return found != kinds.constEnd() ? *found : ending.toUpper() + QStringLiteral(" file");
}

QString sizeText(qint64 bytes)
{
    if (bytes < 1000)
        return bytes == 1 ? QStringLiteral("1 byte") : QStringLiteral("%1 bytes").arg(bytes);
    if (bytes < 999500)
        return QStringLiteral("%1 KB").arg((bytes + 500) / 1000);
    if (bytes < 999950000)
        return QStringLiteral("%1 MB").arg(bytes / 1e6, 0, 'f', 1);
    return QStringLiteral("%1 GB").arg(bytes / 1e9, 0, 'f', 1);
}

} // namespace

QString FolderModel::documentArea()
{
    const QString path = QDir::homePath() + QStringLiteral("/Albatross");
    QDir().mkpath(path);
    return QFileInfo(path).canonicalFilePath();
}

// The file that programs on Linux read to know where the user's folders are.
void FolderModel::pointAppsHere()
{
    documentArea();
    const QString config = QDir::homePath() + QStringLiteral("/.config");
    QDir().mkpath(config);
    const QString path = config + QStringLiteral("/user-dirs.dirs");

    // What else is in it stays.
    QByteArrayList lines;
    QFile old(path);
    if (old.open(QIODevice::ReadOnly)) {
        const QByteArrayList found = old.readAll().split('\n');
        for (const QByteArray &line : found) {
            if (!line.isEmpty() && !line.startsWith("XDG_DOWNLOAD_DIR=")
                    && !line.startsWith("XDG_DOCUMENTS_DIR="))
                lines.append(line);
        }
    }
    lines.append("XDG_DOWNLOAD_DIR=\"$HOME/Albatross\"");
    lines.append("XDG_DOCUMENTS_DIR=\"$HOME/Albatross\"");

    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(lines.join('\n') + '\n');
        file.commit();
    }
}

FolderModel::FolderModel(QObject *parent)
    : QFileSystemModel(parent)
    , m_documents(documentArea())
{
    // Links could lead out of the document area, so they are not listed.
    setFilter(QDir::AllDirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    setRootPath(m_documents);
}

bool FolderModel::isInside(const QString &path) const
{
    // Follows links, for paths that exist.
    const QString real = QFileInfo(path).canonicalFilePath();
    const QString clean = real.isEmpty() ? QDir::cleanPath(path) : real;
    return clean == m_documents || clean.startsWith(m_documents + QLatin1Char('/'));
}

QString FolderModel::parentOf(const QString &path) const
{
    const QString parent = QFileInfo(path).path();
    return isInside(parent) ? parent : m_documents;
}

bool FolderModel::isFolder(const QString &path) const
{
    return isInside(path) && QFileInfo(path).isDir();
}

QDateTime FolderModel::modifiedAt(const QString &path) const
{
    return QFileInfo(path).lastModified();
}

QDateTime FolderModel::createdAt(const QString &path) const
{
    return Created::of(path);
}

QVariantMap FolderModel::details(const QString &path) const
{
    const QFileInfo file(path);
    if (!file.isFile() || !isInside(path))
        return {};
    const QString kind = kindOf(file.suffix());
    bool image = false;
    QSize size;
    // Only what is named as a picture is looked into.
    if (kind == u"Picture") {
        QImageReader reader(path);
        image = reader.canRead();
        size = image ? reader.size() : QSize();
        // Turned on its side by the camera.
        if (reader.transformation() & QImageIOHandler::TransformationRotate90)
            size.transpose();
    }
    return {{QStringLiteral("name"), file.fileName()},
            {QStringLiteral("kind"), kind},
            {QStringLiteral("size"), sizeText(file.size())},
            {QStringLiteral("image"), image},
            {QStringLiteral("width"), qMax(0, size.width())},
            {QStringLiteral("height"), qMax(0, size.height())},
            {QStringLiteral("created"), createdAt(path)},
            {QStringLiteral("changed"), file.lastModified()}};
}

QString FolderModel::nameProblem(const QString &name) const
{
    if (name.isEmpty())
        return tr("Type a name.");
    if (name.contains(QLatin1Char('/')))
        return tr("A name cannot contain /.");
    if (name.startsWith(QLatin1Char('.')))
        return tr("A name cannot start with a dot.");
    return QString();
}

bool FolderModel::isUsers(const QString &path)
{
    const QFileInfo info(path);
    if (info.isSymLink() || !info.exists())
        return false;
    const QString area = documentArea();
    const QString real = info.canonicalFilePath();
    return real.startsWith(area + QLatin1Char('/'))
            && !real.mid(area.size()).contains(QStringLiteral("/."));
}

QString FolderModel::rename(const QString &path, const QString &name)
{
    if (!isUsers(path))
        return tr("That cannot be renamed.");
    const QString trimmed = name.trimmed();
    const QString problem = nameProblem(trimmed);
    if (!problem.isEmpty())
        return problem;

    const QFileInfo source(path);
    if (trimmed == source.fileName())
        return QString();
    const QString target = source.path() + QLatin1Char('/') + trimmed;
    // A change of upper and lower case only is the same file on a Mac.
    const bool sameFile = target.compare(source.filePath(), Qt::CaseInsensitive) == 0
            && QFileInfo(target) == source;
    const QFileInfo taken(target);
    if (!sameFile && (taken.exists() || taken.isSymLink()))
        return tr("Something with that name already exists.");
    if (!QDir().rename(source.filePath(), target))
        return tr("It could not be renamed.");
    return QString();
}

QString FolderModel::move(const QString &path, const QString &folderPath)
{
    if (!isUsers(path))
        return tr("That cannot be moved.");
    const bool toTop = QFileInfo(folderPath).canonicalFilePath() == m_documents;
    if (!toTop && !(isUsers(folderPath) && QFileInfo(folderPath).isDir()))
        return tr("That folder is not available.");

    const QFileInfo source(path);
    const QString from = source.canonicalFilePath();
    const QString to = QFileInfo(folderPath).canonicalFilePath();
    if (source.isDir() && (to == from || to.startsWith(from + QLatin1Char('/'))))
        return tr("A folder cannot be moved into itself.");
    if (QFileInfo(source.path()).canonicalFilePath() == to)
        return tr("“%1” is already there.").arg(source.fileName());
    const QString target = to + QLatin1Char('/') + source.fileName();
    const QFileInfo taken(target);
    if (taken.exists() || taken.isSymLink())
        return tr("There is already something named “%1” there.").arg(source.fileName());
    if (!QDir().rename(from, target))
        return tr("“%1” could not be moved.").arg(source.fileName());
    return QString();
}

QString FolderModel::trashFolder()
{
    const QString area = documentArea();
    const QString bin = area + QStringLiteral("/.trash");
    // The trash must not be a link that leads elsewhere.
    if (!QDir().mkpath(bin) || QFileInfo(bin).isSymLink()
            || !QFileInfo(bin).canonicalFilePath().startsWith(area + QLatin1Char('/')))
        return QString();
    return bin;
}

QString FolderModel::moveToTrash(const QString &path)
{
    // A copy fetched from a cloud drive is just removed. The drive has the
    // original, and its own trash.
    const QString fetched = documentArea() + QLatin1String("/.cloud/");
    if (QFileInfo(path).isFile() && QFileInfo(path).canonicalFilePath().startsWith(fetched))
        return QFile::remove(path) ? QString() : tr("“%1” could not be moved.")
                                                         .arg(QFileInfo(path).fileName());

    if (!isUsers(path))
        return tr("That cannot be removed.");
    const QString bin = trashFolder();
    if (bin.isEmpty())
        return tr("The trash is not available.");

    // Numbered, so that nothing already in the trash is written over.
    const QFileInfo source(path);
    const bool numberLast = source.isDir() || source.suffix().isEmpty();
    const QString base = numberLast ? source.fileName() : source.completeBaseName();
    const QString ending = numberLast ? QString() : QLatin1Char('.') + source.suffix();
    QString target = bin + QLatin1Char('/') + source.fileName();
    for (int number = 2; QFileInfo::exists(target); ++number)
        target = bin + QLatin1Char('/') + base + QStringLiteral(" %1").arg(number) + ending;
    const QString from = QDir(documentArea()).relativeFilePath(source.canonicalFilePath());
    if (!QDir().rename(source.filePath(), target))
        return tr("“%1” could not be removed.").arg(source.fileName());

    QJsonObject origins = readOrigins(bin);
    origins.insert(QFileInfo(target).fileName(), from);
    writeOrigins(bin, origins);
    return QString();
}

bool FolderModel::isTrashed(const QString &path)
{
    const QString bin = trashFolder();
    const QFileInfo info(path);
    return !bin.isEmpty() && !info.fileName().startsWith(QLatin1Char('.'))
            && info.absolutePath() == bin && (info.exists() || info.isSymLink());
}

QVariantList FolderModel::trashed() const
{
    const QString bin = trashFolder();
    if (bin.isEmpty())
        return QVariantList();
    const QJsonObject origins = readOrigins(bin);
    const QFileInfoList found = QDir(bin).entryInfoList(
            QDir::AllEntries | QDir::NoDotAndDotDot, QDir::Name | QDir::IgnoreCase);

    QVariantList result;
    for (const QFileInfo &file : found) {
        const QString from = origins.value(file.fileName()).toString();
        const qsizetype slash = from.lastIndexOf(QLatin1Char('/'));
        const QString folder = slash < 0 ? tr("Computer") : from.left(slash);
        result << QVariantMap{{QStringLiteral("path"), file.filePath()},
                              {QStringLiteral("name"), file.fileName()},
                              {QStringLiteral("folder"), folder},
                              {QStringLiteral("isFolder"), file.isDir() && !file.isSymLink()}};
    }
    return result;
}

QString FolderModel::restore(const QString &path)
{
    if (!isTrashed(path))
        return tr("That cannot be put back.");
    const QString bin = trashFolder();
    const QString area = documentArea();
    const QString inTrash = QFileInfo(path).fileName();
    QJsonObject origins = readOrigins(bin);
    QString from = QDir::cleanPath(origins.value(inTrash).toString());
    // Without a known place, or with one that leads elsewhere, to the top.
    if (from.isEmpty() || from == QLatin1String(".") || QDir::isAbsolutePath(from)
            || from.startsWith(QLatin1Char('.')) || from.contains(QLatin1String("/.")))
        from = inTrash;

    // The folder it was in is made again if it is gone, but never through a link.
    QString folder = area;
    QStringList parts = from.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    const QString name = parts.takeLast();
    for (const QString &part : std::as_const(parts)) {
        const QString next = folder + QLatin1Char('/') + part;
        const QFileInfo info(next);
        if (info.isSymLink() || (info.exists() && !info.isDir())
                || (!info.exists() && !QDir(folder).mkdir(part)))
            return tr("The folder it was in cannot be made again.");
        folder = next;
    }

    const QFileInfo source(path);
    const QString suffix = QFileInfo(name).suffix();
    const bool numberLast = source.isDir() || suffix.isEmpty();
    const QString base = numberLast ? name : QFileInfo(name).completeBaseName();
    const QString ending = numberLast ? QString() : QLatin1Char('.') + suffix;
    QString target = folder + QLatin1Char('/') + name;
    for (int number = 2; QFileInfo::exists(target) || QFileInfo(target).isSymLink(); ++number)
        target = folder + QLatin1Char('/') + base + QStringLiteral(" %1").arg(number) + ending;
    if (!QDir().rename(path, target))
        return tr("“%1” could not be put back.").arg(inTrash);

    origins.remove(inTrash);
    writeOrigins(bin, origins);
    return QString();
}

QString FolderModel::deleteForever(const QString &path)
{
    if (!isTrashed(path))
        return tr("That cannot be removed.");
    const QFileInfo info(path);
    // Links are removed themselves, and never followed.
    const bool removed = info.isDir() && !info.isSymLink() ? QDir(path).removeRecursively()
                                                           : QFile::remove(path);
    if (!removed)
        return tr("“%1” could not be removed.").arg(info.fileName());
    const QString bin = trashFolder();
    QJsonObject origins = readOrigins(bin);
    origins.remove(info.fileName());
    writeOrigins(bin, origins);
    return QString();
}

QString FolderModel::emptyTrash()
{
    QString problem;
    const QVariantList all = trashed();
    for (const QVariant &entry : all) {
        const QString error = deleteForever(entry.toMap().value(QStringLiteral("path")).toString());
        if (problem.isEmpty())
            problem = error;
    }
    return problem;
}

QVariantList FolderModel::allFolders() const
{
    QVariantList result;
    const std::function<void(const QString &, const QString &, int)> add =
            [&](const QString &path, const QString &name, int depth) {
        result << QVariantMap{{QStringLiteral("path"), path},
                              {QStringLiteral("name"), name},
                              {QStringLiteral("depth"), depth}};
        const QFileInfoList folders = QDir(path).entryInfoList(
                QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name | QDir::IgnoreCase);
        for (const QFileInfo &folder : folders)
            add(folder.filePath(), folder.fileName(), depth + 1);
    };
    add(m_documents, tr("Computer"), 0);
    return result;
}

QVariantList FolderModel::contents(const QString &path) const
{
    QVariantList result;
    if (!isFolder(path))
        return result;
    const QFileInfoList found = QDir(path).entryInfoList(
            QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::NoSymLinks,
            QDir::Name | QDir::DirsFirst | QDir::IgnoreCase | QDir::LocaleAware);
    for (const QFileInfo &entry : found)
        result << QVariantMap{{QStringLiteral("id"), entry.filePath()},
                              {QStringLiteral("name"), entry.fileName()},
                              {QStringLiteral("folder"), entry.isDir()},
                              {QStringLiteral("size"), entry.size()}};
    return result;
}

QVariantList FolderModel::allFiles() const
{
    QList<QFileInfo> found;
    // Hidden folders, such as the trash, are not gone into.
    const QVariantList folders = allFolders();
    for (const QVariant &folder : folders) {
        const QString path = folder.toMap().value(QStringLiteral("path")).toString();
        found += QDir(path).entryInfoList(QDir::Files | QDir::NoSymLinks);
    }
    std::sort(found.begin(), found.end(), [](const QFileInfo &a, const QFileInfo &b) {
        return a.lastModified() > b.lastModified();
    });
    QVariantList result;
    for (const QFileInfo &file : std::as_const(found).mid(0, 500)) {
        const QString below = QDir(m_documents).relativeFilePath(file.path());
        result << QVariantMap{{QStringLiteral("path"), file.filePath()},
                              {QStringLiteral("name"), file.fileName()},
                              {QStringLiteral("folder"),
                               below == QLatin1String(".") ? tr("Computer") : below}};
    }
    return result;
}

QString FolderModel::createFolder(const QString &parentPath, const QString &name)
{
    const QString trimmed = name.trimmed();
    const QString problem = nameProblem(trimmed);
    if (!problem.isEmpty())
        return problem;

    const QDir parent(parentPath);
    if (!isInside(parentPath) || !parent.exists())
        return tr("That folder is not available.");
    if (parent.exists(trimmed))
        return tr("Something with that name already exists.");
    if (!mkdir(index(parentPath), trimmed).isValid())
        return tr("The folder could not be created.");
    return QString();
}

QString FolderModel::createDocument(const QString &parentPath)
{
    if (!isInside(parentPath) || !QDir(parentPath).exists())
        return QString();
    const QString base = parentPath + QStringLiteral("/Untitled document");
    QString path = base + QStringLiteral(".docx");
    for (int number = 2; QFile::exists(path); ++number)
        path = base + QStringLiteral(" %1.docx").arg(number);
    return Document::writeEmpty(path) ? path : QString();
}

QString FolderModel::createSpreadsheet(const QString &parentPath)
{
    if (!isInside(parentPath) || !QDir(parentPath).exists())
        return QString();
    const QString base = parentPath + QStringLiteral("/Untitled spreadsheet");
    QString path = base + QStringLiteral(".xlsx");
    for (int number = 2; QFile::exists(path); ++number)
        path = base + QStringLiteral(" %1.xlsx").arg(number);
    return Spreadsheet::writeEmpty(path) ? path : QString();
}
