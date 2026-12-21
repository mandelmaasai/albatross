#pragma once

#include "accounts.h"

#include <QHash>
#include <QTemporaryDir>
#include <QVariant>
#include <QtQml/qqmlregistration.h>
#include <memory>

// A cloud drive: OneDrive, Google Drive or Dropbox, spoken to through the
// company's own programming interface. Folders are listed, files are fetched
// when they are opened, and what is changed is sent back.
class CloudDrive : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString provider READ provider WRITE setProvider NOTIFY stateChanged)
    // "signedout", "waiting" for the sign-in, or "ready".
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    // Where one signs in, while waiting.
    Q_PROPERTY(QUrl signInPage READ signInPage NOTIFY stateChanged)
    Q_PROPERTY(QString clientId READ clientId NOTIFY stateChanged)
    // Albatross has an app of its own registered, so that only "Sign in" need be pressed.
    Q_PROPERTY(bool registered READ registered NOTIFY stateChanged)
    // The folder shown, as {id, name, folder, size, modified, rev}.
    Q_PROPERTY(QVariantList entries READ entries NOTIFY entriesChanged)
    // The folders down to it, as {id, name}. Empty at the top.
    Q_PROPERTY(QVariantList trail READ trail NOTIFY entriesChanged)
    // The folders seen so far, as a tree from the top and in the order they are
    // drawn: {id, name, depth, trail, listed, hasChildren}. What is in a folder
    // is only known once it has been opened.
    Q_PROPERTY(QVariantList folderTree READ folderTree NOTIFY foldersChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)

public:
    explicit CloudDrive(QObject *parent = nullptr);

    QString provider() const { return m_provider; }
    void setProvider(const QString &provider);
    QString state() const;
    QUrl signInPage() const { return m_signInPage; }
    QString clientId() const;
    bool registered() const;
    QVariantList entries() const { return m_entries; }
    QVariantList trail() const { return m_trail; }
    QVariantList folderTree() const;
    bool busy() const { return m_busy > 0; }
    QString message() const { return m_message; }

    Q_INVOKABLE void signIn(const QString &clientId, const QString &clientSecret = {});
    Q_INVOKABLE void cancelSignIn();
    Q_INVOKABLE void signOut();

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void openFolder(const QString &id, const QString &name);
    // Back to a folder above: how many steps of the trail to keep.
    Q_INVOKABLE void goTo(int depth);
    Q_INVOKABLE void showTrail(const QVariantList &trail);

    // Fetches a file to work on. Says where it is with downloaded(), and is to
    // be told with sync() when the work is over.
    Q_INVOKABLE void openFile(const QVariantMap &entry);
    Q_INVOKABLE void sync(const QString &path);
    Q_INVOKABLE void copyToHardDrive(const QVariantMap &entry);
    // A copy to send in a mail, which is only kept until dropCopies(). Says where it is
    // with copyTaken(), with an empty path if it did not work.
    Q_INVOKABLE void takeCopy(const QVariantMap &entry);
    Q_INVOKABLE void dropCopies();
    // A new document: it is made in the folder newArea() gives, and adopt()
    // takes it in, to be sent to the folder shown when sync() is told. adopt()
    // gives where it is, which may be under another name, or nothing.
    Q_INVOKABLE QString newArea();
    Q_INVOKABLE QString adopt(const QString &path);
    Q_INVOKABLE void makeFolder(const QString &name);
    Q_INVOKABLE void rename(const QVariantMap &entry, const QString &name);
    // Moves it to the drive's own trash.
    Q_INVOKABLE void remove(const QVariantMap &entry);

signals:
    // The button to go back to Albatross was pressed, after signing in in the browser.
    void backAsked();
    void stateChanged();
    void entriesChanged();
    void foldersChanged();
    void busyChanged();
    void messageChanged();
    void downloaded(const QString &path);
    void copyTaken(const QString &id, const QString &path);

private:
    // A file being worked on.
    struct Opened
    {
        QString id;
        QString folder;
        QString name;
        QString rev;
        QByteArray hash;
        bool exported = false; // A Google document, fetched as DOCX or XLSX.
    };
    using Done = std::function<void(const QString &error)>;
    using Answer = std::function<void(const QJsonObject &answer, const QString &error)>;

    void say(const QString &message);
    void setBusy(bool busy);
    QString folderId() const;
    QString topId() const;
    void addBelow(const QString &folder, const QVariantList &trail, QVariantList &rows) const;
    void list(const QString &folder, const QString &next, const QVariantList &found, int attempt);

    // A request with the token, and a JSON answer.
    void call(const QByteArray &verb, const QString &address, const QByteArray &body, Answer done);
    void download(const QVariantMap &entry, const QString &folder, const QString &name,
                  std::function<void(const QString &path, const QString &error)> done);
    void fetch(const QNetworkRequest &request, const QByteArray &verb, const QString &path,
               std::function<void(const QString &path, const QString &error)> done);
    void create(const QString &folder, const QString &name, const QString &path, Done done);
    void update(const QString &id, const QString &path, Done done);
    void revision(const QString &id, std::function<void(const QString &, const QString &)> done);
    void removeItem(const QString &id, Done done);
    void sendFile(const QNetworkRequest &request, const QByteArray &verb, const QString &path,
                  Done done);
    void finishSync(const QString &folder, const QStringList &files, const QString &error);

    QNetworkAccessManager m_network;
    OAuth *m_auth = nullptr;
    QString m_provider;
    QUrl m_signInPage;
    QString m_message;
    QVariantList m_entries;
    QVariantList m_trail;
    QHash<QString, QVariantList> m_known; // The folders in a folder, by its id.
    QHash<QString, Opened> m_opened; // By the folder it was fetched into.
    std::unique_ptr<QTemporaryDir> m_copies;
    int m_taken = 0;
    bool m_waiting = false;
    int m_busy = 0;
    int m_listing = 0;
};
