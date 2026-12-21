#pragma once

#include "accounts.h"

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
    // The newest mail in the inbox, as {ref, from, subject, date, unread}.
    Q_PROPERTY(QVariantList messages READ messages NOTIFY messagesChanged)
    // The open one, as {ref, from, to, replyTo, subject, date, text, messageId}.
    Q_PROPERTY(QVariantMap message READ message NOTIFY messageChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)

public:
    explicit MailBox(QObject *parent = nullptr);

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
    bool busy() const { return m_busy > 0; }
    QString notice() const { return m_notice; }

    // Outlook is signed in to in the browser, the others with an address and an app password.
    Q_INVOKABLE void signInWithPassword(const QString &address, const QString &password);
    Q_INVOKABLE void signIn();
    Q_INVOKABLE void cancelSignIn();
    // Takes away the password or the tokens of an account that is to be removed.
    Q_INVOKABLE void forget(const QString &account);

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void open(const QString &ref);
    Q_INVOKABLE void close();
    Q_INVOKABLE void send(const QString &to, const QString &subject, const QString &text,
                          const QString &inReplyTo);

signals:
    // The button to go back to Albatross was pressed, after signing in in the browser.
    void backAsked();
    void stateChanged();
    void messagesChanged();
    void messageChanged();
    void busyChanged();
    void noticeChanged();
    void sent();

private:
    class Imap;
    class Smtp;

    void prepare();
    void say(const QString &notice);
    void setBusy(bool busy);
    // All but Outlook: connects and signs in, then hands over the connection.
    void withInbox(std::function<void(Imap *, qint64 validity, int count)> work);
    void listInbox(Imap *imap, qint64 validity, int count);

    // Outlook: asks Graph for something. The error is empty if it went well.
    using Answer = std::function<void(const QJsonObject &answer, const QString &error)>;
    void ask(const QByteArray &verb, const QString &path, const QByteArray &body,
             const QString &failure, Answer done);
    void listOutlook();
    void openOutlook(const QString &ref);
    void showOutlook(const QString &ref, const QJsonObject &mail, const QStringList &attachments);
    void sendOutlook(const QByteArray &message);
    void markRead(const QString &ref);

    QNetworkAccessManager m_network;
    OAuth *m_auth = nullptr; // Outlook only.
    QString m_provider;
    QString m_account;
    QString m_home = QStringLiteral("Emails");
    QUrl m_signInPage;
    QString m_notice;
    QVariantList m_messages;
    QVariantMap m_message;
    bool m_waiting = false;
    int m_busy = 0;
};
