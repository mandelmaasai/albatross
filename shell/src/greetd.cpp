#include "greetd.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>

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

QString greetd::startSession(const QString &path, const QString &user, const QString &password,
                             const QString &code, const QStringList &command)
{
    const QString failed = QStringLiteral("Logging in did not work.");
    QLocalSocket socket;
    socket.connectToServer(path);
    if (!socket.waitForConnected(patience))
        return failed;

    const auto giveUp = [&](const QString &problem) {
        send(socket, {{QStringLiteral("type"), QStringLiteral("cancel_session")}});
        receive(socket);
        return problem;
    };

    send(socket, {{QStringLiteral("type"), QStringLiteral("create_session")},
                  {QStringLiteral("username"), user}});
    // The password is asked for first, and then, by PAM, the code if it is on.
    int answered = 0;
    // greetd asks until it is content; the system may also just tell something.
    for (int turn = 0; turn < 8; ++turn) {
        const QJsonObject reply = receive(socket);
        const QString type = reply[u"type"].toString();
        if (type == u"success") {
            send(socket, {{QStringLiteral("type"), QStringLiteral("start_session")},
                          {QStringLiteral("cmd"), QJsonArray::fromStringList(command)},
                          {QStringLiteral("env"), QJsonArray()}});
            return receive(socket)[u"type"].toString() == u"success" ? QString() : giveUp(failed);
        }
        if (type == u"error") {
            if (reply[u"error_type"].toString() != u"auth_error")
                return giveUp(failed);
            // A wrong password is refused before any code is asked for.
            return giveUp(answered > 1 ? QStringLiteral("That code is not right.")
                                       : QStringLiteral("Wrong password."));
        }
        if (type != u"auth_message")
            return giveUp(failed);

        QJsonObject response{{QStringLiteral("type"),
                              QStringLiteral("post_auth_message_response")}};
        const QString kind = reply[u"auth_message_type"].toString();
        if (kind == u"secret" || kind == u"visible") {
            ++answered;
            // Asked again, for something the login screen does not have.
            if (answered > 2)
                return giveUp(failed);
            if (answered == 2 && code.isEmpty())
                return giveUp(QStringLiteral("Enter the code from your phone."));
            response.insert(QStringLiteral("response"), answered == 1 ? password : code);
        }
        send(socket, response);
    }
    return giveUp(failed);
}
