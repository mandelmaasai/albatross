#include "accounts.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QTcpSocket>

namespace {

QString accountsFile()
{
    return QDir::homePath() + QLatin1String("/.config/albatross/accounts.json");
}

QJsonObject readAll()
{
    QFile file(accountsFile());
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}

void writeAll(const QJsonObject &accounts)
{
    QDir().mkpath(QDir::homePath() + QLatin1String("/.config/albatross"));
    QSaveFile file(accountsFile());
    if (!file.open(QIODevice::WriteOnly))
        return;
    // Before anything is written into it.
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    file.write(QJsonDocument(accounts).toJson());
    file.commit();
}

QUrl testServer;

bool testApps = false;
QJsonObject registeredApps;

// Which company's app an account uses.
QString companyOf(const QString &account)
{
    if (account == QLatin1String("outlook") || account == QLatin1String("onedrive"))
        return QStringLiteral("microsoft");
    if (account == QLatin1String("googledrive"))
        return QStringLiteral("google");
    return account;
}

QString randomText()
{
    quint32 words[8];
    QRandomGenerator::system()->fillRange(words);
    return QString::fromLatin1(QByteArray(reinterpret_cast<const char *>(words), sizeof words)
            .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

} // namespace

QJsonObject Accounts::load(const QString &name)
{
    return readAll().value(name).toObject();
}

void Accounts::save(const QString &name, const QJsonObject &account)
{
    QJsonObject accounts = readAll();
    accounts.insert(name, account);
    writeAll(accounts);
}

void Accounts::remove(const QString &name)
{
    QJsonObject accounts = readAll();
    accounts.remove(name);
    writeAll(accounts);
}

QJsonObject Accounts::registered(const QString &account)
{
    if (!testApps && registeredApps.isEmpty()) {
        QFile file(QStringLiteral(":/qt/qml/Albatross/registered-apps.json"));
        if (file.open(QIODevice::ReadOnly))
            registeredApps = QJsonDocument::fromJson(file.readAll()).object();
    }
    const QJsonObject app = registeredApps.value(companyOf(account)).toObject();
    return app.value(QLatin1String("clientId")).toString().trimmed().isEmpty() ? QJsonObject() : app;
}

QString Accounts::ownClientId(const QString &account)
{
    const QJsonObject saved = load(account);
    return saved.value(QLatin1String("registered")).toBool()
            ? QString() : saved.value(QLatin1String("clientId")).toString();
}

void Accounts::setRegisteredForTest(const QJsonObject &apps)
{
    testApps = !apps.isEmpty();
    registeredApps = apps;
}

void Net::setTestServer(const QUrl &server)
{
    testServer = server;
}

QUrl Net::url(const QString &address)
{
    QUrl url(address, QUrl::StrictMode);
    if (!testServer.isEmpty()) {
        url.setScheme(testServer.scheme());
        url.setHost(testServer.host());
        url.setPort(testServer.port());
    }
    return url;
}

QNetworkRequest Net::request(const QUrl &url, const QString &token)
{
    QNetworkRequest request(url);
    request.setTransferTimeout(60000);
    // Says nothing about the computer or the user.
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Albatross"));
    if (!token.isEmpty())
        request.setRawHeader("Authorization", "Bearer " + token.toUtf8());
    return request;
}

QString Net::errorText(int status, const QByteArray &body, const QString &fallback)
{
    if (status == 0)
        return QObject::tr("No connection.");
    const QJsonObject answer = QJsonDocument::fromJson(body).object();
    const QJsonValue error = answer.value(QLatin1String("error"));
    QString text = answer.value(QLatin1String("error_description")).toString();
    if (text.isEmpty())
        text = error.toObject().value(QLatin1String("message")).toString();
    if (text.isEmpty())
        text = answer.value(QLatin1String("error_summary")).toString();
    if (text.isEmpty())
        text = error.toString();
    // The first line is enough; the rest is for programmers.
    text = text.section(QLatin1Char('\n'), 0, 0).trimmed().left(160);
    return text.isEmpty() ? fallback : fallback + QLatin1String(" (") + text + QLatin1Char(')');
}

void Net::send(QNetworkAccessManager *network, const QNetworkRequest &request,
               const QByteArray &verb, const QByteArray &body, QObject *context, Done done)
{
    QNetworkReply *reply = network->sendCustomRequest(request, verb, body);
    QObject::connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    QObject::connect(reply, &QNetworkReply::finished, context, [reply, done] {
        done(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt(),
             reply->readAll(), reply);
    });
}

void Net::post(QNetworkAccessManager *network, const QUrl &url, const QUrlQuery &form,
               QObject *context, Done done)
{
    QNetworkRequest request = Net::request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/x-www-form-urlencoded"));
    // "+" means a space in a form, so it is written out.
    QByteArray body = form.toString(QUrl::FullyEncoded).toLatin1();
    body.replace("+", "%2B");
    send(network, request, "POST", body, context, done);
}

OAuth::OAuth(const QString &account, const Provider &provider, QNetworkAccessManager *network,
             QObject *parent)
    : QObject(parent)
    , m_account(account)
    , m_provider(provider)
    , m_network(network)
{
    m_pollTimer.setSingleShot(true);
    connect(&m_pollTimer, &QTimer::timeout, this, &OAuth::poll);
}

bool OAuth::signedIn() const
{
    return !Accounts::load(m_account).value(QLatin1String("refresh")).toString().isEmpty();
}

QString OAuth::clientId() const
{
    return Accounts::ownClientId(m_account);
}

bool OAuth::hasRegistered() const
{
    return !Accounts::registered(m_account).isEmpty();
}

QString OAuth::address() const
{
    return Accounts::load(m_account).value(QLatin1String("address")).toString();
}

void OAuth::start(const QString &clientId, const QString &clientSecret)
{
    cancel();
    m_clientId = clientId.trimmed();
    m_clientSecret = clientSecret.trimmed();
    m_registered = m_clientId.isEmpty();
    if (m_registered) {
        const QJsonObject own = Accounts::registered(m_account);
        m_clientId = own.value(QLatin1String("clientId")).toString().trimmed();
        m_clientSecret = own.value(QLatin1String("clientSecret")).toString().trimmed();
    }
    if (m_clientId.isEmpty()) {
        emit failed(tr("The app's ID is needed."));
        return;
    }
    if (m_provider.way == Way::DeviceCode) {
        askForDeviceCode();
        return;
    }

    m_verifier = randomText();
    m_state = randomText();
    m_redirect.clear();
    if (m_provider.way == Way::Loopback) {
        listen();
        if (m_redirect.isEmpty()) {
            emit failed(tr("The sign-in could not be started."));
            return;
        }
    }

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("client_id"), m_clientId);
    query.addQueryItem(QStringLiteral("response_type"), QStringLiteral("code"));
    query.addQueryItem(QStringLiteral("code_challenge"), QString::fromLatin1(
            QCryptographicHash::hash(m_verifier.toLatin1(), QCryptographicHash::Sha256)
            .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals)));
    query.addQueryItem(QStringLiteral("code_challenge_method"), QStringLiteral("S256"));
    if (m_provider.way == Way::Loopback) {
        query.addQueryItem(QStringLiteral("redirect_uri"), m_redirect);
        query.addQueryItem(QStringLiteral("scope"), m_provider.scope);
        query.addQueryItem(QStringLiteral("state"), m_state);
        query.addQueryItem(QStringLiteral("access_type"), QStringLiteral("offline"));
        query.addQueryItem(QStringLiteral("prompt"), QStringLiteral("consent"));
    } else {
        query.addQueryItem(QStringLiteral("token_access_type"), QStringLiteral("offline"));
    }
    QUrl page(m_provider.authorize);
    page.setQuery(query);
    emit waiting(QString(), page);
    QDesktopServices::openUrl(page);
}

