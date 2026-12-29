// Asks the window manager which windows there are, through the protocol made for
// taskbars (shell/protocols), and on which screen each is. Moves a window to
// another screen with a key that rc.xml gives labwc's MoveToOutput, pressed on a
// keyboard of Albatross's own that has only those keys: the protocol for taskbars
// cannot say where a window goes, and labwc takes keys from such a keyboard too.
// Only built on Linux.

#include "otherwindows.h"
#include "virtual-keyboard-unstable-v1-client-protocol.h"
#include "wlr-foreign-toplevel-management-unstable-v1-client-protocol.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QHash>
#include <QStringList>
#include <QTimer>

#include <cstring>
#include <sys/mman.h>
#include <unistd.h>

namespace {

class Watcher;

// F21 to F24, in the numbering of Linux, which is the keymap's less 8. rc.xml moves
// the window in front to the screen to the left, right, above and below with them.
constexpr uint32_t f21Key = 191;

constexpr char keymap[] = R"(xkb_keymap {
xkb_keycodes "albatross" {
    minimum = 8;
    maximum = 255;
    <FK21> = 199;
    <FK22> = 200;
    <FK23> = 201;
    <FK24> = 202;
};
xkb_types "albatross" { include "complete" };
xkb_compatibility "albatross" { include "complete" };
xkb_symbols "albatross" {
    key <FK21> { [ F21 ] };
    key <FK22> { [ F22 ] };
    key <FK23> { [ F23 ] };
    key <FK24> { [ F24 ] };
};
};
)";

// One window, as told so far. It is passed on when the window manager says done.
struct Toplevel {
    Watcher *watcher = nullptr;
    zwlr_foreign_toplevel_handle_v1 *handle = nullptr;
    quint64 id = 0;
    QString appId;
    QString title;
    bool activated = false;
    bool fullscreen = false;
    bool maximized = false;
    bool minimized = false;
    // When it was last asked to fill the room, in milliseconds, and whether it
    // is to be asked again when a second has gone.
    qint64 maximizeAsked = 0;
    bool askAgain = false;
    // A dialog, which belongs to another window.
    bool child = false;
    // The screens it is on, the one it came to last at the end.
    QList<wl_output *> outputs;
};

class Watcher : public QObject
{
public:
    Watcher(OtherWindows *windows, wl_display *display);
    ~Watcher() override;

    void add(zwlr_foreign_toplevel_handle_v1 *handle);
    void done(Toplevel *toplevel);
    void fill(quint64 id);
    void closed(Toplevel *toplevel);
    void close(quint64 id);
    void activate(quint64 id);
    void activateOwn(const QString &title);
    const Toplevel *own(const QString &title) const;
    void bind(wl_registry *registry, uint32_t name, uint32_t version);
    void bindSeat(wl_registry *registry, uint32_t name);
    void bindOutput(wl_registry *registry, uint32_t name, uint32_t version);
    void bindKeyboards(wl_registry *registry, uint32_t name);
    void outputGone(uint32_t name);
    void named(wl_output *output, const QString &name);
    // Whether the screen is one this watcher bound itself, not Qt's own.
    bool ownsOutput(wl_output *output) const;
    QString screenOf(const Toplevel *toplevel) const;
    void tellScreens();
    void move(quint64 id, const QString &direction);
    void finished();

private:
    OtherWindows *m_windows;
    wl_display *m_display;
    wl_registry *m_registry = nullptr;
    zwlr_foreign_toplevel_manager_v1 *m_manager = nullptr;
    // Asked for by the protocol when a window is brought to the front.
    wl_seat *m_seat = nullptr;
    QHash<quint64, Toplevel *> m_toplevels;
    quint64 m_last = 0;
    // The screens, by the registry's names for them, and what each is called.
    QHash<uint32_t, wl_output *> m_outputs;
    QHash<wl_output *, QString> m_outputNames;
    // The keyboard that moves windows, made the first time one is moved.
    zwp_virtual_keyboard_manager_v1 *m_keyboards = nullptr;
    zwp_virtual_keyboard_v1 *m_keyboard = nullptr;
    QElapsedTimer m_clock;
};

Toplevel *toplevelOf(void *data)
{
    return static_cast<Toplevel *>(data);
}

