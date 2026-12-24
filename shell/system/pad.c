// Gives a game controller that Linux reads with an unusual layout the usual one,
// so that Firefox, games and Albatross read its right stick and triggers.
//
// An Xbox controller over Bluetooth is read by Linux from what the controller
// itself says, and then its right stick is Z and RZ and its triggers BRAKE and
// GAS. Over a cable, and for PlayStation and Nintendo controllers, the right stick
// is RX and RY and the triggers Z and RZ: the layout Firefox and most games take
// for granted. Firefox then reads the right stick as the triggers and does not see
// the triggers at all, as was tried from the USB stick (2026-12-23).
//
//   albatross-pad check /dev/input/event20
//       Says ALBATROSS_PAD=1 if the device has that layout, for udev
//       (distro/package/pad.rules), which then hides it from programs and starts:
//   albatross-pad /dev/input/event20
//       Takes the device for itself, makes a controller of its own with the usual
//       layout, and moves every press and movement across, until the device is
//       gone. Nothing else is read, kept or sent.
//
// Started by systemd (albatross-pad@.service), one for each such controller.

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define WIDTH (8 * sizeof(unsigned long))
#define WORDS(n) ((n) / WIDTH + 1)

static int has(const unsigned long *bits, unsigned code)
{
    return (bits[code / WIDTH] >> (code % WIDTH)) & 1;
}

// From the device's axis to the usual one. Only these are made, so that Firefox
// takes it as a standard controller with analog triggers.
static const struct {
    unsigned from, to;
} axes[] = {
    {ABS_X, ABS_X},       // left stick
    {ABS_Y, ABS_Y},
    {ABS_Z, ABS_RX},      // right stick
    {ABS_RZ, ABS_RY},
    {ABS_BRAKE, ABS_Z},   // left trigger
    {ABS_GAS, ABS_RZ},    // right trigger
    {ABS_HAT0X, ABS_HAT0X}, // the cross
    {ABS_HAT0Y, ABS_HAT0Y},
};
enum { axis_count = sizeof axes / sizeof axes[0] };

// A controller (it has the button that is A on an Xbox) with sticks on X, Y, Z
// and RZ, triggers on BRAKE and GAS, and no RX or RY. The controller made here
// has RX and RY, so it is never taken itself.
static int unusual(int fd)
{
    unsigned long keys[WORDS(KEY_MAX)] = {0};
    unsigned long abs[WORDS(ABS_MAX)] = {0};
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys) < 0
        || ioctl(fd, EVIOCGBIT(EV_ABS, sizeof abs), abs) < 0)
        return 0;
    return has(keys, BTN_SOUTH) && has(abs, ABS_X) && has(abs, ABS_Y) && has(abs, ABS_Z)
            && has(abs, ABS_RZ) && has(abs, ABS_BRAKE) && has(abs, ABS_GAS)
            && !has(abs, ABS_RX) && !has(abs, ABS_RY);
}

// Buttons Linux gives the controller over Bluetooth that it never presses: what
// its numbers 3, 6, 9 and 10 would be. Left out, the buttons are those of an Xbox
// controller on a cable, in the same order, which is how SDL counts them.
static int unused(unsigned code)
{
    return code == BTN_C || code == BTN_Z || code == BTN_TL2 || code == BTN_TR2;
}

// The button marked X is the left one and Y the upper one. Linux's drivers for
// Xbox controllers give X as BTN_X, which is BTN_NORTH, the upper one, and Y as
// BTN_Y, which is BTN_WEST. Firefox turns them round for a controller on those
// drivers, but this one has no driver, so here they are given as Linux says the
// buttons lie: X as BTN_WEST and Y as BTN_NORTH. Tried from the USB stick
// (2026-12-24): without this, X and Y were the wrong way in Firefox.
static unsigned placed(unsigned code)
{
    if (code == BTN_X)
        return BTN_Y;
    if (code == BTN_Y)
        return BTN_X;
    return code;
}

static volatile sig_atomic_t stopping;

static void stop(int signal)
{
    (void)signal;
    stopping = 1;
}

