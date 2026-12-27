// Asks the window manager which screens there are, and sets them up, through the
// protocol that tools such as wlr-randr use (shell/protocols). Only built on Linux.

#include "screens.h"
#include "wlr-output-management-unstable-v1-client-protocol.h"

#include <QGuiApplication>
#include <QList>

#include <cstring>

namespace {

class Output;
struct Head;

// One way a screen can be driven: its size and how often it is drawn.
struct Mode {
    Head *head = nullptr;
    zwlr_output_mode_v1 *handle = nullptr;
    int width = 0;
    int height = 0;
    int refresh = 0;
    bool preferred = false;
};

// One screen, as told so far.
struct Head {
    Output *output = nullptr;
    zwlr_output_head_v1 *handle = nullptr;
    QString name;
    QString make;
    QString model;
    bool enabled = false;
    int x = 0;
    int y = 0;
    double scale = 1;
    int transform = 0;
    QList<Mode *> modes;
    Mode *current = nullptr;
};

class Output : public QObject
{
public:
    Output(Screens *screens, wl_display *display);
    ~Output() override;

    void bind(wl_registry *registry, uint32_t name, uint32_t version);
    void addHead(zwlr_output_head_v1 *handle);
    void removeHead(Head *head);
    void removeMode(Head *head, Mode *mode);
    void done(uint32_t serial);
    void finished();
    void apply(const QList<Screens::Want> &wants);
    void answered(bool ok);

    uint32_t m_version = 0;

private:
    static Mode *modeFor(const Head *head);
    void release(zwlr_output_mode_v1 *handle);

