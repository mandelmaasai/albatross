#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// Cloud games: Microsoft's page for Xbox games over the internet, in Firefox with a
// profile of its own (~/.local/share/albatross/cloud-games), so that signing in to
// Microsoft is kept there and not in the ordinary browser, and the ordinary
// browser's cookies are not seen there. Its window goes by a name of its own
// (appId), by which Albatross tells it from the ordinary browser.
//
// Firefox's own bars are hidden (a userChrome.css of its own), so the page fills the
// room below the strip with the albatross button, as any other program's window.
// Not Firefox's kiosk mode: that fills the whole screen, over the strip, and a
// finger could no longer get out.
class CloudGames : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Firefox is on the computer.
    Q_PROPERTY(bool available READ available CONSTANT)
    // What its window calls itself.
    Q_PROPERTY(QString appId READ appId CONSTANT)
    // Its profile is there, so it may be signed in.
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY signedInChanged)

public:
    explicit CloudGames(QObject *parent = nullptr);

    bool available() const;
    static QString appId() { return QStringLiteral("albatross-cloud-games"); }
    bool signedIn() const;
    // Where the profile is.
    static QString folder();

    // Starts it, with its profile made ready. "ready", "waiting" when the video codec
    // that the games need is not in the profile yet (Firefox fetches it a minute or
    // two after it starts), or "" if it did not start. Started a moment ago and
    // asked again, it is not started a second time.
    Q_INVOKABLE QString start();
    // Its window has appeared: pressed again from now on, it is started again
    // once the window is gone.
    Q_INVOKABLE void appeared();
    // Removes the profile, and with it the signing in. To be called when its
    // window is closed.
    Q_INVOKABLE void forget();

signals:
    void signedInChanged();

private:
    QElapsedTimer m_started;
    QString m_how;
};
