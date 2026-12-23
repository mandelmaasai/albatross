#pragma once

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QObject>
#include <QPointer>
#include <QTcpServer>
#include <QUrl>
#include <QUrlQuery>
#include <functional>

// What is kept about signed-in accounts, in ~/.config/albatross/accounts.json.
// Only the user can read the file. It is not encrypted.
namespace Accounts {
QJsonObject load(const QString &name);
void save(const QString &name, const QJsonObject &account);
void remove(const QString &name);
// The ID (and for Google a secret) of the app that Albatross has registered with the company
// behind this account, from registered-apps.json. Empty until one is registered. Outlook and
// OneDrive share one at Microsoft.
QJsonObject registered(const QString &account);
// The ID of an app that the user registered, if the account was signed in to with one.
QString ownClientId(const QString &account);
// Only for the tests: these are the registered apps, in the form of registered-apps.json,
// and none if empty, whatever is filled in there.
void setRegisteredForTest(const QJsonObject &apps);
}

namespace Net {
// Only for the tests: sends every request to this server instead.
void setTestServer(const QUrl &server);
QUrl url(const QString &address);
QNetworkRequest request(const QUrl &url, const QString &token = {});
// What a failed reply says, for the user.
QString errorText(int status, const QByteArray &body, const QString &fallback);
// Sends and hands over the whole answer. The status is 0 if none arrived.
using Done = std::function<void(int status, const QByteArray &body, QNetworkReply *reply)>;
void send(QNetworkAccessManager *network, const QNetworkRequest &request, const QByteArray &verb,
          const QByteArray &body, QObject *context, Done done);
void post(QNetworkAccessManager *network, const QUrl &url, const QUrlQuery &form,
          QObject *context, Done done);
}

// Signing in with OAuth 2, which Google, Microsoft and Dropbox use. Albatross
// never sees the password: it is typed on the company's own page, in the
// computer's browser.
class OAuth : public QObject
{
    Q_OBJECT

public:
    struct Provider
    {
        // Whose app it is, as in registered-apps.json.
        QString company;
        QString authorize;
        QString token;
        QString scope;
        // What else the company wants to know when the page is opened.
        QUrlQuery extra;
        // What this computer is called in the address the browser is sent back to, and
        // the port, or 0 for any that is free.
        QString home = QStringLiteral("127.0.0.1");
        quint16 port = 0;
    };
    // Outlook and OneDrive sign in the same way, and only ask for different permissions.
    static Provider microsoft(const QString &permissions);

    OAuth(const QString &account, const Provider &provider, QNetworkAccessManager *network,
          QObject *parent = nullptr);

    bool signedIn() const;
    // The ID of the user's own app, if one was used. Empty for Albatross's.
    QString clientId() const;
    // Albatross has an app of its own registered with this company.
    bool hasRegistered() const;
    // Where the button on the last page leads: "Diggy", "Emails" or "Settings".
    void setHome(const QString &home) { m_home = home; }
    // The e-mail address of who signed in, if the company told.
    QString address() const;

    // An empty ID means Albatross's own app, if there is one.
    void start(const QString &clientId, const QString &clientSecret);
    void cancel();
    void signOut();

    // Gives a token that is valid now, asking for a new one if needed.
    using Token = std::function<void(const QString &token, const QString &error)>;
    void token(QObject *context, Token done);
    // The last one was turned down, so the next call asks for a new one.
    void forgetToken() { m_access.clear(); }

signals:
    // The user has to sign in on the page, which has been opened in the browser.
    void waiting(const QUrl &page);
    void succeeded();
    void failed(const QString &message);
    // The button to go back to Albatross was pressed in the browser.
    void backAsked();

private:
    void listen();
    void answerBrowser();
    QByteArray pageAfter(bool signedIn) const;
    void exchange(QUrlQuery form);
    bool store(const QByteArray &answer);

    QString m_account;
    QString m_home = QStringLiteral("Files and folders");
    Provider m_provider;
    QNetworkAccessManager *m_network;

    QString m_clientId;
    QString m_clientSecret;
    // The ID is Albatross's own, not the user's.
    bool m_registered = false;
    QString m_verifier;
    QString m_state;
    QString m_redirect;
    // What the button on the last page asks for, so that no other page can.
    QString m_back;
    // The browser has not been sent back yet.
    bool m_expected = false;
    QString m_access;
    qint64 m_expires = 0;
    // Counts the attempts, so that answers to a given up one are ignored.
    int m_attempt = 0;
    QPointer<QTcpServer> m_server;
};
