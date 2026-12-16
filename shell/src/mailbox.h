#pragma once

#include "accounts.h"

#include <QSslSocket>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

// Mail of one service, read with IMAP and sent with SMTP. A connection is made
// for each thing that is done, and closed again.
class MailBox : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString provider READ provider WRITE setProvider NOTIFY stateChanged)
    // "signedout", "waiting" for the sign-in, or "ready".
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString address READ address NOTIFY stateChanged)
    Q_PROPERTY(QString code READ code NOTIFY stateChanged)
    Q_PROPERTY(QUrl codePage READ codePage NOTIFY stateChanged)
    Q_PROPERTY(QString clientId READ clientId NOTIFY stateChanged)
    // Albatross has an app of its own registered, so that only "Sign in" need be pressed.
    Q_PROPERTY(bool registered READ registered NOTIFY stateChanged)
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
    QString state() const;
    QString address() const;
    QString code() const { return m_code; }
    QUrl codePage() const { return m_codePage; }
    QString clientId() const;
    bool registered() const;
    QVariantList messages() const { return m_messages; }
    QVariantMap message() const { return m_message; }
    bool busy() const { return m_busy > 0; }
    QString notice() const { return m_notice; }

    // Gmail takes an address and an app password, Outlook the ID of an app.
    Q_INVOKABLE void signInWithPassword(const QString &address, const QString &password);
    Q_INVOKABLE void signIn(const QString &clientId);
    Q_INVOKABLE void cancelSignIn();
    Q_INVOKABLE void signOut();

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void open(const QString &ref);
    Q_INVOKABLE void close();
    Q_INVOKABLE void send(const QString &to, const QString &subject, const QString &text,
                          const QString &inReplyTo);

signals:
    void stateChanged();
    void messagesChanged();
    void messageChanged();
    void busyChanged();
    void noticeChanged();
    void sent();

private:
    class Imap;
    class Smtp;

    void say(const QString &notice);
    void setBusy(bool busy);
    // Connects and signs in, then hands over the connection.
    void withInbox(std::function<void(Imap *, qint64 validity, int count)> work);
    void listInbox(Imap *imap, qint64 validity, int count);
    // The secret to sign in with: a password, or a token that is valid now.
    void secret(std::function<void(const QString &)> done);

    QNetworkAccessManager m_network;
    OAuth *m_auth = nullptr; // Outlook only.
    QString m_provider;
    QString m_code;
    QUrl m_codePage;
    QString m_notice;
    QVariantList m_messages;
    QVariantMap m_message;
    bool m_waiting = false;
    int m_busy = 0;
};
