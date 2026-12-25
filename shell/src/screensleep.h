#pragma once

#include <QObject>
#include <QProcess>
#include <QtQml/qqmlregistration.h>

// The screen goes dark when nobody has used the computer for a while (Settings,
// Devices, Screen). swayidle tells when that time has passed and when the
// computer is used again, through the compositor's ext-idle-notify; a video that
// plays in Firefox holds it off (idle-inhibit). wlopm turns the screen off and on.
// Both are small programs from Debian, and nothing runs where they are missing,
// as on the Mac. ALBATROSS_SWAYIDLE and ALBATROSS_WLOPM stand in for the tests.
class ScreenSleep : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // After how many minutes; 0 for never.
    Q_PROPERTY(int minutes READ minutes WRITE setMinutes NOTIFY minutesChanged)
    // Whether it can be done here.
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    explicit ScreenSleep(QObject *parent = nullptr);
    ~ScreenSleep() override;

    int minutes() const { return m_minutes; }
    void setMinutes(int minutes);
    static bool available();

signals:
    void minutesChanged();
    // The time has passed, and the screen is going dark.
    void idle();
    // Used again: the screen is on.
    void resumed();

private:
    void restart();
    void stop();
    static void screen(bool on);

    int m_minutes = 0;
    QProcess *m_watch = nullptr;
    QByteArray m_line;
    bool m_dark = false;
};
