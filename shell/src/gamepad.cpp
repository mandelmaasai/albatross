#include "gamepad.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QWindow>

#ifdef ALBATROSS_SDL
#include <SDL3/SDL.h>
#endif

namespace {

// After this long an arrow held down repeats, and then this often, as a key does.
constexpr int firstRepeat = 400;
constexpr int nextRepeat = 110;

int keyOf(const QString &button)
{
    if (button == u"choose")
        return Qt::Key_Return;
    if (button == u"back")
        return Qt::Key_Escape;
    if (button == u"up")
        return Qt::Key_Up;
    if (button == u"down")
        return Qt::Key_Down;
    if (button == u"left")
        return Qt::Key_Left;
    if (button == u"right")
        return Qt::Key_Right;
    return 0;
}

bool arrow(int key)
{
    return key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Left || key == Qt::Key_Right;
}

#ifdef ALBATROSS_SDL
QString buttonName(Uint8 button)
{
    switch (button) {
    // By where they lie, not by what is written on them: the lower one is A on
    // an Xbox controller and the cross on a PlayStation one.
    case SDL_GAMEPAD_BUTTON_SOUTH:
        return QStringLiteral("choose");
    case SDL_GAMEPAD_BUTTON_EAST:
        return QStringLiteral("back");
    case SDL_GAMEPAD_BUTTON_GUIDE:
        return QStringLiteral("home");
    case SDL_GAMEPAD_BUTTON_DPAD_UP:
        return QStringLiteral("up");
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
        return QStringLiteral("down");
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
        return QStringLiteral("left");
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
        return QStringLiteral("right");
    default:
        return {};
    }
}

QString kindOf(SDL_GamepadType type)
{
    switch (type) {
    case SDL_GAMEPAD_TYPE_XBOX360:
    case SDL_GAMEPAD_TYPE_XBOXONE:
        return QStringLiteral("xbox");
    case SDL_GAMEPAD_TYPE_PS3:
    case SDL_GAMEPAD_TYPE_PS4:
    case SDL_GAMEPAD_TYPE_PS5:
        return QStringLiteral("playstation");
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return QStringLiteral("nintendo");
    default:
        return QStringLiteral("other");
    }
}
#endif

}

Gamepad::Gamepad(QObject *parent) : QObject(parent)
{
    connect(&m_repeat, &QTimer::timeout, this, &Gamepad::repeat);
#ifdef ALBATROSS_SDL
    // SDL must leave Ctrl+C and the like to the program, and tell of the
    // controllers also when it has no window of its own in front: it has none.
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (!qEnvironmentVariableIsSet("ALBATROSS_NO_GAMEPAD") && SDL_Init(SDL_INIT_GAMEPAD)) {
        m_sdl = true;
        connect(&m_poll, &QTimer::timeout, this, &Gamepad::poll);
        // Once a second for a controller that comes; often while one is there.
        m_poll.start(1000);
        poll();
    }
#endif
}

Gamepad::~Gamepad()
{
#ifdef ALBATROSS_SDL
    if (m_sdl)
        SDL_Quit();
#endif
}

void Gamepad::pretend(const QVariantList &connected)
{
    m_connected = connected;
    emit connectedChanged();
}

void Gamepad::send(int key, bool down, bool repeat)
{
    QWindow *target = nullptr;
    if (down) {
        // Only into a window of Albatross that is in front.
        target = QGuiApplication::focusWindow();
        if (!target)
            return;
        if (!repeat)
            m_held.insert(key, target);
    } else {
        // Let go in the window that had it pressed, whichever is in front now.
        if (!m_held.contains(key))
            return;
        target = m_held.take(key);
        if (!target)
            return;
    }
    QString text;
    if (key == Qt::Key_Return)
        text = QStringLiteral("\r");
    else if (key == Qt::Key_Escape)
        text = QStringLiteral("\x1b");
    QKeyEvent event(down ? QEvent::KeyPress : QEvent::KeyRelease, key, Qt::NoModifier, text, repeat);
    QCoreApplication::sendEvent(target, &event);
}

void Gamepad::press(const QString &button, bool down)
{
    if (button == u"home") {
        if (down)
            emit homePressed();
        else
            emit homeReleased();
        return;
    }
    const int key = keyOf(button);
    if (!key)
        return;
    if (arrow(key)) {
        direction(key, down);
        return;
    }
    if (down == m_held.contains(key))
        return;
    send(key, down, false);
}

void Gamepad::direction(int key, bool down)
{
    if (down) {
        if (m_held.contains(key))
            return;
        send(key, true, false);
        if (m_held.contains(key)) {
            m_repeating = key;
            m_repeat.start(firstRepeat);
        }
        return;
    }
    if (m_repeating == key) {
        m_repeating = 0;
        m_repeat.stop();
    }
    send(key, false, false);
}

void Gamepad::repeat()
{
    const QPointer<QWindow> target = m_held.value(m_repeating);
    // Not into a window that is no longer in front.
    if (!m_repeating || !target || target != QGuiApplication::focusWindow()) {
        m_repeat.stop();
        return;
    }
    m_repeat.setInterval(nextRepeat);
    send(m_repeating, true, true);
}

void Gamepad::stick(qreal x, qreal y)
{
    // Past most of the way it counts, and it is let go well before the middle,
    // so that a hand that shakes a little does not press it again.
    const qreal far = qMax(qAbs(x), qAbs(y));
    int wanted = m_stick;
    if (far < 0.35)
        wanted = 0;
    else if (far > 0.6)
        wanted = qAbs(x) > qAbs(y) ? (x > 0 ? Qt::Key_Right : Qt::Key_Left)
                                   : (y > 0 ? Qt::Key_Down : Qt::Key_Up);
    if (wanted == m_stick)
        return;
    if (m_stick)
        direction(m_stick, false);
    m_stick = wanted;
    if (wanted)
        direction(wanted, true);
}

void Gamepad::poll()
{
#ifdef ALBATROSS_SDL
    bool changed = false;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_GAMEPAD_ADDED:
            SDL_OpenGamepad(event.gdevice.which);
            changed = true;
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            if (SDL_Gamepad *gone = SDL_GetGamepadFromID(event.gdevice.which))
                SDL_CloseGamepad(gone);
            // What it held is let go.
            stick(0, 0);
            for (const int key : m_held.keys())
                send(key, false, false);
            m_repeating = 0;
            m_repeat.stop();
            changed = true;
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP: {
            const QString name = buttonName(event.gbutton.button);
            if (!name.isEmpty())
                press(name, event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN);
            break;
        }
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            if (event.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX || event.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
                SDL_Gamepad *pad = SDL_GetGamepadFromID(event.gaxis.which);
                if (pad) {
                    stick(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0,
                          SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0);
                }
            }
            break;
        default:
            break;
        }
    }
    if (!changed)
        return;
    QVariantList list;
    int count = 0;
    if (SDL_JoystickID *ids = SDL_GetGamepads(&count)) {
        for (int i = 0; i < count; ++i) {
            SDL_Gamepad *pad = SDL_GetGamepadFromID(ids[i]);
            if (!pad)
                continue;
            const char *name = SDL_GetGamepadName(pad);
            list.append(QVariantMap{{QStringLiteral("name"), QString::fromUtf8(name ? name : "Game controller")},
                                    {QStringLiteral("kind"), kindOf(SDL_GetGamepadType(pad))}});
        }
        SDL_free(ids);
    }
    m_connected = list;
    m_poll.setInterval(list.isEmpty() ? 1000 : 16);
    emit connectedChanged();
#endif
}
