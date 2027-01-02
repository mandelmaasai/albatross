#include "otherwindows.h"

#include <QRegularExpression>
#include "firefoxlook.h"

#include <QDateTime>
#include <QDebug>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStringList>
#include <algorithm>

#ifdef ALBATROSS_WAYLAND
#include <LayerShellQt/Window>
#include <QGuiApplication>
#endif

OtherWindows::OtherWindows(QObject *parent) : QObject(parent)
{
    m_settle.setSingleShot(true);
    m_settle.setInterval(150);
    connect(&m_settle, &QTimer::timeout, this, [this] { show(otherInFront()); });
    const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/albatross/");
    m_appWindows = qEnvironmentVariable("ALBATROSS_APP_WINDOWS") == QLatin1String("1")
        || QFileInfo::exists(config + QStringLiteral("app-windows"))
        || QFileInfo::exists(config + QStringLiteral("settings-window"));
    if (m_appWindows)
        qInfo("Each app opens in a window of its own (app-windows)");
#ifdef ALBATROSS_WAYLAND
    watchWaylandWindows(this);
#endif
}

void OtherWindows::close()
{
    if (otherInFront())
        emit closeAsked(m_front);
}

void OtherWindows::closeWindow(quint64 id)
{
    if (m_windows.value(id).other)
        emit closeAsked(id);
}

void OtherWindows::activate(quint64 id)
{
    if (m_windows.value(id).other)
        emit activateAsked(id);
}

void OtherWindows::showAlbatross(const QString &title)
{
    emit albatrossAsked(title);
}

void OtherWindows::setAppWindows(bool apart)
{
    if (m_appWindows == apart)
        return;
    m_appWindows = apart;
    emit appWindowsChanged();
}

bool OtherWindows::activateBrowser()
{
    const QVariantList windows = list();
    for (const QVariant &window : windows) {
        const QVariantMap found = window.toMap();
        if (found.value(QStringLiteral("appId")).toString().startsWith(QLatin1String("firefox"),
                                                                       Qt::CaseInsensitive)) {
            emit activateAsked(found.value(QStringLiteral("id")).toULongLong());
            return true;
        }
    }
    return false;
}

bool OtherWindows::activateApp(const QString &appId)
{
    const QVariantList windows = list();
    for (const QVariant &window : windows) {
        const QVariantMap found = window.toMap();
        if (found.value(QStringLiteral("appId")).toString().compare(appId, Qt::CaseInsensitive) == 0) {
            emit activateAsked(found.value(QStringLiteral("id")).toULongLong());
            return true;
        }
    }
    return false;
}

QVariantList OtherWindows::list() const
{
    QList<quint64> ids;
    for (auto it = m_windows.cbegin(); it != m_windows.cend(); ++it) {
        if (it->other && !it->child)
            ids.append(it.key());
    }
    std::sort(ids.begin(), ids.end(), [this](quint64 a, quint64 b) {
        return m_windows.value(a).used > m_windows.value(b).used;
    });
    QVariantList result;
    for (const quint64 id : std::as_const(ids)) {
        const Entry &entry = m_windows.value(id);
        result.append(QVariantMap{{QStringLiteral("id"), id},
                                  {QStringLiteral("appId"), entry.appId},
                                  {QStringLiteral("title"), entry.title},
                                  {QStringLiteral("used"), entry.used},
                                  {QStringLiteral("front"), m_inFront && id == m_front},
                                  {QStringLiteral("screen"), entry.screen}});
    }
    return result;
}

QVariantMap OtherWindows::frontOn(const QString &screen) const
{
    // The one used last on that screen is the one on top there.
    quint64 top = 0;
    qint64 used = -1;
    for (auto it = m_windows.cbegin(); it != m_windows.cend(); ++it) {
        if (!it->child && it->screen == screen && it->used > used) {
            top = it.key();
            used = it->used;
        }
    }
    if (top == 0 || !m_windows.value(top).other)
        return {};
    const Entry &entry = m_windows.value(top);
    return QVariantMap{{QStringLiteral("id"), top},
                       {QStringLiteral("appId"), entry.appId},
                       {QStringLiteral("title"), entry.title},
                       {QStringLiteral("used"), entry.used},
                       {QStringLiteral("front"), m_inFront && top == m_front},
                       {QStringLiteral("screen"), entry.screen}};
}

void OtherWindows::moveToScreen(quint64 id, const QString &direction)
{
    static const QStringList ways{QStringLiteral("left"), QStringLiteral("right"),
                                  QStringLiteral("up"), QStringLiteral("down")};
    if (!ways.contains(direction) || (id != 0 && !m_windows.value(id).other))
        return;
    emit moveAsked(id, direction);
}