// The events about one window, in the order of the protocol.
const zwlr_foreign_toplevel_handle_v1_listener handleListener = {
    // title
    [](void *data, zwlr_foreign_toplevel_handle_v1 *, const char *title) {
        toplevelOf(data)->title = QString::fromUtf8(title);
    },
    // app_id
    [](void *data, zwlr_foreign_toplevel_handle_v1 *, const char *appId) {
        toplevelOf(data)->appId = QString::fromUtf8(appId);
    },
    // output_enter and output_leave. The window manager tells it once for each time
    // this program has bound the screen: Qt binds it too, and the screen Qt bound has
    // no name here. Only this watcher's own count, or a window on the screen that was
    // there first was said to be on no screen (tried on the test computer, 2026-12-29).
    [](void *data, zwlr_foreign_toplevel_handle_v1 *, wl_output *output) {
        Toplevel *toplevel = toplevelOf(data);
        if (!toplevel->watcher->ownsOutput(output))
            return;
        toplevel->outputs.removeAll(output);
        toplevel->outputs.append(output);
    },
    [](void *data, zwlr_foreign_toplevel_handle_v1 *, wl_output *output) {
        toplevelOf(data)->outputs.removeAll(output);
    },
    // state: all that hold now
    [](void *data, zwlr_foreign_toplevel_handle_v1 *, wl_array *states) {
        Toplevel *toplevel = toplevelOf(data);
        toplevel->activated = false;
        toplevel->fullscreen = false;
        toplevel->maximized = false;
        toplevel->minimized = false;
        const auto *state = static_cast<const uint32_t *>(states->data);
        for (size_t i = 0; i < states->size / sizeof(uint32_t); ++i) {
            if (state[i] == ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_ACTIVATED)
                toplevel->activated = true;
            else if (state[i] == ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_FULLSCREEN)
                toplevel->fullscreen = true;
            else if (state[i] == ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_MAXIMIZED)
                toplevel->maximized = true;
            else if (state[i] == ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_MINIMIZED)
                toplevel->minimized = true;
        }
    },
    // done
    [](void *data, zwlr_foreign_toplevel_handle_v1 *) {
        toplevelOf(data)->watcher->done(toplevelOf(data));
    },
    // closed
    [](void *data, zwlr_foreign_toplevel_handle_v1 *) {
        toplevelOf(data)->watcher->closed(toplevelOf(data));
    },
    // parent
    [](void *data, zwlr_foreign_toplevel_handle_v1 *, zwlr_foreign_toplevel_handle_v1 *parent) {
        toplevelOf(data)->child = parent != nullptr;
    },
};

const zwlr_foreign_toplevel_manager_v1_listener managerListener = {
    // toplevel
    [](void *data, zwlr_foreign_toplevel_manager_v1 *, zwlr_foreign_toplevel_handle_v1 *handle) {
        static_cast<Watcher *>(data)->add(handle);
    },
    // finished
    [](void *data, zwlr_foreign_toplevel_manager_v1 *) {
        static_cast<Watcher *>(data)->finished();
    },
};

// What a screen is called, such as "HDMI-A-1", as Qt's QScreen::name() has it.
const wl_output_listener outputListener = {
    // geometry, mode, done and scale
    [](void *, wl_output *, int32_t, int32_t, int32_t, int32_t, int32_t, const char *, const char *,
       int32_t) {},
    [](void *, wl_output *, uint32_t, int32_t, int32_t, int32_t) {},
    [](void *, wl_output *) {},
    [](void *, wl_output *, int32_t) {},
    // name
    [](void *data, wl_output *output, const char *name) {
        static_cast<Watcher *>(data)->named(output, QString::fromUtf8(name));
    },
    // description
    [](void *, wl_output *, const char *) {},
};

const wl_registry_listener registryListener = {
    // global
    [](void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version) {
        auto *watcher = static_cast<Watcher *>(data);
        if (std::strcmp(interface, zwlr_foreign_toplevel_manager_v1_interface.name) == 0)
            watcher->bind(registry, name, version);
        else if (std::strcmp(interface, wl_seat_interface.name) == 0)
            watcher->bindSeat(registry, name);
        else if (std::strcmp(interface, wl_output_interface.name) == 0)
            watcher->bindOutput(registry, name, version);
        else if (std::strcmp(interface, zwp_virtual_keyboard_manager_v1_interface.name) == 0)
            watcher->bindKeyboards(registry, name);
    },
    // global_remove
    [](void *data, wl_registry *, uint32_t name) { static_cast<Watcher *>(data)->outputGone(name); },
};

Watcher::Watcher(OtherWindows *windows, wl_display *display)
    : QObject(windows), m_windows(windows), m_display(display)
{
    connect(windows, &OtherWindows::closeAsked, this, &Watcher::close);
    connect(windows, &OtherWindows::activateAsked, this, &Watcher::activate);
    connect(windows, &OtherWindows::albatrossAsked, this, &Watcher::activateOwn);
    connect(windows, &OtherWindows::moveAsked, this, &Watcher::move);
    m_clock.start();
    // The answers arrive with Qt's own events.
    m_registry = wl_display_get_registry(display);
    wl_registry_add_listener(m_registry, &registryListener, this);
}

