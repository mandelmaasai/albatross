// What is copied, kept by Albatross through the window manager (wlr-data-control, in
// shell/protocols), as wl-clip-persist does: Albatross sees each thing that is copied, in any
// program, and keeps text, formatted text, pictures and files copied, in memory only. When
// the program it came from closes, and nothing is copied any more, Albatross offers it
// instead. What Albatross copies itself, as in Inks, it offers this way at once, so that
// other programs, such as Firefox, get it whatever Qt was let do. Never what a password
// manager marks as secret.
//
// It has a Wayland connection of its own, in a thread of its own: offering what Albatross
// copied while Albatross itself pastes it must not wait on Albatross. Only built on Linux.

#include "typing.h"
#include "wlr-data-control-unstable-v1-client-protocol.h"

#include <QBuffer>
#include <QClipboard>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QHash>
#include <QImage>
#include <QMimeData>
#include <QPointer>
#include <QSocketNotifier>
#include <QThread>

#include <cerrno>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <unistd.h>
#include <utility>
#include <wayland-client.h>

namespace {

// A larger thing copied is not kept: it would take too much memory.
constexpr qsizetype largest = 16 * 1024 * 1024;
// How long another program is given to hand over what it copied.
constexpr int readTime = 1000;
constexpr int writeTime = 2000;
// Offered with what Albatross offers, so that it knows its own.
constexpr char ownMark[] = "application/x-albatross-kept";
constexpr char secretMark[] = "x-kde-passwordManagerHint";
// The names text goes by, the first the one asked for first.
const QList<QByteArray> textNames = {"text/plain;charset=utf-8", "text/plain", "UTF8_STRING",
                                     "STRING", "TEXT"};
// What else is kept: formatted text, a picture, and files copied in Files and folders.
const QList<QByteArray> otherNames = {"text/html", "image/png", "text/uri-list"};

// Each kind offered, with what it is.
using Formats = QList<QPair<QByteArray, QByteArray>>;

class Keeper : public QObject
{
public:
    explicit Keeper(Typing *typing) : m_typing(typing) {}
    ~Keeper() override;

    // In its thread: connects and finds what it needs. False when the window manager
    // does not have it.
    bool start();
    // What Albatross copied itself.
    void own(const Formats &formats);

    // From the window manager.
    void global(wl_registry *registry, uint32_t name, const char *interface);
    void dataOffer(zwlr_data_control_offer_v1 *offer);
    void offered(zwlr_data_control_offer_v1 *offer, const char *type);
    void selection(zwlr_data_control_offer_v1 *offer);
    void finished();
    void send(zwlr_data_control_source_v1 *source, const char *type, int fd);
    void cancelled(zwlr_data_control_source_v1 *source);

private:
    void dispatch();
    void offer(const Formats &formats);
    QByteArray read(zwlr_data_control_offer_v1 *offer, const QByteArray &type);
    // Tells Typing, in its own thread, whether something can be pasted.
    void tell(bool copied);

    QPointer<Typing> m_typing;

