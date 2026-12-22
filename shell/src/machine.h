#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// What the computer is, for the table under About in Settings: its name, serial
// number, memory, processor and disk. Read once, from files on the computer;
// nothing is sent anywhere. What cannot be found is "".
class Machine : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString name READ name CONSTANT)
    // Linux lets only root read it, unless distro/package/serial.conf has opened it.
    Q_PROPERTY(QString serial READ serial CONSTANT)
    // In bytes.
    Q_PROPERTY(qint64 memory READ memory CONSTANT)
    Q_PROPERTY(QString processor READ processor CONSTANT)
    // The size of the disk the home folder is on, in bytes.
    Q_PROPERTY(qint64 disk READ disk CONSTANT)

public:
    explicit Machine(QObject *parent = nullptr);

    QString name() const { return m_name; }
    QString serial() const { return m_serial; }
    qint64 memory() const { return m_memory; }
    QString processor() const { return m_processor; }
    qint64 disk() const { return m_disk; }

    // Processor names as the maker writes them, made shorter: without "(R)",
    // "(TM)", "CPU" and the speed, as "Intel Core i5-4200U".
    static QString tidy(QString processor);

private:
    QString m_name;
    QString m_serial;
    qint64 m_memory = 0;
    QString m_processor;
    qint64 m_disk = 0;
};
