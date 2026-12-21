// Asks the window manager which windows there are, through the protocol made for
// taskbars (shell/protocols). Only built on Linux.

#include "otherwindows.h"
#include "wlr-foreign-toplevel-management-unstable-v1-client-protocol.h"

#include <QDateTime>
#include <QGuiApplication>
#include <QHash>
#include <QTimer>

#include <cstring>

namespace {

class Watcher;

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
    void activateOwn();
    void bind(wl_registry *registry, uint32_t name, uint32_t version);
    void bindSeat(wl_registry *registry, uint32_t name);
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
    // output_enter and output_leave
    [](void *, zwlr_foreign_toplevel_handle_v1 *, wl_output *) {},
    [](void *, zwlr_foreign_toplevel_handle_v1 *, wl_output *) {},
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

const wl_registry_listener registryListener = {
    // global
    [](void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version) {
        if (std::strcmp(interface, zwlr_foreign_toplevel_manager_v1_interface.name) == 0)
            static_cast<Watcher *>(data)->bind(registry, name, version);
        else if (std::strcmp(interface, wl_seat_interface.name) == 0)
            static_cast<Watcher *>(data)->bindSeat(registry, name);
    },
    // global_remove
    [](void *, wl_registry *, uint32_t) {},
};

Watcher::Watcher(OtherWindows *windows, wl_display *display)
    : QObject(windows), m_windows(windows), m_display(display)
{
    connect(windows, &OtherWindows::closeAsked, this, &Watcher::close);
    connect(windows, &OtherWindows::activateAsked, this, &Watcher::activate);
    connect(windows, &OtherWindows::albatrossAsked, this, &Watcher::activateOwn);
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
    if (m_seat)
        wl_seat_destroy(m_seat);
    wl_registry_destroy(m_registry);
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

// Albatross's own window is among the windows too, under its own name.
void Watcher::activateOwn()
{
    for (const Toplevel *toplevel : std::as_const(m_toplevels)) {
        if (toplevel->appId == QLatin1String(OtherWindows::own) && !toplevel->child) {
            activate(toplevel->id);
            return;
        }
    }
}

} // namespace

void watchWaylandWindows(OtherWindows *windows)
{
    const auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (wayland && wayland->display())
        new Watcher(windows, wayland->display());
}
