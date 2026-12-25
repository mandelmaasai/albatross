#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// What the computer is, for the table under About in Settings: its name, serial
// number, memory, processor and disk. Read once, on the computer;
// nothing is sent anywhere. What cannot be found is "".
class Machine : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString name READ name CONSTANT)
    // Asked of systemd-hostnamed, as Linux lets only root read it.
    Q_PROPERTY(QString serial READ serial CONSTANT)
    // In bytes.
    Q_PROPERTY(qint64 memory READ memory CONSTANT)
    Q_PROPERTY(QString processor READ processor CONSTANT)
    // The size of the computer's disk, in bytes: the one the home folder is on, or,
    // from the USB stick, the computer's own largest disk.
    Q_PROPERTY(qint64 disk READ disk CONSTANT)
    // True when Albatross runs from the USB stick (live-boot), where what is done is
    // kept in memory only, until the computer turns off.
    Q_PROPERTY(bool fromStick READ fromStick CONSTANT)

public:
    explicit Machine(QObject *parent = nullptr);

    QString name() const { return m_name; }
    QString serial() const { return m_serial; }
    qint64 memory() const { return m_memory; }
    QString processor() const { return m_processor; }
    qint64 disk() const { return m_disk; }
    bool fromStick() const { return m_fromStick; }

    // Whether the firewall (albatross-firewall.service) runs, asked of systemd when
    // Security Control is shown: "on", "off", or "" where it cannot be known, as on
    // the Mac.
    Q_INVOKABLE static QString firewall();

    // Processor names as the maker writes them, made shorter: without "(R)",
    // "(TM)", "CPU" and the speed, as "Intel Core i5-4200U".
    static QString tidy(QString processor);

    // The largest disk in a folder such as /sys/block, in bytes, which is neither
    // removable nor the stick (as "sdb" or its part "sdb1"), nor a disk that is
    // only made in memory or a CD drive. 0 when there is none.
    static qint64 ownDisk(const QString &blocks, const QString &stick);

private:
    QString m_name;
    QString m_serial;
    qint64 m_memory = 0;
    QString m_processor;
    qint64 m_disk = 0;
    bool m_fromStick = false;
};