void OAuth::askForDeviceCode()
{
    QUrlQuery form;
    form.addQueryItem(QStringLiteral("client_id"), m_clientId);
    form.addQueryItem(QStringLiteral("scope"), m_provider.scope);
    const int attempt = m_attempt;
    Net::post(m_network, Net::url(m_provider.authorize), form, this,
              [this, attempt](int status, const QByteArray &body, QNetworkReply *) {
        if (attempt != m_attempt)
            return;
        const QJsonObject answer = QJsonDocument::fromJson(body).object();
        m_deviceCode = answer.value(QLatin1String("device_code")).toString();
        const QString code = answer.value(QLatin1String("user_code")).toString();
        const QUrl page(answer.value(QLatin1String("verification_uri")).toString());
        if (m_deviceCode.isEmpty() || code.isEmpty() || page.scheme() != QLatin1String("https")) {
            emit failed(Net::errorText(status, body, tr("The sign-in could not be started.")));
            return;
        }
        m_pollTimer.setInterval(qMax(1, answer.value(QLatin1String("interval")).toInt(5)) * 1000);
        m_pollTimer.start();
        emit waiting(code, page);
    });
}

void OAuth::poll()
{
    QUrlQuery form;
    form.addQueryItem(QStringLiteral("grant_type"),
                      QStringLiteral("urn:ietf:params:oauth:grant-type:device_code"));
    form.addQueryItem(QStringLiteral("client_id"), m_clientId);
    form.addQueryItem(QStringLiteral("device_code"), m_deviceCode);
    const int attempt = m_attempt;
    Net::post(m_network, Net::url(m_provider.token), form, this,
              [this, attempt](int status, const QByteArray &body, QNetworkReply *) {
        if (attempt != m_attempt)
            return;
        const QString error = QJsonDocument::fromJson(body).object()
                                      .value(QLatin1String("error")).toString();
        if (error == QLatin1String("authorization_pending")) {
            m_pollTimer.start();
        } else if (error == QLatin1String("slow_down")) {
            m_pollTimer.setInterval(m_pollTimer.interval() + 5000);
            m_pollTimer.start();
        } else if (status == 200 && store(body)) {
            emit succeeded();
        } else {
            emit failed(Net::errorText(status, body, tr("Signing in did not work.")));
        }
    });
}

