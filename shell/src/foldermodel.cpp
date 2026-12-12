#include "foldermodel.h"
#include "document.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <functional>

QString FolderModel::documentArea()
{
    const QString path = QDir::homePath() + QStringLiteral("/Albatross");
    QDir().mkpath(path);
    return QFileInfo(path).canonicalFilePath();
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

bool FolderModel::isUsers(const QString &path) const
{
    const QFileInfo info(path);
    if (info.isSymLink() || !info.exists() || !isInside(path))
        return false;
    const QString below = info.canonicalFilePath().mid(m_documents.size());
    return !below.isEmpty() && !below.contains(QStringLiteral("/."));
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

QString FolderModel::trash(const QString &path)
{
    if (!isUsers(path))
        return tr("That cannot be deleted.");
    const QString bin = m_documents + QStringLiteral("/.trash");
    if (!QDir().mkpath(bin) || !isInside(bin))
        return tr("The trash is not available.");

    // Numbered, so that nothing already in the trash is written over.
    const QFileInfo source(path);
    const bool numberLast = source.isDir() || source.suffix().isEmpty();
    const QString base = numberLast ? source.fileName() : source.completeBaseName();
    const QString ending = numberLast ? QString() : QLatin1Char('.') + source.suffix();
    QString target = bin + QLatin1Char('/') + source.fileName();
    for (int number = 2; QFileInfo::exists(target); ++number)
        target = bin + QLatin1Char('/') + base + QStringLiteral(" %1").arg(number) + ending;
    if (!QDir().rename(source.filePath(), target))
        return tr("“%1” could not be deleted.").arg(source.fileName());
    return QString();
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
    add(m_documents, tr("Hard drive"), 0);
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
    QString path = base + QStringLiteral(".html");
    for (int number = 2; QFile::exists(path); ++number)
        path = base + QStringLiteral(" %1.html").arg(number);
    return Document::writeEmpty(path) ? path : QString();
}

QString FolderModel::createSpreadsheet(const QString &parentPath)
{
    if (!isInside(parentPath) || !QDir(parentPath).exists())
        return QString();
    const QString base = parentPath + QStringLiteral("/Untitled spreadsheet");
    QString path = base + QStringLiteral(".csv");
    for (int number = 2; QFile::exists(path); ++number)
        path = base + QStringLiteral(" %1.csv").arg(number);
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::NewOnly) ? path : QString();
}
