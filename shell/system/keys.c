// Tells Albatross when Esc is pressed and let go, also while another program,
// such as Firefox, is in front. Wayland gives the keys only to the window in
// front, so Albatross cannot see them itself. This program reads the keyboards
// directly, as the window manager does, and says nothing but this, one line each:
//
//   down    Esc was pressed
//   up      Esc was let go
//
// Every other key is read and thrown away at once. Nothing is written to disk and
// there is no network. The keys still reach the program in front as before.
//
// Started by systemd (albatross-keys.socket and .service in distro/package) when
// Albatross connects, as a user of its own that may only read the keyboards.
// systemd makes the socket, which only the group albatross can open, and hands it
// over as file descriptor 3. For trying it out by hand, a path can be given:
//
//   albatross-keys /tmp/keys.socket

#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

enum { most_keyboards = 16, most_listeners = 8 };

static const char input_folder[] = "/dev/input";

struct keyboard {
    int fd;
    char name[32];
};

static struct keyboard keyboards[most_keyboards];
static int keyboard_count;
static int listeners[most_listeners];
static int listener_count;

// Whether the device has an Esc key, which keyboards have and mice do not.
static int has_escape(int fd)
{
    unsigned long bits[KEY_MAX / (8 * sizeof(unsigned long)) + 1];
    memset(bits, 0, sizeof bits);
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof bits), bits) < 0)
        return 0;
    const size_t width = 8 * sizeof(unsigned long);
    return (bits[KEY_ESC / width] >> (KEY_ESC % width)) & 1;
}

static int is_open(const char *name)
{
    for (int i = 0; i < keyboard_count; i++)
        if (strcmp(keyboards[i].name, name) == 0)
            return 1;
    return 0;
}

// Opens the keyboards that are not open yet. A device that was just plugged in
// may not be readable at once; it is tried again when its rights change.
static void find_keyboards(void)
{
    DIR *folder = opendir(input_folder);
    if (!folder)
        return;
    struct dirent *entry;
    while ((entry = readdir(folder)) && keyboard_count < most_keyboards) {
        if (strncmp(entry->d_name, "event", 5) != 0 || strlen(entry->d_name) >= 32
            || is_open(entry->d_name))
            continue;
        char path[64];
        snprintf(path, sizeof path, "%s/%s", input_folder, entry->d_name);
        const int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0)
            continue;
        if (!has_escape(fd)) {
            close(fd);
            continue;
        }
        keyboards[keyboard_count].fd = fd;
        strcpy(keyboards[keyboard_count].name, entry->d_name);
        keyboard_count++;
    }
    closedir(folder);
}

static void forget_keyboard(int i)
{
    close(keyboards[i].fd);
    keyboards[i] = keyboards[--keyboard_count];
}

static void forget_listener(int i)
{
    close(listeners[i]);
    listeners[i] = listeners[--listener_count];
}

static void tell(const char *line)
{
    const size_t length = strlen(line);
    for (int i = listener_count - 1; i >= 0; i--) {
        // A listener that does not read is let go rather than waited for.
        if (send(listeners[i], line, length, MSG_NOSIGNAL | MSG_DONTWAIT) != (ssize_t)length)
            forget_listener(i);
    }
}

// Reads what a keyboard has to say. False when it is gone.
static int read_keyboard(int fd)
{
    struct input_event events[32];
    for (;;) {
        const ssize_t got = read(fd, events, sizeof events);
        if (got < 0)
            return errno == EAGAIN || errno == EINTR;
        if (got == 0)
            return 0;
        for (size_t i = 0; i < (size_t)got / sizeof events[0]; i++) {
            // 1 is pressed, 0 let go, and 2 a repeat while it is held.
            if (events[i].type == EV_KEY && events[i].code == KEY_ESC && events[i].value != 2)
                tell(events[i].value ? "down\n" : "up\n");
        }
    }
}

static int socket_from_systemd(void)
{
    const char *pid = getenv("LISTEN_PID");
    const char *fds = getenv("LISTEN_FDS");
    if (!pid || !fds || atol(pid) != (long)getpid() || atoi(fds) != 1)
        return -1;
    const int fd = 3;
    fcntl(fd, F_SETFD, FD_CLOEXEC);
    return fd;
}

static int socket_at(const char *path)
{
    struct sockaddr_un address;
    memset(&address, 0, sizeof address);
    address.sun_family = AF_UNIX;
    if (strlen(path) >= sizeof address.sun_path)
        return -1;
    strcpy(address.sun_path, path);
    unlink(path);
    const int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0 || bind(fd, (struct sockaddr *)&address, sizeof address) < 0 || listen(fd, 4) < 0)
        return -1;
    return fd;
}

int main(int argc, char **argv)
{
    const int server = argc > 1 ? socket_at(argv[1]) : socket_from_systemd();
    if (server < 0) {
        fprintf(stderr, "albatross-keys: no socket to listen on\n");
        return 1;
    }
    // New keyboards, and keyboards that become readable.
    const int watch = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (watch >= 0)
        inotify_add_watch(watch, input_folder, IN_CREATE | IN_ATTRIB);
    find_keyboards();

    struct pollfd wait[2 + most_listeners + most_keyboards];
    for (;;) {
        // Telling may let listeners go, so where the keyboards are is kept.
        const int listened = listener_count;
        int n = 0;
        wait[n++] = (struct pollfd){ .fd = server, .events = POLLIN };
        wait[n++] = (struct pollfd){ .fd = watch, .events = POLLIN };
        for (int i = 0; i < listener_count; i++)
            wait[n++] = (struct pollfd){ .fd = listeners[i], .events = POLLIN };
        for (int i = 0; i < keyboard_count; i++)
            wait[n++] = (struct pollfd){ .fd = keyboards[i].fd, .events = POLLIN };

        if (poll(wait, n, -1) < 0) {
            if (errno == EINTR)
                continue;
            return 1;
        }

        // A listener says nothing; anything from it, or its going, ends it. From
        // the end, so that one let go does not move one not yet looked at.
        for (int i = listened - 1; i >= 0; i--) {
            if (wait[2 + i].revents)
                forget_listener(i);
        }
        for (int i = keyboard_count - 1; i >= 0; i--) {
            const short seen = wait[2 + listened + i].revents;
            if ((seen & (POLLERR | POLLHUP | POLLNVAL))
                || ((seen & POLLIN) && !read_keyboard(keyboards[i].fd)))
                forget_keyboard(i);
        }
        if (wait[1].revents & POLLIN) {
            char events[4096];
            while (read(watch, events, sizeof events) > 0) {
            }
            find_keyboards();
        }
        if (wait[0].revents & POLLIN) {
            const int fd = accept4(server, NULL, NULL, SOCK_CLOEXEC | SOCK_NONBLOCK);
            if (fd >= 0) {
                if (listener_count < most_listeners)
                    listeners[listener_count++] = fd;
                else
                    close(fd);
            }
        }
    }
}
