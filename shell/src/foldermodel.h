#pragma once

#include <QDateTime>
#include <QFileSystemModel>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// The user's document area, ~/Albatross, and the folders in it. Nothing else on
// the disk can be reached from Diggy or Inks.
// QML cannot create, move or delete files by itself, so that is done here too.
class FolderModel : public QFileSystemModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString documentsPath READ documentsPath CONSTANT)
    Q_PROPERTY(QModelIndex documentsIndex READ documentsIndex CONSTANT)

public:
    explicit FolderModel(QObject *parent = nullptr);

    // The document area, which is created if it is missing.
    static QString documentArea();

    QString documentsPath() const { return m_documents; }
    QModelIndex documentsIndex() const { return index(m_documents); }

    Q_INVOKABLE QModelIndex indexOf(const QString &path) const { return index(path); }
    Q_INVOKABLE QString pathOf(const QModelIndex &index) const { return filePath(index); }
    Q_INVOKABLE QUrl urlOf(const QString &path) const { return QUrl::fromLocalFile(path); }

    // The folder above, but never above the document area.
    Q_INVOKABLE QString parentOf(const QString &path) const;

    Q_INVOKABLE bool isFolder(const QString &path) const;
    // False for anything outside the document area, also through a link.
    Q_INVOKABLE bool isInside(const QString &path) const;
    Q_INVOKABLE QDateTime modifiedAt(const QString &path) const;

    // Returns an empty string on success, otherwise a message to show the user.
    Q_INVOKABLE QString createFolder(const QString &parentPath, const QString &name);

    // Rename, move and trash also return an empty string or a message. They
    // never write over anything.
    Q_INVOKABLE QString rename(const QString &path, const QString &name);
    Q_INVOKABLE QString move(const QString &path, const QString &folderPath);
    // Moves into the hidden folder .trash in the document area.
    Q_INVOKABLE QString trash(const QString &path);
    // All folders, as {path, name, depth}, the document area first.
    Q_INVOKABLE QVariantList allFolders() const;

    // Creates an empty, uniquely named document or spreadsheet. Returns its path,
    // or an empty string if it could not be created.
    Q_INVOKABLE QString createDocument(const QString &parentPath);
    Q_INVOKABLE QString createSpreadsheet(const QString &parentPath);

private:
    // Why a name cannot be used, or an empty string.
    QString nameProblem(const QString &name) const;
    // Something the user can see in the document area, so not the area itself,
    // nothing hidden and no link.
    bool isUsers(const QString &path) const;

    QString m_documents;
};