static int put(int fd, unsigned long request, unsigned long value)
{
    return ioctl(fd, request, value);
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "check") == 0) {
        const int fd = open(argv[2], O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd >= 0 && unusual(fd))
            puts("ALBATROSS_PAD=1");
        return 0;
    }
    if (argc != 2) {
        fprintf(stderr, "Use: albatross-pad /dev/input/eventN, or albatross-pad check /dev/input/eventN\n");
        return 2;
    }

    const int device = open(argv[1], O_RDONLY | O_CLOEXEC);
    if (device < 0) {
        fprintf(stderr, "albatross-pad: %s: %s\n", argv[1], strerror(errno));
        return 1;
    }
    if (!unusual(device)) {
        fprintf(stderr, "albatross-pad: %s has the usual layout already\n", argv[1]);
        return 0;
    }

    const int made = open("/dev/uinput", O_WRONLY | O_CLOEXEC);
    if (made < 0) {
        fprintf(stderr, "albatross-pad: /dev/uinput: %s\n", strerror(errno));
        return 1;
    }

    // The buttons as they are, but for X and Y (placed): both are there either way.
    unsigned long keys[WORDS(KEY_MAX)] = {0};
    ioctl(device, EVIOCGBIT(EV_KEY, sizeof keys), keys);
    put(made, UI_SET_EVBIT, EV_SYN);
    put(made, UI_SET_EVBIT, EV_KEY);
    for (unsigned code = 0; code <= KEY_MAX; code++)
        if (has(keys, code) && !unused(code))
            put(made, UI_SET_KEYBIT, code);

    put(made, UI_SET_EVBIT, EV_ABS);
    for (int i = 0; i < axis_count; i++) {
        struct uinput_abs_setup setup = {.code = axes[i].to};
        if (ioctl(device, EVIOCGABS(axes[i].from), &setup.absinfo) < 0)
            continue;
        put(made, UI_SET_ABSBIT, axes[i].to);
        ioctl(made, UI_ABS_SETUP, &setup);
    }

    // As an Xbox controller on a cable, whose layout this now is. Not as the
    // controller over Bluetooth: SDL knows that one by its number, with the
    // layout it had.
    struct uinput_setup setup = {
        .id = {.bustype = BUS_USB, .vendor = 0x045e, .product = 0x0b12, .version = 1},
    };
    char name[UINPUT_MAX_NAME_SIZE] = {0};
    if (ioctl(device, EVIOCGNAME(sizeof name - 1), name) <= 0)
        strcpy(name, "Game controller");
    memcpy(setup.name, name, sizeof setup.name);
    ioctl(made, UI_SET_PHYS, "albatross-pad");
    if (ioctl(made, UI_DEV_SETUP, &setup) < 0 || ioctl(made, UI_DEV_CREATE) < 0) {
        fprintf(stderr, "albatross-pad: could not make the controller: %s\n", strerror(errno));
        return 1;
    }

    // Only here, not twice: the device itself is hidden from programs by udev,
    // and the window manager does not get its buttons either.
    if (ioctl(device, EVIOCGRAB, 1) < 0)
        fprintf(stderr, "albatross-pad: could not take %s for itself: %s\n", argv[1], strerror(errno));

    struct sigaction action = {.sa_handler = stop};
    sigaction(SIGTERM, &action, NULL);
    sigaction(SIGINT, &action, NULL);

    struct input_event events[64];
    while (!stopping) {
        const ssize_t got = read(device, events, sizeof events);
        if (got < 0 && errno == EINTR)
            continue;
        // Gone: turned off, or out of reach.
        if (got <= 0)
            break;
        const int count = (int)(got / (ssize_t)sizeof events[0]);
        int keep = 0;
        for (int i = 0; i < count; i++) {
            struct input_event event = events[i];
            if (event.type == EV_ABS) {
                int known = 0;
                for (int a = 0; a < axis_count; a++) {
                    if (axes[a].from == event.code) {
                        event.code = (unsigned short)axes[a].to;
                        known = 1;
                        break;
                    }
                }
                if (!known)
                    continue;
            } else if (event.type == EV_KEY) {
                if (unused(event.code))
                    continue;
                event.code = (unsigned short)placed(event.code);
            } else if (event.type != EV_SYN) {
                continue;
            }
            events[keep++] = event;
        }
        if (keep > 0 && write(made, events, keep * sizeof events[0]) < 0 && errno != EINTR)
            break;
    }

    ioctl(made, UI_DEV_DESTROY);
    return 0;
}
