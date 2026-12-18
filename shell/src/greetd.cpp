#include "greetd.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QRegularExpression>

#include <cstring>

namespace {

// Checking a password takes a moment, more so when it is wrong.
constexpr int patience = 15000;

// Each message is its length, four bytes in the computer's own order, and JSON.
bool send(QLocalSocket &socket, const QJsonObject &message)
{
    const QByteArray json = QJsonDocument(message).toJson(QJsonDocument::Compact);
    const quint32 length = static_cast<quint32>(json.size());
    socket.write(reinterpret_cast<const char *>(&length), sizeof length);
    socket.write(json);
    return socket.waitForBytesWritten(patience) || socket.bytesToWrite() == 0;
}

bool await(QLocalSocket &socket, qint64 bytes)
{
    while (socket.bytesAvailable() < bytes) {
        if (!socket.waitForReadyRead(patience))
            return false;
    }
    return true;
}

QJsonObject receive(QLocalSocket &socket)
{
    quint32 length = 0;
    if (!await(socket, sizeof length))
        return {};
    std::memcpy(&length, socket.read(sizeof length).constData(), sizeof length);
    if (length > 65536 || !await(socket, length))
        return {};
    return QJsonDocument::fromJson(socket.read(length)).object();
}

}

greetd::Session::Session() = default;

greetd::Session::~Session() { cancel(); }

QString greetd::Session::start(const QString &path, const QString &user, const QString &password,
                               const QStringList &command)
{
    // greetd takes one at a time.
    cancel();
    m_socket = std::make_unique<QLocalSocket>();
    m_answered = 0;
    m_socket->connectToServer(path);
    if (!m_socket->waitForConnected(patience)) {
        m_socket.reset();
        return QStringLiteral("Logging in did not work.");
    }
    send(*m_socket, {{QStringLiteral("type"), QStringLiteral("create_session")},
                     {QStringLiteral("username"), user}});
    return proceed(password, command);
}

QString greetd::Session::giveCode(const QString &code, const QStringList &command)
{
    if (!m_asking)
        return QStringLiteral("Logging in did not work.");
    // Apps and the written codes show them in groups, but PAM takes only digits.
    static const QRegularExpression spaces(QStringLiteral("[\\s]+"),
                                           QRegularExpression::UseUnicodePropertiesOption);
    const QString digits = QString(code).remove(spaces);
    if (digits.isEmpty())
        return QStringLiteral("Enter the code from your phone.");
    m_asking = false;
    ++m_answered;
    send(*m_socket, {{QStringLiteral("type"), QStringLiteral("post_auth_message_response")},
                     {QStringLiteral("response"), digits}});
    return proceed({}, command);
}

void greetd::Session::cancel()
{
    if (m_socket)
        giveUp({});
}

QString greetd::Session::giveUp(const QString &problem)
{
    send(*m_socket, {{QStringLiteral("type"), QStringLiteral("cancel_session")}});
    receive(*m_socket);
    m_socket.reset();
    m_asking = false;
    return problem;
}

// greetd asks until it is content; the system may also just tell something. The
// password is asked for first, and then, by PAM, the code if it is on.
QString greetd::Session::proceed(const QString &password, const QStringList &command)
{
    const QString failed = QStringLiteral("Logging in did not work.");
    for (int turn = 0; turn < 8; ++turn) {
        const QJsonObject reply = receive(*m_socket);
        const QString type = reply[u"type"].toString();
        if (type == u"success") {
            send(*m_socket, {{QStringLiteral("type"), QStringLiteral("start_session")},
                             {QStringLiteral("cmd"), QJsonArray::fromStringList(command)},
                             {QStringLiteral("env"), QJsonArray()}});
            if (receive(*m_socket)[u"type"].toString() != u"success")
                return giveUp(failed);
            m_socket.reset();
            return {};
        }
        if (type == u"error") {
            if (reply[u"error_type"].toString() != u"auth_error")
                return giveUp(failed);
            // A wrong password is refused before any code is asked for.
            return giveUp(m_answered > 1 ? QStringLiteral("That code is not right.")
                                         : QStringLiteral("Wrong password."));
        }
        if (type != u"auth_message")
            return giveUp(failed);

        const QString kind = reply[u"auth_message_type"].toString();
        QJsonObject response{{QStringLiteral("type"),
                              QStringLiteral("post_auth_message_response")}};
        if (kind == u"secret" || kind == u"visible") {
            // The second question is the code: left for giveCode().
            if (m_answered == 1) {
                m_asking = true;
                return {};
            }
            // Asked again, for something the login screen does not have.
            if (m_answered > 1)
                return giveUp(failed);
            ++m_answered;
            response.insert(QStringLiteral("response"), password);
        }
        send(*m_socket, response);
    }
    return giveUp(failed);
}

QString greetd::startSession(const QString &path, const QString &user, const QString &password,
                             const QString &code, const QStringList &command)
{
    Session session;
    const QString problem = session.start(path, user, password, command);
    if (!problem.isEmpty() || !session.asksCode())
        return problem;
    return session.giveCode(code, command);
}
