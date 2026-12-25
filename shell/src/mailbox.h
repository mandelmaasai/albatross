#pragma once

#include "accounts.h"
#include "mime.h"

#include <QSslSocket>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

// One email account. Gmail, iCloud and Yahoo are read with IMAP and sent with SMTP, with
// a connection for each thing that is done. Outlook is spoken to through Microsoft's own
// programming interface, Graph, as OneDrive is: mail servers are often closed there.
class MailBox : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // The service, as in mail.js, and what the account is kept under. Each is set once.
    Q_PROPERTY(QString provider READ provider WRITE setProvider NOTIFY stateChanged)
    Q_PROPERTY(QString account READ account WRITE setAccount NOTIFY stateChanged)
    // The part of Albatross that the button on the last page of signing in leads to.
    Q_PROPERTY(QString home MEMBER m_home)
    // "signedout", "waiting" for the sign-in, or "ready".
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString address READ address NOTIFY stateChanged)
    // Where one signs in, while waiting.
    Q_PROPERTY(QUrl signInPage READ signInPage NOTIFY stateChanged)
    // The newest mail in the inbox, as {ref, from, subject, date, unread, flagged}.
    // Flagged is starred in Gmail, iCloud and Yahoo, and flagged in Outlook.
    Q_PROPERTY(QVariantList messages READ messages NOTIFY messagesChanged)
    // The open one, as {ref, from, to, replyTo, subject, date, text, messageId, flagged}.
    Q_PROPERTY(QVariantMap message READ message NOTIFY messageChanged)
    // All that are starred or flagged, as {ref, from, subject, date}: in the inbox for
    // Gmail, iCloud and Yahoo, and anywhere for Outlook. Told after each refresh().
    Q_PROPERTY(QVariantList flagged READ flagged NOTIFY flaggedChanged)
    // How many bytes of files a mail from here can take with it.
    Q_PROPERTY(qint64 mostAttached READ mostAttached NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)

public:
    explicit MailBox(QObject *parent = nullptr);
    ~MailBox() override;

    // Only for the tests: unencrypted servers on this computer.
    static void setTestServer(quint16 imapPort, quint16 smtpPort);

    QString provider() const { return m_provider; }
    void setProvider(const QString &provider);
    QString account() const { return m_account; }
    void setAccount(const QString &account);
    QString state() const;
    QString address() const;
    QUrl signInPage() const { return m_signInPage; }
    QVariantList messages() const { return m_messages; }
    QVariantMap message() const { return m_message; }
    QVariantList flagged() const { return m_flagged; }
    qint64 mostAttached() const;
    bool busy() const { return m_busy > 0; }
    QString notice() const { return m_notice; }

    // Outlook is signed in to in the browser, the others with an address and an app password.
    Q_INVOKABLE void signInWithPassword(const QString &address, const QString &password);
    Q_INVOKABLE void signIn();
    Q_INVOKABLE void cancelSignIn();
    // Another MailBox has signed in to the account again: what was known is asked again.
    Q_INVOKABLE void reload();
    // Takes away the password or the tokens of an account that is to be removed.
    Q_INVOKABLE void forget(const QString &account);

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void open(const QString &ref);
    Q_INVOKABLE void close();
    // Puts the mail in the trash of the service, where it can be taken back from.
    Q_INVOKABLE void remove(const QString &ref);
    // Stars or flags it at the service, or takes that away.
    Q_INVOKABLE void setFlagged(const QString &ref, bool on);
    // Only here: another MailBox has changed it at the service.
    Q_INVOKABLE void noteFlagged(const QString &ref, bool on);
    Q_INVOKABLE void send(const QString &to, const QString &subject, const QString &text,
                          const QString &inReplyTo, const QStringList &files = {});
    // How large a file to send is, or -1 if it cannot be read.
    Q_INVOKABLE qint64 fileSize(const QString &path) const;
    // The page of the open mail (message.page) with its pictures no wider than `width`.
    Q_INVOKABLE QString fitted(const QString &page, int width) const;

signals:
    // The button to go back to Albatross was pressed, after signing in in the browser.
    void backAsked();
    void stateChanged();
    // The service accepted the sign-in.
    void signedIn();
    void messagesChanged();
    void messageChanged();
    void busyChanged();
    void noticeChanged();
    void sent();
    void removed(const QString &ref);
    void flaggedChanged();

private:
    class Imap;
    class Smtp;

    void prepare();
    void say(const QString &notice);
    void setBusy(bool busy);
    // All but Outlook: connects and signs in, then hands over the connection.
    void withInbox(std::function<void(Imap *, qint64 validity, int count)> work);
    void listInbox(Imap *imap, qint64 validity, int count);
    void listFlagged(Imap *imap, qint64 validity);
    void listFlaggedOutlook();
    bool isFlagged(const QString &ref) const;

    // Outlook: asks Graph for something. The error is empty if it went well.
    using Answer = std::function<void(const QJsonObject &answer, const QString &error)>;
    void ask(const QByteArray &verb, const QString &path, const QByteArray &body,
             const QString &failure, Answer done);
    void listOutlook();
    void openOutlook(const QString &ref);
    // The pictures that come in it are fetched one by one, by their IDs at Microsoft.
    void outlookPictures(const QString &ref, const QJsonObject &mail,
                         const QStringList &attachments, QStringList wanted,
                         QList<Mime::Picture> pictures);
    void showOutlook(const QString &ref, const QJsonObject &mail, const QStringList &attachments,
                     const QList<Mime::Picture> &pictures);
    void sendOutlook(const QByteArray &message);
    // A mail too large to send in one piece: it is made as a draft, gets its files one by
    // one, and is then sent.
    void sendInPieces(const QByteArray &message, const QList<Mime::Attachment> &files);
    void attachTo(const QString &draft, const QList<Mime::Attachment> &files);
    void upload(const QString &draft, const QUrl &place, const QList<Mime::Attachment> &files,
                qsizetype from);
    void dropDraft(const QString &draft, const QString &error);
    void markRead(const QString &ref);
    // It is gone from the inbox.
    void forgetMail(const QString &ref);
    // The pictures of the mail that is opened take the place of those before:
    // the address they are shown at, then the pictures themselves.
    QString newPictures();
    void keepPictures(const QList<Mime::Picture> &pictures);
    void dropPictures();

    QNetworkAccessManager m_network;
    OAuth *m_auth = nullptr; // Outlook only.
    QString m_provider;
    QString m_account;
    QString m_home = QStringLiteral("Emails");
    QUrl m_signInPage;
    QString m_notice;
    QVariantList m_messages;
    QVariantMap m_message;
    QString m_pictures; // Where the open mail's pictures are kept.
    QVariantList m_flagged;
    bool m_waiting = false;
    int m_busy = 0;
};