    Screens *m_screens;
    wl_display *m_display;
    wl_registry *m_registry = nullptr;
    zwlr_output_manager_v1 *m_manager = nullptr;
    zwlr_output_configuration_v1 *m_configuration = nullptr;
    QList<Head *> m_heads;
    uint32_t m_serial = 0;
};

Head *headOf(void *data)
{
    return static_cast<Head *>(data);
}

Mode *modeOf(void *data)
{
    return static_cast<Mode *>(data);
}

// A mode's events stop when its screen is gone, which releases it.
const zwlr_output_mode_v1_listener modeListener = {
    // size
    [](void *data, zwlr_output_mode_v1 *, int32_t width, int32_t height) {
        modeOf(data)->width = width;
        modeOf(data)->height = height;
    },
    // refresh
    [](void *data, zwlr_output_mode_v1 *, int32_t refresh) { modeOf(data)->refresh = refresh; },
    // preferred
    [](void *data, zwlr_output_mode_v1 *) { modeOf(data)->preferred = true; },
    // finished: the mode is gone
    [](void *data, zwlr_output_mode_v1 *) {
        modeOf(data)->head->output->removeMode(modeOf(data)->head, modeOf(data));
    },
};

// The events about one screen, in the order of the protocol. What is told holds
// from the manager's next done.
const zwlr_output_head_v1_listener headListener = {
    // name
    [](void *data, zwlr_output_head_v1 *, const char *name) {
        headOf(data)->name = QString::fromUtf8(name);
    },
    // description
    [](void *, zwlr_output_head_v1 *, const char *) {},
    // physical_size
    [](void *, zwlr_output_head_v1 *, int32_t, int32_t) {},
    // mode
    [](void *data, zwlr_output_head_v1 *, zwlr_output_mode_v1 *handle) {
        Head *head = headOf(data);
        auto *mode = new Mode;
        mode->head = head;
        mode->handle = handle;
        head->modes.append(mode);
        zwlr_output_mode_v1_add_listener(handle, &modeListener, mode);
    },
    // enabled
    [](void *data, zwlr_output_head_v1 *, int32_t enabled) {
        headOf(data)->enabled = enabled != 0;
        if (!enabled)
            headOf(data)->current = nullptr;
    },
    // current_mode
    [](void *data, zwlr_output_head_v1 *, zwlr_output_mode_v1 *handle) {
        Head *head = headOf(data);
        head->current = nullptr;
        for (Mode *mode : std::as_const(head->modes)) {
            if (mode->handle == handle)
                head->current = mode;
        }
    },
    // position
    [](void *data, zwlr_output_head_v1 *, int32_t x, int32_t y) {
        headOf(data)->x = x;
        headOf(data)->y = y;
    },
    // transform
    [](void *data, zwlr_output_head_v1 *, int32_t transform) {
        headOf(data)->transform = transform;
    },
    // scale
    [](void *data, zwlr_output_head_v1 *, wl_fixed_t scale) {
        headOf(data)->scale = wl_fixed_to_double(scale);
    },
    // finished: the screen is gone
    [](void *data, zwlr_output_head_v1 *) { headOf(data)->output->removeHead(headOf(data)); },
    // make, model and serial_number
    [](void *data, zwlr_output_head_v1 *, const char *make) {
        headOf(data)->make = QString::fromUtf8(make);
    },
    [](void *data, zwlr_output_head_v1 *, const char *model) {
        headOf(data)->model = QString::fromUtf8(model);
    },
    [](void *, zwlr_output_head_v1 *, const char *) {},
    // adaptive_sync
    [](void *, zwlr_output_head_v1 *, uint32_t) {},
};

const zwlr_output_manager_v1_listener managerListener = {
    // head
    [](void *data, zwlr_output_manager_v1 *, zwlr_output_head_v1 *handle) {
        static_cast<Output *>(data)->addHead(handle);
    },
    // done
    [](void *data, zwlr_output_manager_v1 *, uint32_t serial) {
        static_cast<Output *>(data)->done(serial);
    },
    // finished
    [](void *data, zwlr_output_manager_v1 *) { static_cast<Output *>(data)->finished(); },
};

const zwlr_output_configuration_v1_listener configurationListener = {
    // succeeded
    [](void *data, zwlr_output_configuration_v1 *) { static_cast<Output *>(data)->answered(true); },
    // failed
    [](void *data, zwlr_output_configuration_v1 *) { static_cast<Output *>(data)->answered(false); },
    // cancelled: the screens changed meanwhile, and are told anew
    [](void *data, zwlr_output_configuration_v1 *) { static_cast<Output *>(data)->answered(true); },
};

const wl_registry_listener registryListener = {
    // global
    [](void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version) {
        if (std::strcmp(interface, zwlr_output_manager_v1_interface.name) == 0)
            static_cast<Output *>(data)->bind(registry, name, version);
    },
    // global_remove
    [](void *, wl_registry *, uint32_t) {},
};

Output::Output(Screens *screens, wl_display *display)
    : QObject(screens), m_screens(screens), m_display(display)
{
    // The answers arrive with Qt's own events.
    m_registry = wl_display_get_registry(display);
    wl_registry_add_listener(m_registry, &registryListener, this);
}

// Screens, whose child this is, is already gone: it is not told.
Output::~Output()
{
    if (m_configuration)
        zwlr_output_configuration_v1_destroy(m_configuration);
    for (Head *head : std::as_const(m_heads)) {
        for (Mode *mode : std::as_const(head->modes)) {
            release(mode->handle);
            delete mode;
        }
        if (m_version >= 3)
            zwlr_output_head_v1_release(head->handle);
        else
            zwlr_output_head_v1_destroy(head->handle);
        delete head;
    }
    if (m_manager)
        zwlr_output_manager_v1_destroy(m_manager);
    wl_registry_destroy(m_registry);
}

void Output::bind(wl_registry *registry, uint32_t name, uint32_t version)
{
    if (m_manager)
        return;
    m_version = qMin(version, 4u);
    m_manager = static_cast<zwlr_output_manager_v1 *>(
        wl_registry_bind(registry, name, &zwlr_output_manager_v1_interface, m_version));
    zwlr_output_manager_v1_add_listener(m_manager, &managerListener, this);
    m_screens->setApplier([this](const QList<Screens::Want> &wants) { apply(wants); });
}

void Output::release(zwlr_output_mode_v1 *handle)
{
    if (m_version >= 3)
        zwlr_output_mode_v1_release(handle);
    else
        zwlr_output_mode_v1_destroy(handle);
}

void Output::addHead(zwlr_output_head_v1 *handle)
{
    auto *head = new Head;
    head->output = this;
    head->handle = handle;
    m_heads.append(head);
    zwlr_output_head_v1_add_listener(handle, &headListener, head);
}

void Output::removeHead(Head *head)
{
    m_heads.removeOne(head);
    for (Mode *mode : std::as_const(head->modes)) {
        release(mode->handle);
        delete mode;
    }
    head->modes.clear();
    if (m_version >= 3)
        zwlr_output_head_v1_release(head->handle);
    else
        zwlr_output_head_v1_destroy(head->handle);
    delete head;
}

void Output::removeMode(Head *head, Mode *mode)
{
    head->modes.removeOne(mode);
    if (head->current == mode)
        head->current = nullptr;
    release(mode->handle);
    delete mode;
}

// The mode in use, else the one the screen prefers, else the largest.
Mode *Output::modeFor(const Head *head)
{
    if (head->current)
        return head->current;
    Mode *best = nullptr;
    for (Mode *mode : std::as_const(head->modes)) {
        if (mode->preferred)
            return mode;
        if (!best || mode->width * mode->height > best->width * best->height)
            best = mode;
    }
    return best;
}

void Output::done(uint32_t serial)
{
    m_serial = serial;
    QList<Screens::Head> heads;
    for (const Head *head : std::as_const(m_heads)) {
        const Mode *mode = modeFor(head);
        if (!mode)
            continue;
        // Turned a quarter, a screen is as high as it was wide.
        const bool turned = head->transform % 2 == 1;
        heads.append(Screens::Head{head->name, head->make, head->model, head->enabled, head->x, head->y,
                                   head->scale, turned ? mode->height : mode->width,
                                   turned ? mode->width : mode->height});
    }
    m_screens->setHeads(heads);
}

void Output::finished()
{
    if (m_manager)
        zwlr_output_manager_v1_destroy(m_manager);
    m_manager = nullptr;
    m_screens->setApplier({});
}

void Output::apply(const QList<Screens::Want> &wants)
{
    if (!m_manager || m_configuration) {
        m_screens->applyDone(false);
        return;
    }
    m_configuration = zwlr_output_manager_v1_create_configuration(m_manager, m_serial);
    zwlr_output_configuration_v1_add_listener(m_configuration, &configurationListener, this);
    // Every screen is named, as the protocol asks: those not in the plan stay as they are.
    for (const Head *head : std::as_const(m_heads)) {
        Screens::Want want{head->name, head->enabled, head->x, head->y, head->scale};
        for (const Screens::Want &wanted : wants) {
            if (wanted.name == head->name)
                want = wanted;
        }
        Mode *mode = modeFor(head);
        if (!want.enabled || !mode) {
            zwlr_output_configuration_v1_disable_head(m_configuration, head->handle);
            continue;
        }
        zwlr_output_configuration_head_v1 *setting
                = zwlr_output_configuration_v1_enable_head(m_configuration, head->handle);
        zwlr_output_configuration_head_v1_set_mode(setting, mode->handle);
        zwlr_output_configuration_head_v1_set_position(setting, want.x, want.y);
        zwlr_output_configuration_head_v1_set_scale(setting, wl_fixed_from_double(want.scale));
    }
    zwlr_output_configuration_v1_apply(m_configuration);
    wl_display_flush(m_display);
}

void Output::answered(bool ok)
{
    if (m_configuration)
        zwlr_output_configuration_v1_destroy(m_configuration);
    m_configuration = nullptr;
    m_screens->applyDone(ok);
}

} // namespace

void watchWaylandScreens(Screens *screens)
{
    const auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (wayland && wayland->display())
        new Output(screens, wayland->display());
}
