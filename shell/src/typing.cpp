#include "typing.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIntValidator>
#include <QKeyEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QTouchEvent>
#include <QQuickItem>
#include <QQuickWindow>

Typing::Typing(QObject *parent) : QObject(parent)
{
#ifdef ALBATROSS_WAYLAND
    watchWaylandTyping(this);
#endif
    // Only Wayland loses what a program copied when it closes, and only there
    // can Albatross tell whether it holds it itself.
    if (QGuiApplication::platformName().startsWith(u"wayland")) {
        if (QClipboard *board = QGuiApplication::clipboard())
            connect(board, &QClipboard::dataChanged, this, &Typing::keep);
    }
}

namespace {

// A larger picture is not kept: it would take too much memory.
constexpr qsizetype largestPicture = 16 * 1024 * 1024;

}

void Typing::forget()
{
    m_kept = false;
    m_keptText.clear();
    m_keptHtml.clear();
    m_keptPicture.clear();
}

// In Wayland, Albatross is told what was copied when it gets the keys, and told
// that nothing is when the program it came from has closed. Then what was kept
// is offered by Albatross, which holds it from then on.
void Typing::keep()
{
    QClipboard *board = QGuiApplication::clipboard();
    // What Albatross copied itself, or put back, it holds already.
    if (board->ownsClipboard()) {
        forget();
        return;
    }
    const QMimeData *now = board->mimeData();
    if (!now || now->formats().isEmpty()) {
        if (!m_kept)
            return;
        auto *back = new QMimeData;
        if (!m_keptText.isEmpty())
            back->setText(m_keptText);
        if (!m_keptHtml.isEmpty())
            back->setHtml(m_keptHtml);
        if (!m_keptPicture.isEmpty())
            back->setData(QStringLiteral("image/png"), m_keptPicture);
        forget();
        board->setMimeData(back);
        return;
    }
    forget();
    // KeePassXC and others mark a password so, and take it away again later.
    if (now->data(QStringLiteral("x-kde-passwordManagerHint")) == "secret")
        return;
    if (now->hasText())
        m_keptText = now->text();
    if (now->hasHtml())
        m_keptHtml = now->html();
    if (now->hasFormat(QStringLiteral("image/png"))) {
        const QByteArray picture = now->data(QStringLiteral("image/png"));
        if (picture.size() <= largestPicture)
            m_keptPicture = picture;
    }
    m_kept = !m_keptText.isEmpty() || !m_keptHtml.isEmpty() || !m_keptPicture.isEmpty();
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

// As the keys, so that what holds the field, such as Inks, copies and pastes in
// its own way. When the keyboard on the screen has the keys, the field does it.
void Typing::copy(QObject *item)
{
    auto *field = qobject_cast<QQuickItem *>(item);
    if (field && field->hasActiveFocus())
        send(item, Qt::Key_C, {}, Qt::ControlModifier);
    else if (field)
        QMetaObject::invokeMethod(field, "copy");
}

void Typing::paste(QObject *item)
{
    auto *field = qobject_cast<QQuickItem *>(item);
    if (field && field->hasActiveFocus())
        send(item, Qt::Key_V, {}, Qt::ControlModifier);
    else if (field)
        QMetaObject::invokeMethod(field, "paste");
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
void Typing::send(QObject *item, int key, const QString &text, Qt::KeyboardModifiers modifiers)
{
    auto *field = qobject_cast<QQuickItem *>(item);
    if (!field)
        return;
    QObject *to = field;
    if (field->hasActiveFocus() && field->window())
        to = field->window();
    QKeyEvent press(QEvent::KeyPress, key, modifiers, text);
    QCoreApplication::sendEvent(to, &press);
    QKeyEvent release(QEvent::KeyRelease, key, modifiers, text);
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
