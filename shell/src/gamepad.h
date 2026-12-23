#pragma once

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

class QWindow;

// Game controllers, read with SDL, which knows the buttons of most of them (Xbox,
// PlayStation, Switch and many more), so that nothing has to be set up.
//
// While a window of Albatross is in front they are its keyboard: the cross and the
// left stick are the arrows, the lower button (A, or the cross on PlayStation) is
// Enter, and the right one (B, or the circle) is Esc, held as Esc is held. While
// another program is in front, such as a game, nothing is done with them, except
// that the middle button (Xbox, PS) is told of, for the way back to Albatross.
// Albatross never takes a controller away from a program: they read it as well.
//
// Without SDL, as on the Mac, there are no controllers; the tests press buttons
// with press().
class Gamepad : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // As {name, kind}, kind being xbox, playstation, nintendo or other.
    Q_PROPERTY(QVariantList connected READ connected NOTIFY connectedChanged)

public:
    explicit Gamepad(QObject *parent = nullptr);
    ~Gamepad() override;

    QVariantList connected() const { return m_connected; }

    // A button pressed or let go: choose, back, home, up, down, left or right.
    Q_INVOKABLE void press(const QString &button, bool down);
    // The left stick, each from -1 to 1, with down and right positive.
    Q_INVOKABLE void stick(qreal x, qreal y);
    // For the tests and the page under Settings: controllers as SDL would give them.
    Q_INVOKABLE void pretend(const QVariantList &connected);

signals:
    void connectedChanged();
    // The middle button, wherever one is.
    void homePressed();
    void homeReleased();

private:
    void direction(int key, bool down);
    void send(int key, bool down, bool repeat);
    void repeat();
    void poll();

    QVariantList m_connected;
    // The keys held down, and the window that got each.
    QHash<int, QPointer<QWindow>> m_held;
    // The arrow that is repeated while held, or 0.
    int m_repeating = 0;
    // The arrow the stick is held towards, or 0.
    int m_stick = 0;
    QTimer m_repeat;
    QTimer m_poll;
    bool m_sdl = false;
};
