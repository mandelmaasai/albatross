// Albatross as the input method of other programs, such as Firefox, through the
// protocols that keyboards on the screen use (shell/protocols): the window manager
// tells when a program waits for writing, and of what kind, and takes what is
// written. Erase and Enter are not text, so they are pressed on a keyboard of
// Albatross's own that has only those two keys, and Ctrl with C and V, for Copy
// and Paste. Only built on Linux.

#include "typing.h"
#include "input-method-unstable-v2-client-protocol.h"
#include "virtual-keyboard-unstable-v1-client-protocol.h"

#include <QElapsedTimer>
#include <QGuiApplication>

#include <cstring>
#include <sys/mman.h>
#include <unistd.h>

namespace {

// In the numbering of Linux, which is the keymap's less 8.
constexpr uint32_t backspaceKey = 14;
constexpr uint32_t enterKey = 28;
constexpr uint32_t controlKey = 29;
constexpr uint32_t cKey = 46;
constexpr uint32_t vKey = 47;
// Control, as the keymap's modifiers count.
constexpr uint32_t controlMask = 1 << 2;

// What the virtual keyboard has: only erase, Enter, and Ctrl with C and V.
constexpr char keymap[] = R"(xkb_keymap {
xkb_keycodes "albatross" {
    minimum = 8;
    maximum = 255;
    <BKSP> = 22;
    <RTRN> = 36;
    <LCTL> = 37;
    <AB03> = 54;
    <AB04> = 55;
};
xkb_types "albatross" { include "complete" };
xkb_compatibility "albatross" { include "complete" };
xkb_symbols "albatross" {
    key <BKSP> { [ BackSpace ] };
    key <RTRN> { [ Return ] };
    key <LCTL> { [ Control_L ] };
    key <AB03> { [ c, C ] };
    key <AB04> { [ v, V ] };
    modifier_map Control { <LCTL> };
};
};
)";

// The purposes that a program can give a field (text-input-unstable-v3).
enum Purpose : uint32_t {
    Digits = 2,
    Number = 3,
    Phone = 4,
    Pin = 9,
};

class Method : public QObject
{
public:
    Method(Typing *typing, wl_display *display);
    ~Method() override;

    void bind(wl_registry *registry, uint32_t name, const char *interface, uint32_t version);
    void start();
    void stop();

    // From the window manager. What it says holds from done on.
    void activate();
    void deactivate() { m_willBeActive = false; }
    void contentType(uint32_t purpose) { m_willHavePurpose = purpose; }
    void done();
    void unavailable();

private:
    void type(const QString &text);
    void erase();
    void enter();
    void press(uint32_t key);
    // Ctrl with a key, as for Copy and Paste.
    void pressWithControl(uint32_t key);
    void tell();

    Typing *m_typing;
    wl_display *m_display;
    wl_registry *m_registry = nullptr;
    wl_seat *m_seat = nullptr;
    zwp_input_method_manager_v2 *m_methods = nullptr;
    zwp_virtual_keyboard_manager_v1 *m_keyboards = nullptr;
    zwp_input_method_v2 *m_method = nullptr;
    zwp_virtual_keyboard_v1 *m_keyboard = nullptr;
    bool m_willBeActive = false;
    uint32_t m_willHavePurpose = 0;
    bool m_active = false;
    uint32_t m_purpose = 0;
    // How many times done has come, which a commit names.
    uint32_t m_serial = 0;
    QElapsedTimer m_clock;
};

Method *methodOf(void *data)
{
    return static_cast<Method *>(data);
}

// In the order of the protocol.
const zwp_input_method_v2_listener methodListener = {
    // activate
    [](void *data, zwp_input_method_v2 *) { methodOf(data)->activate(); },
    // deactivate
    [](void *data, zwp_input_method_v2 *) { methodOf(data)->deactivate(); },
    // surrounding_text and text_change_cause: not needed
    [](void *, zwp_input_method_v2 *, const char *, uint32_t, uint32_t) {},
    [](void *, zwp_input_method_v2 *, uint32_t) {},
    // content_type
    [](void *data, zwp_input_method_v2 *, uint32_t, uint32_t purpose) {
        methodOf(data)->contentType(purpose);
    },
    // done
    [](void *data, zwp_input_method_v2 *) { methodOf(data)->done(); },
    // unavailable: another input method was there first
    [](void *data, zwp_input_method_v2 *) { methodOf(data)->unavailable(); },
};

