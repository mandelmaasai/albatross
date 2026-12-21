#pragma once

#include <QDBusAbstractAdaptor>
#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

// "Show in folder" in other programs, such as the list of downloads in Firefox:
// they ask the file manager on the session bus, "org.freedesktop.FileManager1",
// to show a file. Albatross takes that name, so that the file is shown in Diggy,
// in its folder and chosen there (Main.qml).
//
// There is one of this for the whole program. The tests call show() without the
// bus.
class ShowInFolder : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit ShowInFolder(QObject *parent = nullptr);

    // Addresses as the bus sends them, "file:///home/…". Diggy shows one place at
    // a time, so only the first file on this computer is shown.
    Q_INVOKABLE void show(const QStringList &uris);

signals:
    // A file, to be chosen in its folder, or a folder, to be opened.
    void asked(const QString &path);
};

// "org.freedesktop.FileManager1", as other programs call it. Properties are not
// shown by Diggy, so they are asked for the same as the file.
class FileManagerAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.FileManager1")

public:
    explicit FileManagerAdaptor(ShowInFolder *shower);

public slots:
    void ShowFolders(const QStringList &uris, const QString &startupId);
    void ShowItems(const QStringList &uris, const QString &startupId);
    void ShowItemProperties(const QStringList &uris, const QString &startupId);

private:
    ShowInFolder *m_shower;
};