    wl_display *m_display = nullptr;
    wl_registry *m_registry = nullptr;
    wl_seat *m_seat = nullptr;
    zwlr_data_control_manager_v1 *m_manager = nullptr;
    zwlr_data_control_device_v1 *m_device = nullptr;
    zwlr_data_control_source_v1 *m_source = nullptr;
    QSocketNotifier *m_notifier = nullptr;
    // The kinds each offer has, as told before it is the selection.
    QHash<zwlr_data_control_offer_v1 *, QList<QByteArray>> m_kinds;
    // What was last copied, to offer when nothing is.
    Formats m_kept;
    // What Albatross offers now.
    Formats m_offering;
};

Keeper *keeperOf(void *data)
{
    return static_cast<Keeper *>(data);
}

// In the order of the protocols.
const wl_registry_listener registryListener = {
    // global
    [](void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t) {
        keeperOf(data)->global(registry, name, interface);
    },
    // global_remove
    [](void *, wl_registry *, uint32_t) {},
};

const zwlr_data_control_device_v1_listener deviceListener = {
    // data_offer
    [](void *data, zwlr_data_control_device_v1 *, zwlr_data_control_offer_v1 *offer) {
        keeperOf(data)->dataOffer(offer);
    },
    // selection
    [](void *data, zwlr_data_control_device_v1 *, zwlr_data_control_offer_v1 *offer) {
        keeperOf(data)->selection(offer);
    },
    // finished
    [](void *data, zwlr_data_control_device_v1 *) { keeperOf(data)->finished(); },
    // primary_selection: only from version 2, which is not asked for
    [](void *, zwlr_data_control_device_v1 *, zwlr_data_control_offer_v1 *) {},
};

const zwlr_data_control_offer_v1_listener offerListener = {
    // offer
    [](void *data, zwlr_data_control_offer_v1 *offer, const char *type) {
        keeperOf(data)->offered(offer, type);
    },
};

const zwlr_data_control_source_v1_listener sourceListener = {
    // send
    [](void *data, zwlr_data_control_source_v1 *source, const char *type, int32_t fd) {
        keeperOf(data)->send(source, type, fd);
    },
    // cancelled
    [](void *data, zwlr_data_control_source_v1 *source) { keeperOf(data)->cancelled(source); },
};

Keeper::~Keeper()
{
    for (auto it = m_kinds.cbegin(); it != m_kinds.cend(); ++it)
        zwlr_data_control_offer_v1_destroy(it.key());
    if (m_source)
        zwlr_data_control_source_v1_destroy(m_source);
    if (m_device)
        zwlr_data_control_device_v1_destroy(m_device);
    if (m_manager)
        zwlr_data_control_manager_v1_destroy(m_manager);
    if (m_seat)
        wl_seat_destroy(m_seat);
    if (m_registry)
        wl_registry_destroy(m_registry);
    if (m_display)
        wl_display_disconnect(m_display);
}

bool Keeper::start()
{
    // A program that stops reading what is handed to it must not end Albatross: in this
    // thread a broken pipe is only an error from write.
    sigset_t broken;
    sigemptyset(&broken);
    sigaddset(&broken, SIGPIPE);
    pthread_sigmask(SIG_BLOCK, &broken, nullptr);

    m_display = wl_display_connect(nullptr);
    if (!m_display)
        return false;
    m_registry = wl_display_get_registry(m_display);
    wl_registry_add_listener(m_registry, &registryListener, this);
    wl_display_roundtrip(m_display);
    if (!m_manager || !m_seat)
        return false;
    m_device = zwlr_data_control_manager_v1_get_data_device(m_manager, m_seat);
    zwlr_data_control_device_v1_add_listener(m_device, &deviceListener, this);
    // What is copied now comes first.
    wl_display_roundtrip(m_display);
    m_notifier = new QSocketNotifier(wl_display_get_fd(m_display), QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &Keeper::dispatch);
    wl_display_flush(m_display);
    return true;
}

void Keeper::global(wl_registry *registry, uint32_t name, const char *interface)
{
    if (std::strcmp(interface, zwlr_data_control_manager_v1_interface.name) == 0 && !m_manager) {
        m_manager = static_cast<zwlr_data_control_manager_v1 *>(
            wl_registry_bind(registry, name, &zwlr_data_control_manager_v1_interface, 1));
    } else if (std::strcmp(interface, wl_seat_interface.name) == 0 && !m_seat) {
        // The first seat is the one there is.
        m_seat = static_cast<wl_seat *>(wl_registry_bind(registry, name, &wl_seat_interface, 1));
    }
}

void Keeper::dispatch()
{
    if (wl_display_dispatch(m_display) < 0) {
        // The window manager is gone: nothing more to keep.
        m_notifier->setEnabled(false);
        return;
    }
    wl_display_flush(m_display);
}

void Keeper::dataOffer(zwlr_data_control_offer_v1 *offer)
{
    m_kinds.insert(offer, {});
    zwlr_data_control_offer_v1_add_listener(offer, &offerListener, this);
}

void Keeper::offered(zwlr_data_control_offer_v1 *offer, const char *type)
{
    auto kinds = m_kinds.find(offer);
    if (kinds != m_kinds.end())
        kinds->append(QByteArray(type));
}

// Something else is copied, or nothing any more: then what was kept is offered.
void Keeper::selection(zwlr_data_control_offer_v1 *offer)
{
    if (!offer) {
        if (!m_source && !m_kept.isEmpty())
            this->offer(m_kept);
        tell(!m_kept.isEmpty());
        return;
    }
    tell(true);
    const QList<QByteArray> kinds = m_kinds.take(offer);
    // Its own, offered again, is kept already.
    if (!kinds.contains(ownMark)) {
        Formats kept;
        if (!kinds.contains(secretMark)) {
            for (const QByteArray &name : textNames) {
                if (!kinds.contains(name))
                    continue;
                const QByteArray text = read(offer, name);
                if (!text.isEmpty()) {
                    for (const QByteArray &each : textNames)
                        kept.append({each, text});
                }
                break;
            }
            for (const QByteArray &name : otherNames) {
                if (!kinds.contains(name))
                    continue;
                const QByteArray data = read(offer, name);
                if (!data.isEmpty())
                    kept.append({name, data});
            }
        }
        // What cannot be kept, or must not be, is not offered later either.
        m_kept = kept;
    }
    zwlr_data_control_offer_v1_destroy(offer);
}

void Keeper::tell(bool copied)
{
    QPointer<Typing> typing = m_typing;
    QMetaObject::invokeMethod(qApp, [typing, copied] {
        if (typing)
            typing->setCopied(copied);
    });
}

void Keeper::finished()
{
    // The seat is gone; there will be no more.
    zwlr_data_control_device_v1_destroy(m_device);
    m_device = nullptr;
}

void Keeper::own(const Formats &formats)
{
    m_kept = formats;
    offer(formats);
}

// The new is offered before the old is taken away, which the window manager then cancels,
// so that there is no moment when nothing is copied.
void Keeper::offer(const Formats &formats)
{
    if (!m_manager || !m_device || formats.isEmpty())
        return;
    m_offering = formats;
    m_source = zwlr_data_control_manager_v1_create_data_source(m_manager);
    zwlr_data_control_source_v1_add_listener(m_source, &sourceListener, this);
    for (const auto &format : formats)
        zwlr_data_control_source_v1_offer(m_source, format.first.constData());
    zwlr_data_control_source_v1_offer(m_source, ownMark);
    zwlr_data_control_device_v1_set_selection(m_device, m_source);
    wl_display_flush(m_display);
}

void Keeper::send(zwlr_data_control_source_v1 *source, const char *type, int fd)
{
    QByteArray data;
    if (source == m_source) {
        for (const auto &format : std::as_const(m_offering)) {
            if (format.first == type) {
                data = format.second;
                break;
            }
        }
    }
    // Never waiting on a program that stops reading.
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
    QElapsedTimer clock;
    clock.start();
    qsizetype written = 0;
    while (written < data.size()) {
        pollfd ready{fd, POLLOUT, 0};
        const int left = writeTime - int(clock.elapsed());
        if (left <= 0 || poll(&ready, 1, left) <= 0)
            break;
        const ssize_t now = ::write(fd, data.constData() + written, size_t(data.size() - written));
        if (now < 0 && (errno == EINTR || errno == EAGAIN))
            continue;
        if (now <= 0)
            break;
        written += now;
    }
    close(fd);
}

void Keeper::cancelled(zwlr_data_control_source_v1 *source)
{
    if (source == m_source) {
        m_source = nullptr;
        m_offering.clear();
    }
    zwlr_data_control_source_v1_destroy(source);
}

// Through a pipe, which the other program writes to; at most readTime.
QByteArray Keeper::read(zwlr_data_control_offer_v1 *offer, const QByteArray &type)
{
    int ends[2];
    if (pipe2(ends, O_CLOEXEC) != 0)
        return {};
    zwlr_data_control_offer_v1_receive(offer, type.constData(), ends[1]);
    wl_display_flush(m_display);
    close(ends[1]);
    QByteArray data;
    char chunk[65536];
    QElapsedTimer clock;
    clock.start();
    for (;;) {
        pollfd ready{ends[0], POLLIN, 0};
        const int left = readTime - int(clock.elapsed());
        if (left <= 0 || poll(&ready, 1, left) <= 0) {
            data.clear();
            break;
        }
        const ssize_t now = ::read(ends[0], chunk, sizeof chunk);
        if (now < 0 && errno == EINTR)
            continue;
        if (now <= 0)
            break;
        data.append(chunk, now);
        if (data.size() > largest) {
            data.clear();
            break;
        }
    }
    close(ends[0]);
    return data;
}

// What Albatross copied, in each kind Qt has it in, and text in each of its names.
Formats formatsOf(const QMimeData *mime)
{
    Formats formats;
    if (!mime || mime->data(QLatin1String(secretMark)) == "secret")
        return formats;
    qsizetype size = 0;
    const QStringList names = mime->formats();
    for (const QString &name : names) {
        const QByteArray type = name.toUtf8();
        // Text comes below; Qt's own kinds mean nothing to other programs.
        if (textNames.contains(type) || type.startsWith("application/x-qt") || type == "image/png")
            continue;
        const QByteArray data = mime->data(name);
        if (data.isEmpty())
            continue;
        size += data.size();
        formats.append({type, data});
    }
    if (mime->hasImage()) {
        QByteArray png;
        QBuffer buffer(&png);
        buffer.open(QIODevice::WriteOnly);
        if (qvariant_cast<QImage>(mime->imageData()).save(&buffer, "PNG")) {
            size += png.size();
            formats.append({"image/png", png});
        }
    }
    if (mime->hasText()) {
        const QByteArray text = mime->text().toUtf8();
        size += text.size();
        for (const QByteArray &name : textNames)
            formats.append({name, text});
    }
    return size > largest ? Formats() : formats;
}

} // namespace

