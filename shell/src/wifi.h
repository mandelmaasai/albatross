#pragma once

#include <QObject>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QProcess;

// The wireless networks within reach, and connecting to one, through
// NetworkManager's program nmcli. Passwords go to it on standard input, never as
// arguments, which others on the computer can see.
class Wifi : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // As {name, strength (1 to 3), secured, active, known, uuid (of a known one,
    // as NetworkManager saved it)}; the one in use first, then the strongest.
    Q_PROPERTY(QVariantList networks READ networks NOTIFY changed)
    // Being looked for, or connected to.
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    // Whether the computer has something to connect with; so until looked.
    Q_PROPERTY(bool present READ present NOTIFY changed)
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    // A restricted profile may only use networks that are saved: NetworkManager
    // does not let it add one (distro/package/network.rules).
    Q_PROPERTY(bool onlySaved READ onlySaved WRITE setOnlySaved NOTIFY changed)

public:
    using QObject::QObject;

    QVariantList networks() const { return m_networks; }
    bool busy() const { return m_busy; }
    bool present() const { return m_present; }
    QString problem() const { return m_problem; }
    bool onlySaved() const { return m_onlySaved; }
    void setOnlySaved(bool onlySaved);

    Q_INVOKABLE void scan();
    // Without a password for a network that is open or already known.
    Q_INVOKABLE void connectTo(const QString &name, const QString &password = {});
    Q_INVOKABLE void disconnectNow();

signals:
    void changed();
    // A try to connect to the network of that name is over; problem says why it failed.
    void joined(const QString &name, bool ok);

private:
    using Done = std::function<void(bool ok, const QString &output)>;
    void run(const QStringList &arguments, const Done &done, const QString &input = {});
    void list();

    QVariantList m_networks;
    QString m_device;
    QString m_problem;
    bool m_busy = false;
    bool m_present = true;
    bool m_onlySaved = false;
};
