#pragma once

#include <QDBusAbstractAdaptor>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QHash>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// What programs from Flathub ask for when they want to open or save a file: the
// window that "xdg-desktop-portal" would otherwise get from GTK, drawn by Albatross
// instead (PortalDialog.qml). The portal passes the request on to this program on
// the session bus, as "org.freedesktop.impl.portal.desktop.albatross", and waits
// for the answer.
//
// There is one of this for the whole program. A request is a map: kind ("open",
// "save", "folders" for where several files are to be saved), appId, title,
// accept (what the button says), multiple, directory, name, folder, filters (each
// {name, patterns}) and filter (the one to start with). The dialog answers with
// answer() or cancel(). The tests ask and answer without the bus.
class FileChooser : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit FileChooser(QObject *parent = nullptr);

    // Starts a request, and returns its number. The dialog is told by asked().
    Q_INVOKABLE int ask(const QVariantMap &request);
    // The files that were chosen, as paths. Nothing outside the document area
    // is passed on.
    Q_INVOKABLE void answer(int id, const QStringList &paths);
    Q_INVOKABLE void cancel(int id);
    Q_INVOKABLE bool exists(const QString &path) const;

    // Called by the adaptor of the bus. "kind" is as in the request.
    void fromBus(const QString &kind, const QDBusObjectPath &handle, const QString &appId,
                 const QString &title, const QVariantMap &options, const QDBusMessage &message);

signals:
    void asked(const QVariantMap &request);
    // The program gave up asking, so the dialog is to go.
    void withdrawn(int id);
    // For the bus, and for the tests. Response 0 is an answer, 1 is "no".
    void finished(int id, int response, const QStringList &uris);

private:
    struct Pending {
        QDBusMessage message;
        QString handle;
        bool fromBus = false;
    };

    int begin(const QVariantMap &request, const Pending &pending);
    void reply(int id, int response, const QStringList &uris);

    QHash<int, Pending> m_pending;
    int m_next = 1;
};

// "org.freedesktop.impl.portal.FileChooser", as the portal calls it.
class FileChooserAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.FileChooser")
    Q_PROPERTY(uint version READ version CONSTANT)

public:
    explicit FileChooserAdaptor(FileChooser *chooser);

    uint version() const { return 3; }

public slots:
    // The answer comes later, as (response, {uris}).
    void OpenFile(const QDBusObjectPath &handle, const QString &appId, const QString &parentWindow,
                  const QString &title, const QVariantMap &options, const QDBusMessage &message);
    void SaveFile(const QDBusObjectPath &handle, const QString &appId, const QString &parentWindow,
                  const QString &title, const QVariantMap &options, const QDBusMessage &message);
    void SaveFiles(const QDBusObjectPath &handle, const QString &appId, const QString &parentWindow,
                   const QString &title, const QVariantMap &options, const QDBusMessage &message);

private:
    FileChooser *m_chooser;
};

// "org.freedesktop.impl.portal.Request", at the path that each request names: it
// is how the portal says that the program no longer wants an answer.
class RequestAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Request")

public:
    explicit RequestAdaptor(QObject *request) : QDBusAbstractAdaptor(request) {}

public slots:
    void Close() { emit closeAsked(); }

signals:
    void closeAsked();
};
