#include "otherwindows.h"

#ifdef ALBATROSS_WAYLAND
#include <LayerShellQt/Window>
#include <QGuiApplication>
#endif

OtherWindows::OtherWindows(QObject *parent) : QObject(parent)
{
    m_settle.setSingleShot(true);
    m_settle.setInterval(150);
    connect(&m_settle, &QTimer::timeout, this, [this] { show(otherInFront()); });
#ifdef ALBATROSS_WAYLAND
    watchWaylandWindows(this);
#endif
}

void OtherWindows::close()
{
    if (otherInFront())
        emit closeAsked(m_front);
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

void OtherWindows::update(quint64 id, const QString &appId, const QString &title, bool activated)
{
    m_windows.insert(id, {appId != QLatin1String(own), title});
    if (activated)
        m_front = id;
    look();
}

void OtherWindows::remove(quint64 id)
{
    m_windows.remove(id);
    if (m_front == id)
        m_front = 0;
    look();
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
