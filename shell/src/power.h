#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Turns the computer off or starts it anew. On Linux this is asked of systemd,
// which lets whoever sits at the computer do it. The prototype on other systems
// leaves the computer alone: "shut down" quits Albatross, and "restart" starts
// Albatross again, at the login screen.
//
// With ALBATROSS_POWER=pretend nothing is done, for the tests.
class Power : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    Q_INVOKABLE void shutDown();
    Q_INVOKABLE void restart();

signals:
    // "poweroff" or "reboot", also when pretending.
    void asked(const QString &what);

private:
    bool pretending(const QString &what);
};
