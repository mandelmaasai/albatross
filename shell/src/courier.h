#pragma once

#include <QJsonObject>
#include <QProcess>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

// Talks with the helper program that speaks WhatsApp, "albatross-courier",
// which lies beside Albatross and whose source is in courier/. It is built if Go
// is there; without it Squid shows WhatsApp's web page. One JSON object goes per
// line, each way.
//
// To the helper, {"cmd": ...}:
//   start                 opens the store and, if linked, connects
//   link, unlink, stop
//   open {chat, around}   asks for the messages of a chat and marks them read;
//                         "around" is a message that has to be among them
//   close                 no chat is on the screen
//   send {chat, text}
//   fetch {chat, id}      the file of a picture or GIF
//   sendPicture {chat, path, thumb, width, height, text}
//                         a JPEG from preparePicture(), with a text under it
// From the helper, {"event": ...}:
//   state {state, qr}     "unlinked", "linking", "connecting", "connected" or
//                         "offline"; qr is a data: address of a picture
//   chats {chats: [{id, name, last, time, unread, muted}]}
//   messages {chat, messages: [{id, name, text, time, mine, kind, caption,
//             thumb, file, width, height}]}
//                         kind is "image" or "gif" when there is one to show
//   media {chat, id, file} or {chat, id, failed}
//   error {text}
class Courier : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // Whether the helper is there.
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)

public:
    explicit Courier(QObject *parent = nullptr);
    ~Courier() override;

    bool available() const { return m_available; }
    // Does nothing if the helper is missing. Starts it if need be.
    Q_INVOKABLE void send(const QVariantMap &command);
    // Makes a picture ready to be sent: turned the way it was taken, no larger
    // than needed, and without what the camera noted, such as where one was.
    // Gives {path, thumb, width, height}, or nothing if it cannot be read.
    Q_INVOKABLE QVariantMap preparePicture(const QString &path) const;

    // For the tests, which stand in for the helper.
    void pretend(bool available);
    void deliver(const QByteArray &line);

signals:
    void availableChanged();
    void sending(const QVariantMap &command);
    void received(const QVariantMap &event);
    // The helper ended without being asked to.
    void stopped();

private:
    void readLines();

    QString m_program;
    QProcess m_process;
    bool m_available = false;
    bool m_pretending = false;
};
