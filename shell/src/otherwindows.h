#pragma once

#include <QMap>
#include <QObject>
#include <QQuickWindow>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// The windows of other programs, such as Firefox. Albatross cannot draw inside
// them, so above the one in front lies a strip with the albatross button, which
// closes it (WindowStrip.qml).
//
// On Linux the window manager tells which windows there are (waylandwindows.cpp).
// Elsewhere there are none, and the tests make up their own with update() and
// remove().
class OtherWindows : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // A window of another program is in front.
    Q_PROPERTY(bool inFront READ inFront NOTIFY inFrontChanged)
    // What that window calls itself.
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    // The windows of other programs, the one used last first. Each is an id, the
    // program's name for itself (appId), its title, when it was last used (in
    // milliseconds), whether it is the one in front and the screen it is on (its
    // name, such as "HDMI-A-1", or empty where that is not known). Dialogs that
    // belong to another window are not in it.
    Q_PROPERTY(QVariantList list READ list NOTIFY listChanged)
    // The screen is locked: nothing of the other programs, nor any notice or
    // keyboard over them, is to be seen or reached until the password is given.
    Q_PROPERTY(bool locked READ locked WRITE setLocked NOTIFY lockedChanged)
    // Whether a window can be put over every other window with placeCover(), as
    // installed on Linux. Elsewhere the lock is drawn in Albatross's own window.
    Q_PROPERTY(bool canCover READ canCover CONSTANT)
    // Each app of Albatross's own in a window of its own (AppWindow.qml) also with
    // one screen, as it is with the screens extended: to measure what it costs.
    // Turned on by the file ~/.config/albatross/app-windows (or settings-window,
    // its name while only Settings was tried), or ALBATROSS_APP_WINDOWS=1, when
    // Albatross starts.
    Q_PROPERTY(bool appWindows READ appWindows WRITE setAppWindows NOTIFY appWindowsChanged)

public:
    // The name Albatross's own window goes by, which main() gives it.
    static constexpr const char *own = "albatross";

    explicit OtherWindows(QObject *parent = nullptr);

    bool inFront() const { return m_inFront; }
    QString title() const { return m_title; }
    QVariantList list() const;
    bool locked() const { return m_locked; }
    void setLocked(bool locked);
    static bool canCover();
    bool appWindows() const { return m_appWindows; }
    void setAppWindows(bool apart);

    // Closes the window in front, if it is another program's.
    Q_INVOKABLE void close();
    // Closes one of the windows in the list.
    Q_INVOKABLE void closeWindow(quint64 id);
    // Brings a window in the list to the front.
    Q_INVOKABLE void activate(quint64 id);
    // Brings Albatross's own window to the front, above the other programs'.
    // With a title, the window of Albatross's own that has it, such as "Settings".
    Q_INVOKABLE void showAlbatross(const QString &title = QString());
    // Brings the browser's window to the front, if it has one. False if not.
    Q_INVOKABLE bool activateBrowser();
    // Brings the window of the program that calls itself appId to the front, if
    // there is one. False if not.
    Q_INVOKABLE bool activateApp(const QString &appId);
    // The window of another program that is in front on this screen, above
    // Albatross if it is there too, as in the list; empty if there is none.
    Q_INVOKABLE QVariantMap frontOn(const QString &screen) const;
    // Moves a window to the next screen, the way given ("left", "right", "up" or
    // "down"), and brings it to the front there. The id 0 is Albatross's own window.
    Q_INVOKABLE void moveToScreen(quint64 id, const QString &direction);
    // The same for a window of Albatross's own other than the main one, by its title.
    Q_INVOKABLE void moveOwnToScreen(const QString &title, const QString &direction);
    // The screen a window of Albatross's own is on, by its title, as the window
    // manager says: Qt knows it only a while after the window is shown. Empty
    // when not known (not on Linux, or not yet).
    Q_INVOKABLE QString screenOfOwn(const QString &title) const;
    // Puts a window along the top of the screen, above other programs' windows,
    // which get the room below it. To be called before it is first shown, and
    // again if its height changes.
    Q_INVOKABLE void placeStrip(QQuickWindow *strip);
    // Puts a small window in the lower right corner, above every other window,
    // without taking the keys or any room. For the notices (NoticeWindow.qml).
    Q_INVOKABLE void placeNotice(QQuickWindow *notice, int margin);
    // Puts a window along the bottom of the screen, above every other window,
    // without taking the keys; the program above gets the room that is left.
    // For the keyboard on the screen (KeyboardWindow.qml). Again if its height
    // changes.
    Q_INVOKABLE void placeKeyboard(QQuickWindow *keyboard);
    // Puts a window under every other on its screen, over all of it, for the
    // background of a screen that Albatross is not on (BackdropWindow.qml).
    Q_INVOKABLE void placeBackdrop(QQuickWindow *backdrop);
    // Puts a small window in the upper right corner of its screen, above every
    // other window, without taking the keys or any room (ScreenNameWindow.qml).
    Q_INVOKABLE void placeCorner(QQuickWindow *corner, int margin);
    // Puts a window over the whole screen, above every other window and panel,
    // for the lock (LockWindow.qml). With takesKeys, every key goes to it and to
    // nothing else while it is there. To be called before it is first shown.
    Q_INVOKABLE void placeCover(QQuickWindow *cover, bool takesKeys);

    // A window has appeared or changed. "activated": it is the one typed in.
    // "child": a dialog that belongs to another window.
    void update(quint64 id, const QString &appId, const QString &title, bool activated,
                bool child = false);
    void remove(quint64 id);
    // The screen a window is on, by its name.
    void setScreen(quint64 id, const QString &screen);

signals:
    void inFrontChanged();
    void titleChanged();
    void listChanged();
    void lockedChanged();
    void closeAsked(quint64 id);
    void activateAsked(quint64 id);
    void albatrossAsked(const QString &title);
    void appWindowsChanged();
    void moveAsked(quint64 id, const QString &direction);

private:
    struct Entry {
        bool other = false;
        bool child = false;
        QString appId;
        QString title;
        // When it was last in front, in milliseconds.
        qint64 used = 0;
        QString screen;
    };

    bool otherInFront() const { return m_windows.value(m_front).other; }
    void look();
    void show(bool inFront);

    QMap<quint64, Entry> m_windows;
    quint64 m_front = 0;
    bool m_inFront = false;
    bool m_locked = false;
    bool m_appWindows = false;
    QString m_title;
    // When a window closes, the next one is in front a moment later. Waiting for
    // that keeps the strip from blinking.
    QTimer m_settle;
};

#ifdef ALBATROSS_WAYLAND
// Tells "windows" about the windows there are, if the window manager can.
void watchWaylandWindows(OtherWindows *windows);
#endif
