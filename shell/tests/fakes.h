#pragma once

// Stand-ins on this computer for the companies' servers, so that the tests
// reach nothing on the net.

#include <QHash>
#include <QList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>
#include <functional>

// A web server that answers what the test tells it to.
class FakeHttp : public QTcpServer
{
public:
    struct Request
    {
        QByteArray method;
        QByteArray target; // The path and what follows.
        QHash<QByteArray, QByteArray> headers;
        QByteArray body;
    };
    struct Reply
    {
        int status = 200;
        QByteArray body = "{}";
        QByteArray header; // One more line, without its end.
    };

    std::function<Reply(const Request &)> handle;
    QList<Request> requests;

    FakeHttp()
    {
        listen(QHostAddress::LocalHost);
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *socket = nextPendingConnection()) {
                connect(socket, &QTcpSocket::readyRead, this, [this, socket] { read(socket); });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            }
        });
    }

    QUrl url() const { return QUrl(QStringLiteral("http://127.0.0.1:%1").arg(serverPort())); }

    // The requests of a kind whose address contains something.
    QList<Request> asked(const QByteArray &method, const QByteArray &part) const
    {
        QList<Request> result;
        for (const Request &request : requests) {
            if (request.method == method && request.target.contains(part))
                result.append(request);
        }
        return result;
    }

private:
    void read(QTcpSocket *socket)
    {
        QByteArray &buffer = m_buffers[socket];
        buffer += socket->readAll();
        const qsizetype end = buffer.indexOf("\r\n\r\n");
        if (end < 0)
            return;
        const QList<QByteArray> lines = buffer.left(end).split('\n');
        Request request;
        request.method = lines.first().split(' ').value(0);
        request.target = lines.first().split(' ').value(1);
        for (const QByteArray &line : lines.mid(1)) {
            const qsizetype colon = line.indexOf(':');
            request.headers.insert(line.left(colon).toLower(), line.mid(colon + 1).trimmed());
        }
        const qsizetype length = request.headers.value("content-length").toLongLong();
        if (buffer.size() < end + 4 + length)
            return;
        request.body = buffer.mid(end + 4, length);
        m_buffers.remove(socket);
        requests.append(request);
        const Reply reply = handle ? handle(request) : Reply{404, "{}", {}};
        socket->write("HTTP/1.1 " + QByteArray::number(reply.status) + " OK\r\n"
                      "Content-Type: application/json\r\nConnection: close\r\n"
                      + (reply.header.isEmpty() ? QByteArray() : reply.header + "\r\n")
                      + "Content-Length: " + QByteArray::number(reply.body.size()) + "\r\n\r\n"
                      + reply.body);
        socket->disconnectFromHost();
    }

    QHash<QTcpSocket *, QByteArray> m_buffers;
};

// An inbox. The newest mail comes last, as in the real thing.
class FakeImap : public QTcpServer
{
public:
    struct Mail
    {
        int uid;
        bool seen;
        QByteArray raw;
        bool deleted = false;
        bool flagged = false;
    };

    QList<Mail> inbox;
    // What the server can do besides the plain commands, and what went to the trash.
    QByteArray capabilities = "IMAP4rev1 MOVE";
    QList<int> trash;
    QList<QByteArray> commands;

    FakeImap()
    {
        listen(QHostAddress::LocalHost);
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *socket = nextPendingConnection()) {
                connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
                    while (socket->canReadLine())
                        answer(socket, socket->readLine().trimmed());
                });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
                socket->write("* OK ready\r\n");
            }
        });
    }

