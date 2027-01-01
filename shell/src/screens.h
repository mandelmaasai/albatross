#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

// The screens connected to the computer, and how they are used: the same picture
// on both, only one of them, or one large desktop over both (Settings, Display).
// A screen that is connected is mirrored at first, and found() says so.
//
// On Linux the window manager tells which screens there are and places them
// (waylandscreens.cpp). Elsewhere there are none, and the tests make up their own
// with setHeads() and read what would be asked for in applied().
class Screens : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Each: name ("eDP-1"), label ("Built-in screen", or the maker's name),
    // primary, internal, enabled, and width and height in pixels.
    Q_PROPERTY(QVariantList list READ list NOTIFY listChanged)
    // More than one screen is connected.
    Q_PROPERTY(bool external READ external NOTIFY listChanged)
    // "mirror", "external" (only the external screen), "primary" (only the primary
    // one) or "extend".
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)
    // Where the external screen stands beside the primary one when extended:
    // "left", "right", "above" or "below".
    Q_PROPERTY(QString place READ place WRITE setPlace NOTIFY placeChanged)
    // The screens are one desktop now: extended, with more than one in use.
    Q_PROPERTY(bool extended READ extended NOTIFY listChanged)
    // How much larger everything is shown, 1 to 1.5 (Settings, Accessibility, Text size):
    // the scale of the screens, which all programs follow. Less where a screen is so
    // small that an app would not fit, and zooms has the steps that do fit the primary one.
    Q_PROPERTY(double zoom READ zoom WRITE setZoom NOTIFY zoomChanged)
    Q_PROPERTY(QVariantList zooms READ zooms NOTIFY listChanged)
    // The lid of a laptop is closed: its screen is off while another is connected.
    Q_PROPERTY(bool lidClosed READ lidClosed NOTIFY lidClosedChanged)
    // The screens are being arranged in Settings: each shows its name in a corner.
    Q_PROPERTY(bool arranging READ arranging WRITE setArranging NOTIFY arrangingChanged)
    // What went wrong when the screens were last set up, or empty.
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)

public:
    // One screen, as the window manager tells it.
    struct Head {
        QString name;
        QString make;
        QString model;
        bool enabled = true;
        int x = 0;
        int y = 0;
        double scale = 1;
        // The size in pixels of the mode it is given: the one in use, else the one
        // it prefers.
        int width = 0;
        int height = 0;
    };
    // What one screen is to be.
    struct Want {
        QString name;
        bool enabled = true;
        int x = 0;
        int y = 0;
        double scale = 1;

        bool operator==(const Want &other) const;
    };

    explicit Screens(QObject *parent = nullptr);

    QVariantList list() const;
    bool external() const { return m_heads.size() > 1; }
    QString mode() const { return m_mode; }
    void setMode(const QString &mode);
    QString place() const { return m_place; }
    void setPlace(const QString &place);
    bool extended() const;
    double zoom() const { return m_zoom; }
    void setZoom(double zoom);
    QVariantList zooms() const;
    bool lidClosed() const { return m_lidClosed; }
    bool arranging() const { return m_arranging; }
    void setArranging(bool arranging);
    QString problem() const { return m_problem; }

    // Which way a window on this screen goes to come to the next one in use:
    // "left", "right", "up" or "down", or empty when there is none.
    Q_INVOKABLE QString directionFrom(const QString &screen) const;
    // The label of a screen by its name, as the list has it.
    Q_INVOKABLE QString labelOf(const QString &screen) const;
    // What a screen of the list is called beside another: "Home screen" for the
    // first, which has the home screen (the built-in one, else the first by
    // name), and the other by its own name, as "Samsung C24F390".
    Q_INVOKABLE QString roleOf(const QVariantMap &screen) const;

    // From the window manager, each time anything about the screens has changed.
    void setHeads(const QList<Head> &heads);
    // The window manager has done what was asked, or could not.
    void applyDone(bool ok);
    // Where the lid's state is read; empty for none.
    void setLidPath(const QString &path);
    // How the window manager is asked to set the screens up; until there is one,
    // nothing is waited for.
    void setApplier(std::function<void(const QList<Want> &)> apply) { m_apply = std::move(apply); }
    // What was asked of the window manager last, for the tests.
    QList<Want> applied() const { return m_applied; }
    // What the screens are to be, from what they are, the choice and the lid.
    QList<Want> plan() const;

    static bool isInternal(const QString &name);

signals:
    void listChanged();
    void modeChanged();
    void placeChanged();
    void zoomChanged();
    void lidClosedChanged();
    void arrangingChanged();
    void problemChanged();
    // A screen was connected, which is now mirrored.
    void found(const QString &label);

private:
    void update();
    void readLid();
    void setProblem(const QString &problem);
    QList<Head> ordered() const;
    // The scale a screen has before the zoom, and with it.
    double baseOf(const Head &head) const;
    double scaleOf(const Head &head) const;

    QList<Head> m_heads;
    QString m_mode = QStringLiteral("mirror");
    QString m_place = QStringLiteral("right");
    double m_zoom = 1;
    // The scale that each built-in screen had without the zoom, by name.
    QHash<QString, double> m_base;
    bool m_lidClosed = false;
    bool m_arranging = false;
    QString m_problem;
    // The external screens connected so far, by name.
    QSet<QString> m_known;
    // Waiting for the window manager to answer, something more to do then, and
    // what was asked last.
    bool m_waiting = false;
    bool m_again = false;
    QList<Want> m_applied;
    // What could not be done, so that it is not asked again and again.
    QList<Want> m_refused;
    std::function<void(const QList<Want> &)> m_apply;
    QString m_lidPath;
    QTimer m_lidTimer;
};

#ifdef ALBATROSS_WAYLAND
// Tells "screens" about the screens there are, and sets them up, if the window
// manager can.
void watchWaylandScreens(Screens *screens);
#endif
