#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// How the computer is doing: whether it has a network and how it is powered.
// Read from the files Linux keeps about it, every few seconds, which starts no
// program and costs next to nothing.
class Status : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool online READ online NOTIFY changed)
    // The network is a wireless one, and how strong: 1 to 3.
    Q_PROPERTY(bool wireless READ wireless NOTIFY changed)
    Q_PROPERTY(int strength READ strength NOTIFY changed)
    Q_PROPERTY(bool battery READ battery NOTIFY changed)
    // The cord is in; always so without a battery.
    Q_PROPERTY(bool pluggedIn READ pluggedIn NOTIFY changed)
    // Of the battery, in percent.
    Q_PROPERTY(int charge READ charge NOTIFY changed)

public:
    explicit Status(QObject *parent = nullptr);

    bool online() const { return m_online; }
    bool wireless() const { return m_wireless; }
    int strength() const { return m_strength; }
    bool battery() const { return m_charge >= 0; }
    bool pluggedIn() const { return m_pluggedIn; }
    int charge() const { return qMax(0, m_charge); }

    Q_INVOKABLE void refresh();

signals:
    void changed();

private:
    bool m_online = false;
    bool m_wireless = false;
    int m_strength = 0;
    bool m_pluggedIn = true;
    int m_charge = -1;
    QTimer m_timer;
};
