#pragma once

#include <QDateTime>
#include <QFileSystemModel>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// The user's document area, ~/Albatross, and the folders in it. Nothing else on
// the disk can be reached from Files or Inky.
// QML cannot create folders by itself, so that is done here too.
class FolderModel : public QFileSystemModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString documentsPath READ documentsPath CONSTANT)
    Q_PROPERTY(QModelIndex documentsIndex READ documentsIndex CONSTANT)

public:
    explicit FolderModel(QObject *parent = nullptr);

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

    // Creates an empty, uniquely named document. Returns its path, or an empty
    // string if it could not be created.
    Q_INVOKABLE QString createDocument(const QString &parentPath);

private:
    QString m_documents;
};