void OAuth::listen()
{
    m_server = new QTcpServer(this);
    // Only this computer can reach it, and only while signing in.
    if (!m_server->listen(QHostAddress::LocalHost)) {
        delete m_server;
        return;
    }
    m_redirect = QStringLiteral("http://127.0.0.1:%1").arg(m_server->serverPort());
    connect(m_server, &QTcpServer::newConnection, this, &OAuth::answerBrowser);
}

void OAuth::answerBrowser()
{
    while (QTcpSocket *socket = m_server->nextPendingConnection()) {
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
            if (!socket->canReadLine())
                return;
            // "GET /?code=...&state=... HTTP/1.1"
            const QList<QByteArray> words = socket->readLine(8192).split(' ');
            const QUrl asked = words.size() > 1 ? QUrl::fromEncoded(words.at(1)) : QUrl();
            const QUrlQuery query(asked);
            const bool ours = query.queryItemValue(QStringLiteral("state")) == m_state;
            const QString code = query.queryItemValue(QStringLiteral("code"), QUrl::FullyDecoded);

            const QByteArray page = ours && !code.isEmpty()
                    ? "<h1>Signed in</h1><p>You can go back to Albatross.</p>"
                    : "<h1>Not signed in</h1><p>Go back to Albatross and try again.</p>";
            socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n"
                          "Connection: close\r\nContent-Length: " + QByteArray::number(page.size())
                          + "\r\n\r\n" + page);
            socket->flush();
            socket->disconnectFromHost();
            // Anything else, such as the browser asking for an icon, is ignored.
            if (!ours || !m_server)
                return;
            m_server->close();
            m_server->deleteLater();
            if (code.isEmpty()) {
                emit failed(tr("Signing in did not work."));
                return;
            }
            QUrlQuery form;
            form.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("authorization_code"));
            form.addQueryItem(QStringLiteral("code"), code);
            form.addQueryItem(QStringLiteral("redirect_uri"), m_redirect);
            exchange(form);
        });
    }
}

void OAuth::finish(const QString &code)
{
    if (code.trimmed().isEmpty() || m_verifier.isEmpty())
        return;
    QUrlQuery form;
    form.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("authorization_code"));
    form.addQueryItem(QStringLiteral("code"), code.trimmed());
    exchange(form);
}

void OAuth::exchange(QUrlQuery form)
{
    form.addQueryItem(QStringLiteral("client_id"), m_clientId);
    form.addQueryItem(QStringLiteral("code_verifier"), m_verifier);
    if (!m_clientSecret.isEmpty())
        form.addQueryItem(QStringLiteral("client_secret"), m_clientSecret);
    const int attempt = m_attempt;
    Net::post(m_network, Net::url(m_provider.token), form, this,
              [this, attempt](int status, const QByteArray &body, QNetworkReply *) {
        if (attempt != m_attempt)
            return;
        if (status == 200 && store(body))
            emit succeeded();
        else
            emit failed(Net::errorText(status, body, tr("Signing in did not work.")));
    });
}