Watcher::~Watcher()
{
    for (Toplevel *toplevel : std::as_const(m_toplevels)) {
        zwlr_foreign_toplevel_handle_v1_destroy(toplevel->handle);
        delete toplevel;
    }
    finished();
    if (m_keyboard)
        zwp_virtual_keyboard_v1_destroy(m_keyboard);
    if (m_keyboards)
        zwp_virtual_keyboard_manager_v1_destroy(m_keyboards);
    for (wl_output *output : std::as_const(m_outputs))
        wl_output_destroy(output);
    if (m_seat)
        wl_seat_destroy(m_seat);
    wl_registry_destroy(m_registry);
}

void Watcher::bindOutput(wl_registry *registry, uint32_t name, uint32_t version)
{
    // The name of a screen comes from version 4 on.
    auto *output = static_cast<wl_output *>(
        wl_registry_bind(registry, name, &wl_output_interface, qMin(version, 4u)));
    wl_output_add_listener(output, &outputListener, this);
    m_outputs.insert(name, output);
}

bool Watcher::ownsOutput(wl_output *output) const
{
    for (wl_output *own : m_outputs) {
        if (own == output)
            return true;
    }
    return false;
}

// A screen's name may come after a window was told to be on it.
void Watcher::named(wl_output *output, const QString &name)
{
    m_outputNames.insert(output, name);
    tellScreens();
}

void Watcher::tellScreens()
{
    for (const Toplevel *toplevel : std::as_const(m_toplevels))
        m_windows->setScreen(toplevel->id, screenOf(toplevel));
}

void Watcher::outputGone(uint32_t name)
{
    wl_output *output = m_outputs.take(name);
    if (!output)
        return;
    m_outputNames.remove(output);
    for (Toplevel *toplevel : std::as_const(m_toplevels))
        toplevel->outputs.removeAll(output);
    if (wl_output_get_version(output) >= 3)
        wl_output_release(output);
    else
        wl_output_destroy(output);
    tellScreens();
}

void Watcher::bindKeyboards(wl_registry *registry, uint32_t name)
{
    if (!m_keyboards)
        m_keyboards = static_cast<zwp_virtual_keyboard_manager_v1 *>(
            wl_registry_bind(registry, name, &zwp_virtual_keyboard_manager_v1_interface, 1));
}

QString Watcher::screenOf(const Toplevel *toplevel) const
{
    // The one it came to last, of those whose names are known.
    for (auto it = toplevel->outputs.crbegin(); it != toplevel->outputs.crend(); ++it) {
        const QString name = m_outputNames.value(*it);
        if (!name.isEmpty())
            return name;
    }
    return QString();
}

// The window is brought to the front, so that it is the one labwc moves, and the
// key for the way is pressed.
void Watcher::move(quint64 id, const QString &direction)
{
    const Toplevel *toplevel = id == 0 ? own(QString()) : m_toplevels.value(id);
    if (!toplevel || !m_seat || !m_keyboards)
        return;
    if (!m_keyboard) {
        m_keyboard = zwp_virtual_keyboard_manager_v1_create_virtual_keyboard(m_keyboards, m_seat);
        const int fd = memfd_create("albatross-screens", MFD_CLOEXEC);
        if (fd >= 0 && write(fd, keymap, sizeof keymap) == ssize_t(sizeof keymap)) {
            zwp_virtual_keyboard_v1_keymap(m_keyboard, WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1, fd,
                                           sizeof keymap);
        } else {
            zwp_virtual_keyboard_v1_destroy(m_keyboard);
            m_keyboard = nullptr;
        }
        if (fd >= 0)
            close(fd);
        if (!m_keyboard)
            return;
    }
    static const QStringList ways{QStringLiteral("left"), QStringLiteral("right"),
                                  QStringLiteral("up"), QStringLiteral("down")};
    const uint32_t key = f21Key + uint32_t(ways.indexOf(direction));
    zwlr_foreign_toplevel_handle_v1_unset_minimized(toplevel->handle);
    zwlr_foreign_toplevel_handle_v1_activate(toplevel->handle, m_seat);
    const auto time = uint32_t(m_clock.elapsed());
    zwp_virtual_keyboard_v1_key(m_keyboard, time, key, WL_KEYBOARD_KEY_STATE_PRESSED);
    zwp_virtual_keyboard_v1_key(m_keyboard, time, key, WL_KEYBOARD_KEY_STATE_RELEASED);
    wl_display_flush(m_display);
}