bool keepWaylandClipboard(Typing *typing)
{
    auto *thread = new QThread(typing);
    thread->setObjectName(QStringLiteral("albatross-clipboard"));
    auto *keeper = new Keeper(typing);
    keeper->moveToThread(thread);
    thread->start();
    bool started = false;
    QMetaObject::invokeMethod(keeper, [keeper] { return keeper->start(); },
                              Qt::BlockingQueuedConnection, &started);
    // Taken away in its own thread, which then ends.
    const auto end = [thread, keeper] {
        QMetaObject::invokeMethod(keeper, [keeper] { delete keeper; }, Qt::BlockingQueuedConnection);
        thread->quit();
        thread->wait(1000);
    };
    if (!started) {
        end();
        delete thread;
        return false;
    }
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, typing, end);
    // What Albatross copies is offered by the keeper at once. Qt's clipboard is read here,
    // in Albatross's own thread.
    QClipboard *board = QGuiApplication::clipboard();
    QObject::connect(board, &QClipboard::dataChanged, typing, [board, keeper] {
        if (!board->ownsClipboard())
            return;
        const Formats formats = formatsOf(board->mimeData());
        if (!formats.isEmpty())
            QMetaObject::invokeMethod(keeper, [keeper, formats] { keeper->own(formats); });
    });
    return true;
}
