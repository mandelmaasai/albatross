#include "foldermodel.h"
#include "document.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace {

QString documentArea()
{
    const QString path = QDir::homePath() + QStringLiteral("/Albatross");
    QDir().mkpath(path);
    return QFileInfo(path).canonicalFilePath();
}

} // namespace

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

QString FolderModel::createFolder(const QString &parentPath, const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return tr("Type a folder name.");
    if (trimmed.contains(QLatin1Char('/')))
        return tr("A name cannot contain /.");
    if (trimmed.startsWith(QLatin1Char('.')))
        return tr("A name cannot start with a dot.");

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