const wl_registry_listener registryListener = {
    // global
    [](void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version) {
        methodOf(data)->bind(registry, name, interface, version);
    },
    // global_remove
    [](void *, wl_registry *, uint32_t) {},
};

Method::Method(Typing *typing, wl_display *display)
    : QObject(typing), m_typing(typing), m_display(display)
{
    m_clock.start();
    connect(typing, &Typing::outsideChanged, this, [this] {
        if (m_typing->outside())
            start();
        else
            stop();
    });
    connect(typing, &Typing::typedOutside, this, &Method::type);
    connect(typing, &Typing::erasedOutside, this, &Method::erase);
    connect(typing, &Typing::enteredOutside, this, &Method::enter);
    connect(typing, &Typing::copyingOutside, this, [this] { pressWithControl(cKey); });
    connect(typing, &Typing::pastingOutside, this, [this] { pressWithControl(vKey); });
    // The answers arrive with Qt's own events.
    m_registry = wl_display_get_registry(display);
    wl_registry_add_listener(m_registry, &registryListener, this);
}

// Typing, whose child this is, is already gone: it is not told.
Method::~Method()
{
    if (m_method)
        zwp_input_method_v2_destroy(m_method);
    if (m_keyboard)
        zwp_virtual_keyboard_v1_destroy(m_keyboard);
    if (m_methods)
        zwp_input_method_manager_v2_destroy(m_methods);
    if (m_keyboards)
        zwp_virtual_keyboard_manager_v1_destroy(m_keyboards);
    if (m_seat)
        wl_seat_destroy(m_seat);
    wl_registry_destroy(m_registry);
}

void Method::bind(wl_registry *registry, uint32_t name, const char *interface, uint32_t)
{
    if (std::strcmp(interface, zwp_input_method_manager_v2_interface.name) == 0 && !m_methods) {
        m_methods = static_cast<zwp_input_method_manager_v2 *>(
            wl_registry_bind(registry, name, &zwp_input_method_manager_v2_interface, 1));
    } else if (std::strcmp(interface, zwp_virtual_keyboard_manager_v1_interface.name) == 0
               && !m_keyboards) {
        m_keyboards = static_cast<zwp_virtual_keyboard_manager_v1 *>(
            wl_registry_bind(registry, name, &zwp_virtual_keyboard_manager_v1_interface, 1));
    } else if (std::strcmp(interface, wl_seat_interface.name) == 0 && !m_seat) {
        // The first seat is the one there is.
        m_seat = static_cast<wl_seat *>(wl_registry_bind(registry, name, &wl_seat_interface, 1));
    } else {
        return;
    }
    if (m_typing->outside())
        start();
}

// Called as each of the window manager's parts is found, in the order it tells
// them: the input method and the keyboard are each made once their parts are
// there, whichever comes first. Without the keyboard, Erase still works another
// way, but Enter, Copy and Paste do not.
void Method::start()
{
    if (!m_seat)
        return;
    if (m_methods && !m_method) {
        m_method = zwp_input_method_manager_v2_get_input_method(m_methods, m_seat);
        zwp_input_method_v2_add_listener(m_method, &methodListener, this);
        m_serial = 0;
    }
    if (m_keyboards && !m_keyboard) {
        m_keyboard = zwp_virtual_keyboard_manager_v1_create_virtual_keyboard(m_keyboards, m_seat);
        const int fd = memfd_create("albatross-keymap", MFD_CLOEXEC);
        if (fd >= 0 && write(fd, keymap, sizeof keymap) == ssize_t(sizeof keymap)) {
            zwp_virtual_keyboard_v1_keymap(m_keyboard, WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1, fd,
                                           sizeof keymap);
        } else {
            zwp_virtual_keyboard_v1_destroy(m_keyboard);
            m_keyboard = nullptr;
        }
        if (fd >= 0)
            close(fd);
    }
    wl_display_flush(m_display);
}

