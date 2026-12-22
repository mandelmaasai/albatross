#include "typing.h"

#include <QCoreApplication>
#include <QIntValidator>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTouchEvent>
#include <QQuickItem>
#include <QQuickWindow>

Typing::Typing(QObject *parent) : QObject(parent)
{
#ifdef ALBATROSS_WAYLAND
    watchWaylandTyping(this);
#endif
}

QString Typing::kindOf(QObject *item) const
{
    auto *field = qobject_cast<QQuickItem *>(item);
    if (!field || !(field->inherits("QQuickTextInput") || field->inherits("QQuickTextEdit"))
            || field->property("readOnly").toBool() || !field->isEnabled()) {
        return {};
    }
    const auto hints = Qt::InputMethodHints(field->inputMethodQuery(Qt::ImHints).toInt());
    if (hints & Qt::ImhDialableCharactersOnly)
        return QStringLiteral("phone");
    if (hints & Qt::ImhFormattedNumbersOnly)
        return QStringLiteral("decimal");
    if (hints & Qt::ImhDigitsOnly
            || qobject_cast<QIntValidator *>(field->property("validator").value<QObject *>())) {
        return QStringLiteral("digits");
    }
    return QStringLiteral("letters");
}

void Typing::type(QObject *item, const QString &text)
{
    for (const QChar one : text) {
        // Qt names the keys of plain letters, digits and signs by the capital.
        const char16_t upper = one.toUpper().unicode();
        send(item, upper >= 0x20 && upper <= 0xff ? int(upper) : int(Qt::Key_unknown),
             QString(one));
    }
}

void Typing::erase(QObject *item)
{
    send(item, Qt::Key_Backspace, {});
}

void Typing::enter(QObject *item)
{
    send(item, Qt::Key_Return, QStringLiteral("\r"));
}

void Typing::watch(QObject *window)
{
    if (window)
        window->installEventFilter(this);
}

bool Typing::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        const QPointF at = static_cast<QMouseEvent *>(event)->position();
        emit pressed(watched, at.x(), at.y());
    } else if (event->type() == QEvent::TouchBegin) {
        const auto *touch = static_cast<QTouchEvent *>(event);
        if (!touch->points().isEmpty()) {
            const QPointF at = touch->points().first().position();
            emit pressed(watched, at.x(), at.y());
        }
    }
    return false;
}

// As from a real keyboard: through the window, so that what holds the field
// also sees the key, as long as the field has the keys. Otherwise, as when the
// keyboard on the screen is walked with the arrows, to the field itself.
void Typing::send(QObject *item, int key, const QString &text)
{
    auto *field = qobject_cast<QQuickItem *>(item);
    if (!field)
        return;
    QObject *to = field;
    if (field->hasActiveFocus() && field->window())
        to = field->window();
    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier, text);
    QCoreApplication::sendEvent(to, &press);
    QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier, text);
    QCoreApplication::sendEvent(to, &release);
}

void Typing::setOutside(bool outside)
{
    if (m_outside == outside)
        return;
    m_outside = outside;
    emit outsideChanged();
    if (!outside)
        setOutsideKind({});
}

void Typing::setOutsideKind(const QString &kind)
{
    if (m_outsideKind == kind)
        return;
    m_outsideKind = kind;
    emit outsideKindChanged();
}

void Typing::typeOutside(const QString &text)
{
    if (!m_outsideKind.isEmpty() && !text.isEmpty())
        emit typedOutside(text);
}

void Typing::eraseOutside()
{
    if (!m_outsideKind.isEmpty())
        emit erasedOutside();
}

void Typing::enterOutside()
{
    if (!m_outsideKind.isEmpty())
        emit enteredOutside();
}
