#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Turns the computer off or starts it anew. On Linux this is asked of systemd,
// which lets whoever sits at the computer do it. The prototype on other systems
// leaves the computer alone: "shut down" quits Albatross, and "restart" starts
// Albatross again, at the login screen.
//
// With ALBATROSS_POWER=pretend nothing is done, for the tests.
//
// Before the computer goes to sleep, as when the lid is closed, the screen is
// to be locked, so that nobody who opens it again finds the profile open. With
// watchesSleep, installed on Linux, systemd waits (a few seconds at most) after
// sleeping() until readyToSleep() is called.
class Power : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool watchesSleep READ watchesSleep WRITE setWatchesSleep NOTIFY watchesSleepChanged)

public:
    using QObject::QObject;
    ~Power() override;

    Q_INVOKABLE void shutDown();
    Q_INVOKABLE void restart();

    bool watchesSleep() const { return m_watchesSleep; }
    void setWatchesSleep(bool watches);
    // The screen is locked: the computer may go to sleep now.
    Q_INVOKABLE void readyToSleep();

signals:
    // "poweroff" or "reboot", also when pretending.
    void asked(const QString &what);
    void watchesSleepChanged();
    // The computer is about to go to sleep.
    void sleeping();

private slots:
    void prepareForSleep(bool starting);

private:
    bool pretending(const QString &what);
    // Asks systemd to wait for readyToSleep() the next time.
    void holdSleep();

    bool m_watchesSleep = false;
    // While systemd is to wait: what it gave for that, closed to let it go on.
    int m_hold = -1;
};
