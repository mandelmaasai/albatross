#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QPointF>
#include <QString>
#include <QtQml/qqmlregistration.h>

class QQuickWindow;
class QTouchEvent;

// What the keyboard on the screen writes, and where (ScreenKeyboard.qml).
//
// In Albatross's own window it writes in the field that has the keys, as a real
// keyboard does: each key is handed to it as a key press, so that a field takes
// it as it takes any other.
//
// Other programs, such as Firefox, say through the window manager when they wait
// for writing, and what kind (waylandtyping.cpp). Albatross is then their input
// method, which the keyboard on the screen writes through. Only on Linux, and only
// while "outside" is on; elsewhere the tests tell with setOutsideKind().
//
// It also keeps what another program copied: in Wayland it is lost when that
// program closes, and Albatross closes programs by itself (the three apps that
// stay open). Then Albatross offers it instead. Only text, formatted text,
// pictures and files copied, only in memory, and never what a password manager
// marks as secret; it is forgotten when Albatross ends, at sign-out. Through the
// window manager, all that is copied (waylandclipboard.cpp); where that cannot
// be, what Albatross sees when it gets the keys afterwards.
class Typing : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The keyboard on the screen is to come by itself for other programs too.
    Q_PROPERTY(bool outside READ outside WRITE setOutside NOTIFY outsideChanged)
    // What another program waits for: empty when nothing, else as kindOf().
    Q_PROPERTY(QString outsideKind READ outsideKind NOTIFY outsideKindChanged)
    // Something has been copied, in any program, that can be pasted.
    Q_PROPERTY(bool copied READ copied NOTIFY copiedChanged)

public:
    explicit Typing(QObject *parent = nullptr);

    // What can be written in an item: empty if nothing, "letters", "digits",
    // "decimal" (with a point) or "phone" (with a plus).
    Q_INVOKABLE QString kindOf(QObject *item) const;
    // Hands a field what was pressed: text, erase or Enter.
    Q_INVOKABLE void type(QObject *item, const QString &text);
    Q_INVOKABLE void erase(QObject *item);
    Q_INVOKABLE void enter(QObject *item);
    // Copies what is chosen in a field, or puts what was copied where the writing
    // is, as Ctrl+C and Ctrl+V do.
    Q_INVOKABLE void copy(QObject *item);
    Q_INVOKABLE void paste(QObject *item);
    // Chooses one step further in a field, as Shift and an arrow do: for Select
    // on the keyboard on the screen, walked with the arrows or a controller. In a
    // field of one line, up and down choose to its start and its end.
    Q_INVOKABLE void choose(QObject *item, int key);
    // Tells, with pressed(), where a window is pressed or touched, before what
    // is there gets it: a press beside the keyboard puts it away. And, with
    // doubleTapped(), where a finger taps twice on writing.
    Q_INVOKABLE void watch(QObject *window);

    bool outside() const { return m_outside; }
    void setOutside(bool outside);
    QString outsideKind() const { return m_outsideKind; }
    void setOutsideKind(const QString &kind);

    // The same, for the other program that waits for writing.
    Q_INVOKABLE void typeOutside(const QString &text);
    Q_INVOKABLE void eraseOutside();
    Q_INVOKABLE void enterOutside();
    // Copy and Paste there, as Ctrl+C and Ctrl+V: what is chosen there is not
    // told to Albatross.
    Q_INVOKABLE void copyOutside();
    Q_INVOKABLE void pasteOutside();

    bool copied() const { return m_copied; }
    void setCopied(bool copied);

signals:
    // Where in the window, in its own coordinates.
    void pressed(QObject *window, qreal x, qreal y);
    // A finger tapped twice on writing that can be chosen, once it has had the
    // taps: where in the item, in its own coordinates. A mouse chooses by itself.
    void doubleTapped(QObject *window, QObject *item, qreal x, qreal y);
    void outsideChanged();
    void outsideKindChanged();
    // For the part that speaks to the window manager.
    void typedOutside(const QString &text);
    void erasedOutside();
    void enteredOutside();
    void copyingOutside();
    void pastingOutside();
    void copiedChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void send(QObject *item, int key, const QString &text,
              Qt::KeyboardModifiers modifiers = Qt::NoModifier);
    // When what is copied changes.
    void keep();
    void forget();
    // Follows a finger, to tell a double tap.
    void touched(QObject *window, const QTouchEvent *touch);
    void tappedTwice(QQuickWindow *window, QPointF at);

    // What another program copied, for when it closes.
    bool m_kept = false;
    QString m_keptText;
    QString m_keptHtml;
    QByteArray m_keptPicture;

    bool m_outside = false;
    QString m_outsideKind;
    bool m_copied = false;

    // The tap now, and the one before it, for a double tap.
    QElapsedTimer m_clock;
    QPointF m_tapAt;
    qint64 m_tapTime = -1;
    bool m_tapMoved = false;
    bool m_secondTap = false;
    QPointF m_lastTapAt;
    qint64 m_lastTapTime = -1;
};

#ifdef ALBATROSS_WAYLAND
// Makes Albatross the input method of the other programs while typing->outside().
void watchWaylandTyping(Typing *typing);
// Keeps all that is copied, in any program, through the window manager, and offers what
// Albatross copies there at once (waylandclipboard.cpp). False when the window manager
// does not let it: then only what Albatross sees when it gets the keys is kept.
bool keepWaylandClipboard(Typing *typing);
#endif
