#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QPair>
#include <QTimer>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QProcess;

// Bluetooth under Settings: turning it on and off, looking for devices nearby,
// pairing with them, and connecting to those paired. Through BlueZ's program
// bluetoothctl, as Wi-Fi goes through nmcli. Nothing leaves the computer but the
// radio's own search, and only while Search is open.
class Bluetooth : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The computer has Bluetooth, and BlueZ runs.
    Q_PROPERTY(bool present READ present NOTIFY changed)
    Q_PROPERTY(bool powered READ powered NOTIFY changed)
    // Looking for devices nearby.
    Q_PROPERTY(bool searching READ searching NOTIFY changed)
    // As {address, name, kind, connected}: the connected first, then by name.
    Q_PROPERTY(QVariantList paired READ paired NOTIFY changed)
    // Found while searching and not paired, as {address, name, kind}. Only those
    // that tell their name: the others cannot be told apart.
    Q_PROPERTY(QVariantList found READ found NOTIFY changed)
    // The address of the device being paired, connected, disconnected or
    // removed, or "".
    Q_PROPERTY(QString working READ working NOTIFY changed)
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    // Numbers that the person must look at while pairing, as {kind, digits, name}, or
    // empty. "compare": the device shows the same numbers, and answer() says whether
    // they are. "type": they are typed on the device (a keyboard), then Enter.
    Q_PROPERTY(QVariantMap code READ code NOTIFY changed)
    // While the page is shown it is looked at every few seconds, so that a
    // device that is turned on shows as connected.
    Q_PROPERTY(bool watching READ watching WRITE setWatching NOTIFY watchingChanged)

public:
    explicit Bluetooth(QObject *parent = nullptr);

    bool present() const { return m_present; }
    bool powered() const { return m_powered; }
    bool searching() const { return m_scan != nullptr; }
    QVariantList paired() const { return m_paired; }
    QVariantList found() const { return m_found; }
    QString working() const { return m_working; }
    QString problem() const { return m_problem; }
    QVariantMap code() const { return m_code; }
    bool watching() const { return m_watch.isActive(); }
    void setWatching(bool watching);

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setPowered(bool on);
    // Looks for half a minute, or until stopped.
    Q_INVOKABLE void search();
    Q_INVOKABLE void stopSearch();
    // Pairs, trusts and connects, in one bluetoothctl that is spoken to as a
    // person would, since only then does it answer BlueZ's questions (an agent).
    Q_INVOKABLE void pair(const QString &address);
    Q_INVOKABLE void connectTo(const QString &address);
    Q_INVOKABLE void disconnectFrom(const QString &address);
    // The numbers to compare are the same, or not. Never answered without the person.
    Q_INVOKABLE void answer(bool same);
    // Gives up the pairing that is going on.
    Q_INVOKABLE void cancelPairing();
    // Forgets a paired device: to use it again it is paired again.
    Q_INVOKABLE void remove(const QString &address);

    // The devices that bluetoothctl lists, as address and name, in its order.
    static QList<QPair<QString, QString>> devicesIn(const QString &output);
    // The kind of device from "bluetoothctl info": gamepad, keyboard, mouse,
    // headphones, phone, computer or other.
    static QString kindIn(const QString &info);

signals:
    void changed();
    void watchingChanged();
    // A device has been paired; the page tells so.
    void pairedWith(const QString &name);

private:
    using Done = std::function<void(bool ok, const QString &output)>;
    void run(const QStringList &arguments, const Done &done);
    void listFound();
    // Asks for the kind of the devices not yet known, then calls done.
    void learnKinds(const QStringList &addresses, const std::function<void()> &done);
    QString nameOf(const QString &address) const;
    void finish(const QString &problem);
    void refreshed();
    // The next step of the pairing, from what bluetoothctl has written so far.
    void pairing();
    void endPairing(const QString &problem);

    QVariantList m_paired;
    QVariantList m_found;
    QHash<QString, QString> m_kinds;
    QString m_working;
    QString m_problem;
    bool m_present = false;
    bool m_powered = false;
    bool m_refreshing = false;
    bool m_again = false;
    QProcess *m_scan = nullptr;
    // The pairing: its bluetoothctl, what it has written, where the present
    // step began in it, and since when.
    QProcess *m_pair = nullptr;
    QString m_pairOutput;
    qsizetype m_pairFrom = 0;
    int m_pairStep = 0;
    int m_pairAnswered = 0;
    // PIN codes given, and whether the numbers to compare were answered.
    int m_pinsGiven = 0;
    bool m_compared = false;
    QVariantMap m_code;
    QElapsedTimer m_pairSince;
    QTimer m_pairTick;
    QTimer m_watch;
    QTimer m_look;
};
