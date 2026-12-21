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
    // Invalid if the disk does not tell.
    Q_INVOKABLE QDateTime createdAt(const QString &path) const;

    // What there is to tell about a file, as {name, kind, size, image, width,
    // height, created, changed}; empty if it is not there or outside the
    // document area. Only the start of a picture is read.
    Q_INVOKABLE QVariantMap details(const QString &path) const;

    // Something the user can see in the document area, so not the area itself,
    // nothing hidden and no link.
    static bool isUsers(const QString &path);

    // Tells Firefox and other programs that what they download and write goes
    // to the document area, so that it is seen in Diggy.
    static void pointAppsHere();

    // Returns an empty string on success, otherwise a message to show the user.
    Q_INVOKABLE QString createFolder(const QString &parentPath, const QString &name);

    // Rename, move and trash also return an empty string or a message. They
    // never write over anything.
    Q_INVOKABLE QString rename(const QString &path, const QString &name);
    Q_INVOKABLE QString move(const QString &path, const QString &folderPath);
    // Moves into the hidden folder .trash in the document area.
    Q_INVOKABLE QString trash(const QString &path) { return moveToTrash(path); }
    static QString moveToTrash(const QString &path);
    // What is in the trash, by name, as {path, name, folder, isFolder}.
    // The folder is the one it was deleted from, as shown to the user.
    Q_INVOKABLE QVariantList trashed() const;
    // Puts something from the trash back where it was. Nothing is written over.
    Q_INVOKABLE QString restore(const QString &path);
    // These two delete for good.
    Q_INVOKABLE QString deleteForever(const QString &path);
    Q_INVOKABLE QString emptyTrash();
    // What is in a folder, as {id, name, folder, size}, the folders first. The id is
    // the path. The same as CloudDrive gives, so that one list can show either.
    Q_INVOKABLE QVariantList contents(const QString &path) const;
    // All folders, as {path, name, depth}, the document area first.
    Q_INVOKABLE QVariantList allFolders() const;
    // All files, as {path, name, folder}, the last changed first. The folder is
    // as shown to the user.
    Q_INVOKABLE QVariantList allFiles() const;

    // Creates an empty, uniquely named document or spreadsheet. Returns its path,
    // or an empty string if it could not be created.
    Q_INVOKABLE QString createDocument(const QString &parentPath);
    Q_INVOKABLE QString createSpreadsheet(const QString &parentPath);

private:
    // Why a name cannot be used, or an empty string.
    QString nameProblem(const QString &name) const;
    // The trash folder, or an empty string if it cannot be used.
    static QString trashFolder();
    // Something that lies directly in the trash.
    static bool isTrashed(const QString &path);

    QString m_documents;
};