void Method::stop()
{
    if (m_method)
        zwp_input_method_v2_destroy(m_method);
    m_method = nullptr;
    if (m_keyboard)
        zwp_virtual_keyboard_v1_destroy(m_keyboard);
    m_keyboard = nullptr;
    m_active = m_willBeActive = false;
    m_purpose = m_willHavePurpose = 0;
    wl_display_flush(m_display);
    tell();
}

// A field has the keys: what was told about the one before no longer holds.
void Method::activate()
{
    m_willBeActive = true;
    m_willHavePurpose = 0;
}

void Method::done()
{
    ++m_serial;
    m_active = m_willBeActive;
    m_purpose = m_willHavePurpose;
    tell();
}

void Method::unavailable()
{
    // It cannot be used again: it is taken away, and asked for anew only when
    // the keyboard is turned on again.
    zwp_input_method_v2_destroy(m_method);
    m_method = nullptr;
    m_active = false;
    tell();
}

void Method::tell()
{
    if (!m_active) {
        m_typing->setOutsideKind({});
        return;
    }
    switch (m_purpose) {
    case Digits:
    case Pin:
        m_typing->setOutsideKind(QStringLiteral("digits"));
        break;
    case Number:
        m_typing->setOutsideKind(QStringLiteral("decimal"));
        break;
    case Phone:
        m_typing->setOutsideKind(QStringLiteral("phone"));
        break;
    default:
        m_typing->setOutsideKind(QStringLiteral("letters"));
    }
}

void Method::type(const QString &text)
{
    if (!m_method || !m_active)
        return;
    zwp_input_method_v2_commit_string(m_method, text.toUtf8().constData());
    zwp_input_method_v2_commit(m_method, m_serial);
    wl_display_flush(m_display);
}

// Without a keyboard of its own, the letter before is taken away instead, which
// most programs understand.
void Method::erase()
{
    if (m_keyboard) {
        press(backspaceKey);
    } else if (m_method && m_active) {
        zwp_input_method_v2_delete_surrounding_text(m_method, 1, 0);
        zwp_input_method_v2_commit(m_method, m_serial);
        wl_display_flush(m_display);
    }
}

void Method::enter()
{
    if (m_keyboard)
        press(enterKey);
    else
        type(QStringLiteral("\n"));
}

void Method::press(uint32_t key)
{
    const auto time = uint32_t(m_clock.elapsed());
    zwp_virtual_keyboard_v1_key(m_keyboard, time, key, WL_KEYBOARD_KEY_STATE_PRESSED);
    zwp_virtual_keyboard_v1_key(m_keyboard, time, key, WL_KEYBOARD_KEY_STATE_RELEASED);
    wl_display_flush(m_display);
}

// Ctrl held down, the key, and Ctrl let go, as a person would, so that the program
// takes it as the shortcut: Ctrl+C copies and Ctrl+V pastes in nearly all of them.
void Method::pressWithControl(uint32_t key)
{
    if (!m_keyboard)
        return;
    const auto time = uint32_t(m_clock.elapsed());
    zwp_virtual_keyboard_v1_key(m_keyboard, time, controlKey, WL_KEYBOARD_KEY_STATE_PRESSED);
    zwp_virtual_keyboard_v1_modifiers(m_keyboard, controlMask, 0, 0, 0);
    zwp_virtual_keyboard_v1_key(m_keyboard, time, key, WL_KEYBOARD_KEY_STATE_PRESSED);
    zwp_virtual_keyboard_v1_key(m_keyboard, time, key, WL_KEYBOARD_KEY_STATE_RELEASED);
    zwp_virtual_keyboard_v1_modifiers(m_keyboard, 0, 0, 0, 0);
    zwp_virtual_keyboard_v1_key(m_keyboard, time, controlKey, WL_KEYBOARD_KEY_STATE_RELEASED);
    wl_display_flush(m_display);
}

} // namespace

void watchWaylandTyping(Typing *typing)
{
    const auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (wayland && wayland->display())
        new Method(typing, wayland->display());
}