void Watcher::bind(wl_registry *registry, uint32_t name, uint32_t version)
{
    m_manager = static_cast<zwlr_foreign_toplevel_manager_v1 *>(wl_registry_bind(
        registry, name, &zwlr_foreign_toplevel_manager_v1_interface, qMin(version, 3u)));
    zwlr_foreign_toplevel_manager_v1_add_listener(m_manager, &managerListener, this);
}

void Watcher::bindSeat(wl_registry *registry, uint32_t name)
{
    // Only to name the seat when a window is activated, so the first is enough.
    if (!m_seat)
        m_seat = static_cast<wl_seat *>(wl_registry_bind(registry, name, &wl_seat_interface, 1));
}

void Watcher::finished()
{
    if (m_manager)
        zwlr_foreign_toplevel_manager_v1_destroy(m_manager);
    m_manager = nullptr;
}

void Watcher::add(zwlr_foreign_toplevel_handle_v1 *handle)
{
    auto *toplevel = new Toplevel;
    toplevel->watcher = this;
    toplevel->handle = handle;
    toplevel->id = ++m_last;
    m_toplevels.insert(toplevel->id, toplevel);
    zwlr_foreign_toplevel_handle_v1_add_listener(handle, &handleListener, toplevel);
}

void Watcher::done(Toplevel *toplevel)
{
    fill(toplevel->id);
    m_windows->update(toplevel->id, toplevel->appId, toplevel->title, toplevel->activated,
                      toplevel->child);
    m_windows->setScreen(toplevel->id, screenOf(toplevel));
}

// Another program's window fills the room below the strip, from the start and
// also after it has come loose, as when Firefox's row of tabs is dragged or
// double-clicked. labwc maximizes it first (rc.xml). A window that will not be
// maximized is asked at most once a second.
void Watcher::fill(quint64 id)
{
    Toplevel *toplevel = m_toplevels.value(id);
    if (!toplevel || toplevel->child || toplevel->fullscreen || toplevel->maximized
            || toplevel->minimized || toplevel->appId == QLatin1String(OtherWindows::own))
        return;
    const qint64 wait = toplevel->maximizeAsked + 1000 - QDateTime::currentMSecsSinceEpoch();
    if (wait > 0) {
        if (!toplevel->askAgain) {
            toplevel->askAgain = true;
            QTimer::singleShot(wait, this, [this, id] {
                if (Toplevel *again = m_toplevels.value(id)) {
                    again->askAgain = false;
                    fill(id);
                }
            });
        }
        return;
    }
    toplevel->maximizeAsked = QDateTime::currentMSecsSinceEpoch();
    zwlr_foreign_toplevel_handle_v1_set_maximized(toplevel->handle);
    wl_display_flush(m_display);
}

void Watcher::closed(Toplevel *toplevel)
{
    const quint64 id = toplevel->id;
    zwlr_foreign_toplevel_handle_v1_destroy(toplevel->handle);
    m_toplevels.remove(id);
    delete toplevel;
    m_windows->remove(id);
}

void Watcher::close(quint64 id)
{
    if (const Toplevel *toplevel = m_toplevels.value(id)) {
        zwlr_foreign_toplevel_handle_v1_close(toplevel->handle);
        wl_display_flush(m_display);
    }
}

void Watcher::activate(quint64 id)
{
    const Toplevel *toplevel = m_toplevels.value(id);
    if (!toplevel || !m_seat)
        return;
    // Without this a window that is hidden away stays so.
    zwlr_foreign_toplevel_handle_v1_unset_minimized(toplevel->handle);
    zwlr_foreign_toplevel_handle_v1_activate(toplevel->handle, m_seat);
    wl_display_flush(m_display);
}

// Albatross's own windows are among the windows too, under its own name: the
// main one, titled "Albatross", and one for each app in a window of its own,
// titled "Albatross: " and the app (AppWindow.qml).
const Toplevel *Watcher::own(const QString &title) const
{
    const QString wanted = title.isEmpty() ? QStringLiteral("Albatross") : title;
    const Toplevel *any = nullptr;
    for (const Toplevel *toplevel : std::as_const(m_toplevels)) {
        if (toplevel->appId != QLatin1String(OtherWindows::own) || toplevel->child)
            continue;
        if (toplevel->title == wanted)
            return toplevel;
        // Should the main one be titled otherwise, never an app in its place.
        if (!any && title.isEmpty() && !toplevel->title.startsWith(QLatin1String("Albatross: ")))
            any = toplevel;
    }
    return any;
}

void Watcher::activateOwn(const QString &title)
{
    if (const Toplevel *toplevel = own(title))
        activate(toplevel->id);
}

} // namespace

void watchWaylandWindows(OtherWindows *windows)
{
    const auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (wayland && wayland->display())
        new Watcher(windows, wayland->display());
}