void OtherWindows::moveOwnToScreen(const QString &title, const QString &direction)
{
    static const QStringList ways{QStringLiteral("left"), QStringLiteral("right"),
                                  QStringLiteral("up"), QStringLiteral("down")};
    if (!ways.contains(direction))
        return;
    for (auto it = m_windows.cbegin(); it != m_windows.cend(); ++it) {
        if (!it->other && !it->child && it->title == title) {
            emit moveAsked(it.key(), direction);
            return;
        }
    }
}

QString OtherWindows::screenOfOwn(const QString &title) const
{
    for (auto it = m_windows.cbegin(); it != m_windows.cend(); ++it) {
        if (!it->other && !it->child && it->title == title)
            return it->screen;
    }
    return {};
}

void OtherWindows::setScreen(quint64 id, const QString &screen)
{
    auto found = m_windows.find(id);
    if (found == m_windows.end() || found->screen == screen)
        return;
    found->screen = screen;
    // In the journal, to see how windows go between screens: which program, not what it shows.
    qInfo().noquote() << "Screens: window" << id << found->appId << "is on" << (screen.isEmpty() ? "no screen" : screen);
    emit listChanged();
}

void OtherWindows::setLocked(bool locked)
{
    if (m_locked == locked)
        return;
    m_locked = locked;
    emit lockedChanged();
}

bool OtherWindows::canCover()
{
#ifdef ALBATROSS_WAYLAND
    return QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
#else
    return false;
#endif
}

void OtherWindows::placeCover(QQuickWindow *cover, bool takesKeys)
{
#ifdef ALBATROSS_WAYLAND
    if (!cover || !canCover())
        return;
    LayerShellQt::Window *layer = LayerShellQt::Window::get(cover);
    LayerShellQt::Window::Anchors edges{LayerShellQt::Window::AnchorTop};
    edges.setFlag(LayerShellQt::Window::AnchorBottom);
    edges.setFlag(LayerShellQt::Window::AnchorLeft);
    edges.setFlag(LayerShellQt::Window::AnchorRight);
    layer->setScope(QStringLiteral("albatross-lock"));
    // Above everything, also the strip, the notices and programs that fill the screen.
    layer->setLayer(LayerShellQt::Window::LayerOverlay);
    layer->setAnchors(edges);
    // The whole screen, not only what the strip leaves.
    layer->setExclusiveZone(-1);
    // The window manager then gives the keys to no other window, also not one
    // that opens or is brought forward while the screen is locked.
    layer->setKeyboardInteractivity(takesKeys
                                            ? LayerShellQt::Window::KeyboardInteractivityExclusive
                                            : LayerShellQt::Window::KeyboardInteractivityNone);
#else
    Q_UNUSED(cover)
    Q_UNUSED(takesKeys)
#endif
}

void OtherWindows::placeStrip(QQuickWindow *strip)
{
#ifdef ALBATROSS_WAYLAND
    if (!strip || !QGuiApplication::platformName().startsWith(QLatin1String("wayland")))
        return;
    // The layer shell is how panels are made on Wayland.
    LayerShellQt::Window *layer = LayerShellQt::Window::get(strip);
    LayerShellQt::Window::Anchors edges{LayerShellQt::Window::AnchorTop};
    edges.setFlag(LayerShellQt::Window::AnchorLeft);
    edges.setFlag(LayerShellQt::Window::AnchorRight);
    layer->setScope(QStringLiteral("albatross-strip"));
    // Not above windows that fill the screen, such as Albatross's own.
    layer->setLayer(LayerShellQt::Window::LayerTop);
    layer->setAnchors(edges);
    layer->setExclusiveZone(strip->height());
    // The keys keep going to the window below.
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
#else
    Q_UNUSED(strip)
#endif
}

void OtherWindows::placeNotice(QQuickWindow *notice, int margin)
{
#ifdef ALBATROSS_WAYLAND
    if (!notice || !QGuiApplication::platformName().startsWith(QLatin1String("wayland")))
        return;
    LayerShellQt::Window *layer = LayerShellQt::Window::get(notice);
    LayerShellQt::Window::Anchors edges{LayerShellQt::Window::AnchorBottom};
    edges.setFlag(LayerShellQt::Window::AnchorRight);
    layer->setScope(QStringLiteral("albatross-notice"));
    // Above the strip, and above a program that fills the screen.
    layer->setLayer(LayerShellQt::Window::LayerOverlay);
    layer->setAnchors(edges);
    layer->setMargins(QMargins(0, 0, margin, margin));
    layer->setExclusiveZone(0);
    // What is typed keeps going to the program.
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
#else
    Q_UNUSED(notice)
    Q_UNUSED(margin)
#endif
}