// Keeps what a token answer gives. False if it holds no token.
bool OAuth::store(const QByteArray &answer)
{
    const QJsonObject tokens = QJsonDocument::fromJson(answer).object();
    const QString access = tokens.value(QLatin1String("access_token")).toString();
    if (access.isEmpty())
        return false;
    m_access = access;
    // A minute to spare.
    m_expires = QDateTime::currentSecsSinceEpoch()
            + tokens.value(QLatin1String("expires_in")).toInt(3600) - 60;

    QJsonObject account = Accounts::load(m_account);
    const QString refresh = tokens.value(QLatin1String("refresh_token")).toString();
    if (!refresh.isEmpty())
        account.insert(QLatin1String("refresh"), refresh);
    else if (account.value(QLatin1String("refresh")).toString().isEmpty())
        return false;
    if (!m_clientId.isEmpty()) {
        account.insert(QLatin1String("clientId"), m_clientId);
        account.insert(QLatin1String("clientSecret"), m_clientSecret);
        // The refresh token only works with this ID, so it is kept even if a later release
        // has another one.
        account.insert(QLatin1String("registered"), m_registered);
    }
    // Who it is, from the identity token. It came straight from the company
    // over an encrypted connection.
    const QString identity = tokens.value(QLatin1String("id_token")).toString();
    const QJsonObject who = QJsonDocument::fromJson(QByteArray::fromBase64(
            identity.section(QLatin1Char('.'), 1, 1).toLatin1(),
            QByteArray::Base64UrlEncoding)).object();
    QString address = who.value(QLatin1String("email")).toString();
    if (address.isEmpty())
        address = who.value(QLatin1String("preferred_username")).toString();
    if (!address.isEmpty())
        account.insert(QLatin1String("address"), address);
    Accounts::save(m_account, account);
    return true;
}

void OAuth::token(QObject *context, Token done)
{
    if (!m_access.isEmpty() && QDateTime::currentSecsSinceEpoch() < m_expires) {
        done(m_access, QString());
        return;
    }
    const QJsonObject account = Accounts::load(m_account);
    const QString refresh = account.value(QLatin1String("refresh")).toString();
    if (refresh.isEmpty()) {
        done(QString(), tr("Sign in first."));
        return;
    }
    m_clientId = account.value(QLatin1String("clientId")).toString();
    m_clientSecret = account.value(QLatin1String("clientSecret")).toString();
    m_registered = account.value(QLatin1String("registered")).toBool();

    QUrlQuery form;
    form.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("refresh_token"));
    form.addQueryItem(QStringLiteral("refresh_token"), refresh);
    form.addQueryItem(QStringLiteral("client_id"), m_clientId);
    if (!m_clientSecret.isEmpty())
        form.addQueryItem(QStringLiteral("client_secret"), m_clientSecret);
    Net::post(m_network, Net::url(m_provider.token), form, context,
              [this, done](int status, const QByteArray &body, QNetworkReply *) {
        if (status == 200 && store(body)) {
            done(m_access, QString());
            return;
        }
        // The company no longer accepts it: one has to sign in again.
        if (status == 400 && body.contains("invalid_grant"))
            signOut();
        done(QString(), Net::errorText(status, body, tr("Signing in has run out.")));
    });
}

void OAuth::cancel()
{
    ++m_attempt;
    m_pollTimer.stop();
    m_verifier.clear();
    if (m_server) {
        m_server->close();
        m_server->deleteLater();
    }
}

void OAuth::signOut()
{
    cancel();
    m_access.clear();
    // The user's own app's ID is kept, so that it need not be typed again. Albatross's is not.
    const QJsonObject account = Accounts::load(m_account);
    QJsonObject left;
    if (!account.value(QLatin1String("registered")).toBool()) {
        for (const auto &key : {QLatin1String("clientId"), QLatin1String("clientSecret")}) {
            if (account.contains(key))
                left.insert(key, account.value(key));
        }
    }
    Accounts::save(m_account, left);
}
