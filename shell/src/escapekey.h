#pragma once

#include <QLocalSocket>
#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Esc while another program, such as Firefox, is in front. Wayland gives the keys
// only to that program, so a small helper that reads the keyboards tells
// Albatross when Esc is pressed and let go, and nothing else (system/keys.c,
// started by systemd through distro/package/albatross-keys.socket). Holding it
// then closes the window, as the albatross button on the strip does.
//
// Where there is no helper, as on the Mac, nothing happens. The tests give their
// own socket with listen().
class EscapeKey : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool held READ held NOTIFY heldChanged)

public:
    explicit EscapeKey(QObject *parent = nullptr);

    bool held() const { return m_held; }
    // Listens on another socket than the helper's.
    Q_INVOKABLE void listen(const QString &path);

signals:
    void pressed();
    void released();
    void heldChanged();

private:
    void connectAgain();
    void read();
    void setHeld(bool held);

    QString m_path;
    QLocalSocket m_socket;
    QTimer m_retry;
    QByteArray m_waiting;
    bool m_held = false;
};
