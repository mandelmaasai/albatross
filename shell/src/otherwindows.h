#pragma once

#include <QMap>
#include <QObject>
#include <QQuickWindow>
#include <QTimer>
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

public:
    // The name Albatross's own window goes by, which main() gives it.
    static constexpr const char *own = "albatross";

    explicit OtherWindows(QObject *parent = nullptr);

    bool inFront() const { return m_inFront; }
    QString title() const { return m_title; }

    // Closes the window in front, if it is another program's.
    Q_INVOKABLE void close();
    // Puts a window along the top of the screen, above other programs' windows,
    // which get the room below it. To be called before it is first shown, and
    // again if its height changes.
    Q_INVOKABLE void placeStrip(QQuickWindow *strip);

    // A window has appeared or changed. "activated": it is the one typed in.
    void update(quint64 id, const QString &appId, const QString &title, bool activated);
    void remove(quint64 id);

signals:
    void inFrontChanged();
    void titleChanged();
    void closeAsked(quint64 id);

private:
    struct Entry {
        bool other = false;
        QString title;
    };

    bool otherInFront() const { return m_windows.value(m_front).other; }
    void look();
    void show(bool inFront);

    QMap<quint64, Entry> m_windows;
    quint64 m_front = 0;
    bool m_inFront = false;
    QString m_title;
    // When a window closes, the next one is in front a moment later. Waiting for
    // that keeps the strip from blinking.
    QTimer m_settle;
};

#ifdef ALBATROSS_WAYLAND
// Tells "windows" about the windows there are, if the window manager can.
void watchWaylandWindows(OtherWindows *windows);
#endif
