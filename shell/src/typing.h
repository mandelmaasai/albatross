#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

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
// It also keeps what another program copied, when Albatross sees it: in Wayland
// it is lost when that program closes, and Albatross closes programs by itself
// (the three apps that stay open). Then Albatross offers it instead. Only text,
// formatted text and pictures, only in memory, and never what a password manager
// marks as secret; it is forgotten when Albatross ends, at sign-out.
class Typing : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The keyboard on the screen is to come by itself for other programs too.
    Q_PROPERTY(bool outside READ outside WRITE setOutside NOTIFY outsideChanged)
    // What another program waits for: empty when nothing, else as kindOf().
    Q_PROPERTY(QString outsideKind READ outsideKind NOTIFY outsideKindChanged)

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
    // Tells, with pressed(), where a window is pressed or touched, before what
    // is there gets it: a press beside the keyboard puts it away.
    Q_INVOKABLE void watch(QObject *window);

    bool outside() const { return m_outside; }
    void setOutside(bool outside);
    QString outsideKind() const { return m_outsideKind; }
    void setOutsideKind(const QString &kind);

    // The same, for the other program that waits for writing.
    Q_INVOKABLE void typeOutside(const QString &text);
    Q_INVOKABLE void eraseOutside();
    Q_INVOKABLE void enterOutside();

signals:
    // Where in the window, in its own coordinates.
    void pressed(QObject *window, qreal x, qreal y);
    void outsideChanged();
    void outsideKindChanged();
    // For the part that speaks to the window manager.
    void typedOutside(const QString &text);
    void erasedOutside();
    void enteredOutside();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void send(QObject *item, int key, const QString &text,
              Qt::KeyboardModifiers modifiers = Qt::NoModifier);
    // When what is copied changes.
    void keep();
    void forget();

    // What another program copied, for when it closes.
    bool m_kept = false;
    QString m_keptText;
    QString m_keptHtml;
    QByteArray m_keptPicture;

    bool m_outside = false;
    QString m_outsideKind;
};

#ifdef ALBATROSS_WAYLAND
// Makes Albatross the input method of the other programs while typing->outside().
void watchWaylandTyping(Typing *typing);
#endif
