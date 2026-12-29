#include "typing.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIntValidator>
#include <QKeyEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QPointer>
#include <QStyleHints>
#include <QTimer>
#include <QTouchEvent>
#include <QQuickItem>
#include <QQuickWindow>

#include <algorithm>
#include <cmath>

Typing::Typing(QObject *parent) : QObject(parent)
{
    m_clock.start();
#ifdef ALBATROSS_WAYLAND
    watchWaylandTyping(this);
#endif
    // Only Wayland loses what a program copied when it closes, and only there
    // can Albatross tell whether it holds it itself. Through the window manager
    // all of it is kept; else what Albatross sees.
    if (QGuiApplication::platformName().startsWith(u"wayland")) {
#ifdef ALBATROSS_WAYLAND
        // It also tells whether something is copied.
        if (keepWaylandClipboard(this))
            return;
#endif
        if (QClipboard *board = QGuiApplication::clipboard())
            connect(board, &QClipboard::dataChanged, this, &Typing::keep);
    }
    // Else as far as Albatross is told.
    if (QClipboard *board = QGuiApplication::clipboard()) {
        const auto look = [this, board] {
            const QMimeData *now = board->mimeData();
            setCopied(now && !now->formats().isEmpty());
        };
        connect(board, &QClipboard::dataChanged, this, look);
        look();
    }
}

namespace {

// A larger picture is not kept: it would take too much memory.
constexpr qsizetype largestPicture = 16 * 1024 * 1024;

bool isWriting(const QQuickItem *item)
{
    return item && (item->inherits("QQuickTextInput") || item->inherits("QQuickTextEdit"));
}

// The writing at a point of the window, in what is drawn on top.
QQuickItem *writingAt(QQuickItem *item, QPointF at)
{
    if (!item->isVisible() || !item->isEnabled() || item->opacity() <= 0)
        return nullptr;
    const QPointF here = item->mapFromScene(at);
    if (item->clip() && !item->contains(here))
        return nullptr;
    QList<QQuickItem *> children = item->childItems();
    std::stable_sort(children.begin(), children.end(),
                     [](QQuickItem *a, QQuickItem *b) { return a->z() < b->z(); });
    for (auto it = children.crbegin(); it != children.crend(); ++it) {
        if (QQuickItem *found = writingAt(*it, at))
            return found;
    }
    return isWriting(item) && item->contains(here) ? item : nullptr;
}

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
    if (!field || !field->isEnabled())
        return {};
    // Something written in that is not a field, such as the terminal, says which
    // keyboard it wants.
    const QString own = field->property("screenKeyboard").toString();
    if (!own.isEmpty())
        return own;
    if (!(field->inherits("QQuickTextInput") || field->inherits("QQuickTextEdit"))
            || field->property("readOnly").toBool()) {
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

void Typing::choose(QObject *item, int key)
{
    auto *field = qobject_cast<QQuickItem *>(item);
    if (!field)
        return;
    if ((key == Qt::Key_Up || key == Qt::Key_Down) && field->inherits("QQuickTextInput")) {
        const int to = key == Qt::Key_Up ? 0 : field->property("length").toInt();
        QMetaObject::invokeMethod(field, "moveCursorSelection", Q_ARG(int, to));
        return;
    }
    if (key == Qt::Key_Left || key == Qt::Key_Right || key == Qt::Key_Up || key == Qt::Key_Down)
        send(item, key, {}, Qt::ShiftModifier);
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
    if (event->type() == QEvent::TouchBegin || event->type() == QEvent::TouchUpdate
            || event->type() == QEvent::TouchEnd) {
        touched(watched, static_cast<QTouchEvent *>(event));
    }
    return false;
}

// Two taps by one finger, close in time and place, as two clicks are a double click.
void Typing::touched(QObject *window, const QTouchEvent *touch)
{
    if (touch->points().isEmpty())
        return;
    const QPointF at = touch->points().first().position();
    const QStyleHints *hints = QGuiApplication::styleHints();
    const qreal near = std::max(hints->touchDoubleTapDistance(), 24);
    const auto apart = [](QPointF a, QPointF b) { return std::hypot(a.x() - b.x(), a.y() - b.y()); };
    switch (touch->type()) {
    case QEvent::TouchBegin: {
        const qint64 now = m_clock.elapsed();
        m_secondTap = touch->points().size() == 1 && m_lastTapTime >= 0
                      && now - m_lastTapTime <= hints->mouseDoubleClickInterval()
                      && apart(at, m_lastTapAt) <= near;
        m_tapAt = at;
        m_tapTime = now;
        m_tapMoved = touch->points().size() != 1;
        break;
    }
    case QEvent::TouchUpdate:
        if (touch->points().size() != 1 || apart(at, m_tapAt) > near)
            m_tapMoved = true;
        break;
    default:
        if (m_tapTime < 0 || m_tapMoved || apart(at, m_tapAt) > near) {
            m_lastTapTime = -1;
        } else if (m_secondTap) {
            // A third tap is not a second double tap.
            m_lastTapTime = -1;
            QPointer<QQuickWindow> to = qobject_cast<QQuickWindow *>(window);
            const QPointF where = m_tapAt;
            // Once the taps have done what they do, as moving the cursor there.
            QTimer::singleShot(0, this, [this, to, where] {
                if (to)
                    tappedTwice(to, where);
            });
        } else {
            m_lastTapAt = m_tapAt;
            m_lastTapTime = m_tapTime;
        }
        m_tapTime = -1;
        m_secondTap = false;
    }
}

// The field the taps went to, or else the writing drawn there.
void Typing::tappedTwice(QQuickWindow *window, QPointF at)
{
    QQuickItem *item = window->activeFocusItem();
    if (!isWriting(item) || !item->contains(item->mapFromScene(at)))
        item = writingAt(window->contentItem(), at);
    if (!item)
        return;
    const QPointF here = item->mapFromScene(at);
    emit doubleTapped(window, item, here.x(), here.y());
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

void Typing::copyOutside()
{
    if (!m_outsideKind.isEmpty())
        emit copyingOutside();
}

void Typing::pasteOutside()
{
    if (!m_outsideKind.isEmpty())
        emit pastingOutside();
}

void Typing::setCopied(bool copied)
{
    if (m_copied == copied)
        return;
    m_copied = copied;
    emit copiedChanged();
}