private:
    static QByteArray literal(const QByteArray &content)
    {
        return "{" + QByteArray::number(content.size()) + "}\r\n" + content;
    }

    void answer(QTcpSocket *socket, const QByteArray &line)
    {
        const qsizetype space = line.indexOf(' ');
        const QByteArray tag = line.left(space);
        const QByteArray command = line.mid(space + 1);
        commands.append(command);

        if (command.startsWith("LOGIN ") && !command.endsWith("\"abcdabcdabcdabcd\"")) {
            socket->write(tag + " NO not accepted\r\n");
            return;
        }
        if (command == "SELECT INBOX") {
            socket->write("* " + QByteArray::number(inbox.size()) + " EXISTS\r\n"
                          "* OK [UIDVALIDITY 7] fine\r\n");
        } else if (command.startsWith("FETCH ")) {
            for (qsizetype i = 0; i < inbox.size(); ++i) {
                const Mail &mail = inbox.at(i);
                const QByteArray header = mail.raw.left(mail.raw.indexOf("\r\n\r\n") + 4);
                socket->write("* " + QByteArray::number(i + 1) + " FETCH (UID "
                              + QByteArray::number(mail.uid) + " FLAGS ("
                              + (mail.seen ? "\\Seen" : "") + (mail.flagged ? " \\Flagged" : "")
                              + ") BODY[HEADER.FIELDS (FROM SUBJECT DATE)] "
                              + literal(header) + ")\r\n");
            }
        } else if (command.startsWith("UID FETCH ") && command.contains("HEADER.FIELDS")) {
            const QList<QByteArray> wanted = command.split(' ').value(2).split(',');
            for (const Mail &mail : std::as_const(inbox)) {
                if (!wanted.contains(QByteArray::number(mail.uid)))
                    continue;
                const QByteArray header = mail.raw.left(mail.raw.indexOf("\r\n\r\n") + 4);
                socket->write("* 1 FETCH (UID " + QByteArray::number(mail.uid)
                              + " BODY[HEADER.FIELDS (FROM SUBJECT DATE)] " + literal(header) + ")\r\n");
            }
        } else if (command == "UID SEARCH FLAGGED") {
            QByteArray found = "* SEARCH";
            for (const Mail &mail : std::as_const(inbox)) {
                if (mail.flagged)
                    found += ' ' + QByteArray::number(mail.uid);
            }
            socket->write(found + "\r\n");
        } else if (command.startsWith("UID FETCH ")) {
            const int uid = command.split(' ').value(2).toInt();
            for (const Mail &mail : std::as_const(inbox)) {
                if (mail.uid == uid)
                    socket->write("* 1 FETCH (UID " + QByteArray::number(uid) + " BODY[]<0> "
                                  + literal(mail.raw) + ")\r\n");
            }
        } else if (command.startsWith("UID STORE ")) {
            const int uid = command.split(' ').value(2).toInt();
            for (Mail &mail : inbox) {
                if (mail.uid == uid) {
                    if (command.contains("\\Flagged"))
                        mail.flagged = command.contains("+FLAGS");
                    else
                        mail.seen = true;
                    mail.deleted = mail.deleted || command.contains("\\Deleted");
                }
            }
        } else if (command == "CAPABILITY") {
            socket->write("* CAPABILITY " + capabilities + "\r\n");
        } else if (command.startsWith("LIST ")) {
            socket->write("* LIST (\\HasNoChildren) \"/\" \"INBOX\"\r\n"
                          "* LIST (\\HasNoChildren \\Trash) \"/\" \"[Gmail]/Bin\"\r\n");
        } else if (command.startsWith("UID MOVE ") || command.startsWith("UID COPY ")) {
            if (!command.endsWith(" \"[Gmail]/Bin\"")) {
                socket->write(tag + " NO no such folder\r\n");
                return;
            }
            const int uid = command.split(' ').value(2).toInt();
            trash.append(uid);
            if (command.startsWith("UID MOVE "))
                inbox.removeIf([uid](const Mail &mail) { return mail.uid == uid; });
        } else if (command.endsWith("EXPUNGE") || command.startsWith("UID EXPUNGE ")) {
            inbox.removeIf([](const Mail &mail) { return mail.deleted; });
        }
        socket->write(tag + " OK done\r\n");
    }
};

// Takes the mail that is sent.
class FakeSmtp : public QTcpServer
{
public:
    QList<QByteArray> commands;
    QByteArray mail;

    FakeSmtp()
    {
        listen(QHostAddress::LocalHost);
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *socket = nextPendingConnection()) {
                m_data = false;
                connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
                    while (socket->canReadLine())
                        answer(socket, socket->readLine());
                });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
                socket->write("220 ready\r\n");
            }
        });
    }

private:
    void answer(QTcpSocket *socket, const QByteArray &line)
    {
        if (m_data) {
            if (line == ".\r\n") {
                m_data = false;
                socket->write("250 taken\r\n");
            } else {
                mail += line;
            }
            return;
        }
        commands.append(line.trimmed());
        if (line.startsWith("EHLO")) {
            socket->write("250-fake\r\n250 OK\r\n");
        } else if (line.startsWith("AUTH")) {
            socket->write("235 fine\r\n");
        } else if (line.startsWith("DATA")) {
            m_data = true;
            mail.clear();
            socket->write("354 go on\r\n");
        } else {
            socket->write("250 OK\r\n");
        }
    }

    bool m_data = false;
};
