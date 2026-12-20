#include "escapekey.h"

#include <QFileInfo>

namespace {
// Made by systemd, and only the profiles may open it.
const char helperSocket[] = "/run/albatross-keys.socket";
}

EscapeKey::EscapeKey(QObject *parent)
    : QObject(parent)
{
    // Should the helper stop, it is started again by the next connection.
    m_retry.setInterval(5000);
    m_retry.setSingleShot(true);
    connect(&m_retry, &QTimer::timeout, this, &EscapeKey::connectAgain);
    connect(&m_socket, &QLocalSocket::readyRead, this, &EscapeKey::read);
    connect(&m_socket, &QLocalSocket::disconnected, this, [this] {
        // A key held when the helper went is let go.
        setHeld(false);
        m_retry.start();
    });
    connect(&m_socket, &QLocalSocket::errorOccurred, this, [this] {
        if (m_socket.state() == QLocalSocket::UnconnectedState)
            m_retry.start();
    });
    if (QFileInfo::exists(QString::fromLatin1(helperSocket)))
        listen(QString::fromLatin1(helperSocket));
}

void EscapeKey::listen(const QString &path)
{
    m_path = path;
    m_retry.stop();
    m_socket.abort();
    m_waiting.clear();
    setHeld(false);
    m_socket.connectToServer(path, QIODevice::ReadOnly);
}

void EscapeKey::connectAgain()
{
    if (!m_path.isEmpty() && m_socket.state() == QLocalSocket::UnconnectedState)
        m_socket.connectToServer(m_path, QIODevice::ReadOnly);
}

void EscapeKey::read()
{
    m_waiting += m_socket.readAll();
    qsizetype end;
    while ((end = m_waiting.indexOf('\n')) >= 0) {
        const QByteArray line = m_waiting.left(end).trimmed();
        m_waiting.remove(0, end + 1);
        if (line == "down")
            setHeld(true);
        else if (line == "up")
            setHeld(false);
    }
    // The helper says only short lines; anything else is not listened to.
    if (m_waiting.size() > 64)
        m_waiting.clear();
}

void EscapeKey::setHeld(bool held)
{
    if (held == m_held)
        return;
    m_held = held;
    emit heldChanged();
    if (held)
        emit pressed();
    else
        emit released();
}