void OtherWindows::placeBackdrop(QQuickWindow *backdrop)
{
#ifdef ALBATROSS_WAYLAND
    if (!backdrop || !canCover())
        return;
    LayerShellQt::Window *layer = LayerShellQt::Window::get(backdrop);
    LayerShellQt::Window::Anchors edges{LayerShellQt::Window::AnchorTop};
    edges.setFlag(LayerShellQt::Window::AnchorBottom);
    edges.setFlag(LayerShellQt::Window::AnchorLeft);
    edges.setFlag(LayerShellQt::Window::AnchorRight);
    layer->setScope(QStringLiteral("albatross-backdrop"));
    layer->setLayer(LayerShellQt::Window::LayerBackground);
    layer->setAnchors(edges);
    // The whole screen, whatever lies along its edges.
    layer->setExclusiveZone(-1);
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
#else
    Q_UNUSED(backdrop)
#endif
}

void OtherWindows::placeCorner(QQuickWindow *corner, int margin)
{
#ifdef ALBATROSS_WAYLAND
    if (!corner || !canCover())
        return;
    LayerShellQt::Window *layer = LayerShellQt::Window::get(corner);
    LayerShellQt::Window::Anchors edges{LayerShellQt::Window::AnchorTop};
    edges.setFlag(LayerShellQt::Window::AnchorRight);
    layer->setScope(QStringLiteral("albatross-corner"));
    // Above Albatross's own window too, which fills its screen.
    layer->setLayer(LayerShellQt::Window::LayerOverlay);
    layer->setAnchors(edges);
    layer->setMargins(QMargins(0, margin, margin, 0));
    layer->setExclusiveZone(0);
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
#else
    Q_UNUSED(corner)
    Q_UNUSED(margin)
#endif
}

void OtherWindows::placeKeyboard(QQuickWindow *keyboard)
{
#ifdef ALBATROSS_WAYLAND
    if (!keyboard || !QGuiApplication::platformName().startsWith(QLatin1String("wayland")))
        return;
    LayerShellQt::Window *layer = LayerShellQt::Window::get(keyboard);
    LayerShellQt::Window::Anchors edges{LayerShellQt::Window::AnchorBottom};
    edges.setFlag(LayerShellQt::Window::AnchorLeft);
    edges.setFlag(LayerShellQt::Window::AnchorRight);
    layer->setScope(QStringLiteral("albatross-keyboard"));
    // Above a program that fills the screen too.
    layer->setLayer(LayerShellQt::Window::LayerOverlay);
    layer->setAnchors(edges);
    // The field that is written in is not hidden under it.
    layer->setExclusiveZone(keyboard->height());
    // The field keeps the keys, or it would no longer wait for writing.
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
#else
    Q_UNUSED(keyboard)
#endif
}

void OtherWindows::update(quint64 id, const QString &givenId, const QString &title,
                          bool activated, bool child)
{
    // Chromium and the apps built on it add their folder to the name when it is not
    // the usual one, as ChatGPT does: "chatgpt (/home/ada/.config/Codex)". The app is
    // what comes before.
    static const QRegularExpression folder(QStringLiteral(" \\(/[^)]*\\)$"));
    const QString appId = QString(givenId).remove(folder);
    // Android's own desktop, behind the windows of its apps, is not one of them: the
    // window manager puts it away (rc.xml), and it is not listed.
    if (appId == QLatin1String("Waydroid")) {
        if (m_windows.contains(id))
            remove(id);
        return;
    }
    // A window is in use when it appears, and each time it is the one in front.
    const bool known = m_windows.contains(id);
#ifdef Q_OS_LINUX
    // A Firefox profile made just now gets the larger buttons from its next start.
    if (!known && appId.startsWith(QLatin1String("firefox")))
        FirefoxLook::apply();
#endif
    Entry entry{appId != QLatin1String(own), child, appId, title,
                known ? m_windows.value(id).used : QDateTime::currentMSecsSinceEpoch(),
                m_windows.value(id).screen};
    if (activated) {
        if (m_front != id)
            entry.used = QDateTime::currentMSecsSinceEpoch();
        m_front = id;
    }
    m_windows.insert(id, entry);
    look();
    emit listChanged();
}

void OtherWindows::remove(quint64 id)
{
    m_windows.remove(id);
    if (m_front == id)
        m_front = 0;
    look();
    emit listChanged();
}

// Shows a new window at once, and waits a moment before saying there is none.
void OtherWindows::look()
{
    if (otherInFront()) {
        m_settle.stop();
        show(true);
    } else if (m_inFront && !m_settle.isActive()) {
        m_settle.start();
    }
}

void OtherWindows::show(bool inFront)
{
    if (inFront && m_title != m_windows.value(m_front).title) {
        m_title = m_windows.value(m_front).title;
        emit titleChanged();
    }
    if (m_inFront != inFront) {
        m_inFront = inFront;
        emit inFrontChanged();
    }
}
