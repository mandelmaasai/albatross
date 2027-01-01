#include "screens.h"

#include <QDir>
#include <QFile>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

const QStringList modes{QStringLiteral("mirror"), QStringLiteral("external"),
                        QStringLiteral("primary"), QStringLiteral("extend")};
const QStringList places{QStringLiteral("left"), QStringLiteral("right"), QStringLiteral("above"),
                         QStringLiteral("below")};

// The steps of Text size, and the least room that the apps are made for.
const double zoomSteps[] = {1, 1.15, 1.3, 1.5};
const double leastWidth = 1000;
const double leastHeight = 560;

bool same(double a, double b)
{
    return std::abs(a - b) < 0.005;
}

// The size of a screen on the desktop, which its scale makes smaller.
double logicalWidth(const Screens::Head &head, double scale)
{
    return head.width / (scale > 0 ? scale : 1);
}

double logicalHeight(const Screens::Head &head, double scale)
{
    return head.height / (scale > 0 ? scale : 1);
}

// Scales in the steps that the window manager tells programs about (120ths),
// down, so that a mirrored screen still shows all of the other.
double rounded(double scale)
{
    return std::floor(scale * 120 + 1e-6) / 120;
}

// No position below nought, which some programs take badly.
void fromNought(QList<Screens::Want> *wants)
{
    int left = std::numeric_limits<int>::max();
    int top = std::numeric_limits<int>::max();
    for (const Screens::Want &want : std::as_const(*wants)) {
        if (want.enabled) {
            left = std::min(left, want.x);
            top = std::min(top, want.y);
        }
    }
    if (left == std::numeric_limits<int>::max())
        return;
    for (Screens::Want &want : *wants) {
        if (want.enabled) {
            want.x -= left;
            want.y -= top;
        }
    }
}

} // namespace

bool Screens::Want::operator==(const Want &other) const
{
    return name == other.name && enabled == other.enabled
           && (!enabled || (x == other.x && y == other.y && std::abs(scale - other.scale) < 0.005));
}

Screens::Screens(QObject *parent) : QObject(parent)
{
    // A laptop tells whether its lid is closed here.
    const QDir lids(QStringLiteral("/proc/acpi/button/lid"));
    const QStringList found = lids.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    if (!found.isEmpty())
        m_lidPath = lids.filePath(found.first() + QStringLiteral("/state"));
    // Only looked at while another screen is connected, when it matters.
    m_lidTimer.setInterval(2000);
    connect(&m_lidTimer, &QTimer::timeout, this, &Screens::readLid);
#ifdef ALBATROSS_WAYLAND
    watchWaylandScreens(this);
#endif
}

bool Screens::isInternal(const QString &name)
{
    return name.startsWith(QLatin1String("eDP")) || name.startsWith(QLatin1String("LVDS"))
           || name.startsWith(QLatin1String("DSI"));
}

// The built-in screen keeps the scale it came with; the others are made 1 again.
double Screens::baseOf(const Head &head) const
{
    return isInternal(head.name) ? m_base.value(head.name, 1) : 1;
}

// The zoom, or the largest step below it that leaves an app the room it needs.
double Screens::scaleOf(const Head &head) const
{
    const double base = baseOf(head);
    double best = 1;
    for (const double step : zoomSteps) {
        if (step <= m_zoom + 0.005 && logicalWidth(head, base * step) >= leastWidth
                && logicalHeight(head, base * step) >= leastHeight)
            best = step;
    }
    return base * best;
}

void Screens::setZoom(double zoom)
{
    zoom = std::clamp(zoom, 1.0, 1.5);
    if (same(zoom, m_zoom))
        return;
    m_zoom = zoom;
    emit zoomChanged();
    update();
}

QVariantList Screens::zooms() const
{
    QVariantList result;
    const QList<Head> heads = ordered();
    if (heads.isEmpty())
        return result;
    const Head &head = heads.first();
    for (const double step : zoomSteps) {
        if (step == 1
                || (logicalWidth(head, baseOf(head) * step) >= leastWidth
                    && logicalHeight(head, baseOf(head) * step) >= leastHeight))
            result.append(qRound(step * 100));
    }
    return result;
}

// The built-in screen first, as the primary one; else in the order of their names.
QList<Screens::Head> Screens::ordered() const
{
    QList<Head> heads = m_heads;
    std::stable_sort(heads.begin(), heads.end(), [](const Head &a, const Head &b) {
        if (isInternal(a.name) != isInternal(b.name))
            return isInternal(a.name);
        return a.name < b.name;
    });
    return heads;
}

QString Screens::roleOf(const QVariantMap &screen) const
{
    if (screen.isEmpty())
        return {};
    if (screen.value(QStringLiteral("primary")).toBool())
        return QStringLiteral("Home screen");
    return screen.value(QStringLiteral("label")).toString();
}

QString Screens::labelOf(const QString &screen) const
{
    if (isInternal(screen))
        return QStringLiteral("Built-in screen");
    for (const Head &head : m_heads) {
        if (head.name == screen) {
            const QString named = (head.make + QLatin1Char(' ') + head.model).trimmed();
            if (!named.isEmpty())
                return named;
        }
    }
    return QStringLiteral("External screen");
}

QVariantList Screens::list() const
{
    QVariantList result;
    const QList<Head> heads = ordered();
    for (qsizetype i = 0; i < heads.size(); ++i) {
        const Head &head = heads.at(i);
        result.append(QVariantMap{{QStringLiteral("name"), head.name},
                                  {QStringLiteral("label"), labelOf(head.name)},
                                  {QStringLiteral("primary"), i == 0},
                                  {QStringLiteral("internal"), isInternal(head.name)},
                                  {QStringLiteral("enabled"), head.enabled},
                                  {QStringLiteral("width"), head.width},
                                  {QStringLiteral("height"), head.height}});
    }
    return result;
}

void Screens::setMode(const QString &mode)
{
    if (mode == m_mode || !modes.contains(mode))
        return;
    m_mode = mode;
    emit modeChanged();
    emit listChanged();
    update();
}

void Screens::setPlace(const QString &place)
{
    if (place == m_place || !places.contains(place))
        return;
    m_place = place;
    emit placeChanged();
    update();
}

void Screens::setArranging(bool arranging)
{
    if (arranging == m_arranging)
        return;
    m_arranging = arranging;
    emit arrangingChanged();
}

bool Screens::extended() const
{
    if (m_mode != QLatin1String("extend"))
        return false;
    const QList<Want> wants = plan();
    return std::count_if(wants.cbegin(), wants.cend(), [](const Want &want) { return want.enabled; })
           > 1;
}

QList<Screens::Want> Screens::plan() const
{
    QList<Want> wants;
    QList<Head> heads = ordered();
    if (heads.isEmpty())
        return wants;
    // With the lid closed the built-in screen is off, while another is there.
    if (m_lidClosed && heads.size() > 1 && isInternal(heads.first().name)) {
        wants.append(Want{heads.first().name, false});
        heads.removeFirst();
    }
    const Head primary = heads.first();
    const double scale = scaleOf(primary);
    const QString mode = heads.size() == 1 ? QStringLiteral("primary") : m_mode;

    if (mode == QLatin1String("external")) {
        wants.append(Want{primary.name, false});
        // More than one external screen stand in a row.
        int x = 0;
        for (qsizetype i = 1; i < heads.size(); ++i) {
            const double own = scaleOf(heads.at(i));
            wants.append(Want{heads.at(i).name, true, x, 0, own});
            x += int(std::lround(logicalWidth(heads.at(i), own)));
        }
    } else if (mode == QLatin1String("primary")) {
        wants.append(Want{primary.name, true, 0, 0, scale});
        for (qsizetype i = 1; i < heads.size(); ++i)
            wants.append(Want{heads.at(i).name, false});
    } else if (mode == QLatin1String("mirror")) {
        // The others lie over the primary one, scaled so that all of it is seen,
        // in the middle where their shape is not the same.
        const double width = logicalWidth(primary, scale);
        const double height = logicalHeight(primary, scale);
        wants.append(Want{primary.name, true, 0, 0, scale});
        for (qsizetype i = 1; i < heads.size(); ++i) {
            const Head &head = heads.at(i);
            const double fits = width > 0 && height > 0
                    ? rounded(std::clamp(std::min(head.width / width, head.height / height), 0.25, 8.0))
                    : 1;
            wants.append(Want{head.name, true,
                              int(std::lround((width - logicalWidth(head, fits)) / 2)),
                              int(std::lround((height - logicalHeight(head, fits)) / 2)), fits});
        }
    } else {
        // Extended: each beside the one before, on the side chosen, in the middle of it.
        wants.append(Want{primary.name, true, 0, 0, scale});
        double left = 0;
        double top = 0;
        double width = logicalWidth(primary, scale);
        double height = logicalHeight(primary, scale);
        for (qsizetype i = 1; i < heads.size(); ++i) {
            const Head &head = heads.at(i);
            const double own = scaleOf(head);
            const double ownWidth = logicalWidth(head, own);
            const double ownHeight = logicalHeight(head, own);
            double x = left + (width - ownWidth) / 2;
            double y = top + (height - ownHeight) / 2;
            if (m_place == QLatin1String("left"))
                x = left - ownWidth;
            else if (m_place == QLatin1String("above"))
                y = top - ownHeight;
            else if (m_place == QLatin1String("below"))
                y = top + height;
            else
                x = left + width;
            wants.append(Want{head.name, true, int(std::lround(x)), int(std::lround(y)), own});
            left = std::lround(x);
            top = std::lround(y);
            width = ownWidth;
            height = ownHeight;
        }
    }
    fromNought(&wants);
    return wants;
}

QString Screens::directionFrom(const QString &screen) const
{
    QList<Head> shown;
    for (const Head &head : ordered()) {
        if (head.enabled)
            shown.append(head);
    }
    if (shown.size() < 2)
        return {};
    qsizetype at = 0;
    for (qsizetype i = 0; i < shown.size(); ++i) {
        if (shown.at(i).name == screen)
            at = i;
    }
    const Head &from = shown.at(at);
    const Head &to = shown.at((at + 1) % shown.size());
    const double dx = (to.x + logicalWidth(to, to.scale) / 2) - (from.x + logicalWidth(from, from.scale) / 2);
    const double dy = (to.y + logicalHeight(to, to.scale) / 2) - (from.y + logicalHeight(from, from.scale) / 2);
    if (std::abs(dx) >= std::abs(dy))
        return dx >= 0 ? QStringLiteral("right") : QStringLiteral("left");
    return dy >= 0 ? QStringLiteral("down") : QStringLiteral("up");
}

void Screens::setHeads(const QList<Head> &heads)
{
    // A screen connected now is mirrored first, whatever was chosen before.
    m_heads = heads;
    for (const Head &head : heads) {
        if (!isInternal(head.name) || !head.enabled || head.scale <= 0)
            continue;
        // A scale that is one of the steps of the zoom was set here, also when Albatross
        // starts again in the same session; any other is the screen's own.
        const double base = m_base.value(head.name, 1);
        const bool ours = std::any_of(std::begin(zoomSteps), std::end(zoomSteps), [&](double step) {
            return same(base * step, head.scale);
        });
        if (!ours || !m_base.contains(head.name))
            m_base.insert(head.name, ours ? base : head.scale);
    }
    const QList<Head> now = ordered();
    QSet<QString> names;
    QStringList fresh;
    for (qsizetype i = 0; i < now.size(); ++i) {
        names.insert(now.at(i).name);
        if (i > 0 && !m_known.contains(now.at(i).name))
            fresh.append(now.at(i).name);
    }
    m_known = names;
    if (!fresh.isEmpty() && m_mode != QLatin1String("mirror")) {
        m_mode = QStringLiteral("mirror");
        emit modeChanged();
    }
    emit listChanged();

    const bool lid = !m_lidPath.isEmpty() && now.size() > 1 && isInternal(now.first().name);
    if (lid && !m_lidTimer.isActive()) {
        m_lidTimer.start();
        readLid();
    } else if (!lid) {
        m_lidTimer.stop();
        if (m_lidClosed) {
            m_lidClosed = false;
            emit lidClosedChanged();
        }
    }
    update();
    for (const QString &name : std::as_const(fresh))
        emit found(labelOf(name));
}

void Screens::setLidPath(const QString &path)
{
    m_lidPath = path;
    if (path.isEmpty()) {
        m_lidTimer.stop();
        return;
    }
    const QList<Head> now = ordered();
    if (now.size() > 1 && isInternal(now.first().name)) {
        m_lidTimer.start();
        readLid();
    }
}

void Screens::readLid()
{
    QFile file(m_lidPath);
    const bool closed = file.open(QIODevice::ReadOnly) && file.readAll().contains("closed");
    if (closed == m_lidClosed)
        return;
    m_lidClosed = closed;
    emit lidClosedChanged();
    emit listChanged();
    update();
}

void Screens::update()
{
    if (m_waiting) {
        m_again = true;
        return;
    }
    if (m_heads.isEmpty())
        return;
    const QList<Want> wants = plan();
    bool same = true;
    for (const Want &want : wants) {
        const auto found = std::find_if(m_heads.cbegin(), m_heads.cend(),
                                        [&want](const Head &head) { return head.name == want.name; });
        if (found == m_heads.cend())
            continue;
        if (!(want == Want{found->name, found->enabled, found->x, found->y, found->scale}))
            same = false;
    }
    if (same) {
        m_refused.clear();
        return;
    }
    // What could not be done is not asked for again until something changes.
    if (wants == m_refused)
        return;
    m_applied = wants;
    if (m_apply) {
        m_waiting = true;
        m_apply(wants);
    }
}

// The window manager tells what the screens are now right after, which is when
// they are looked at again. Something chosen meanwhile is done a moment later.
void Screens::applyDone(bool ok)
{
    m_waiting = false;
    if (ok) {
        m_refused.clear();
        setProblem({});
    } else {
        m_refused = m_applied;
        setProblem(QStringLiteral("The screens could not be set up this way."));
    }
    if (m_again) {
        m_again = false;
        QTimer::singleShot(500, this, &Screens::update);
    }
}

void Screens::setProblem(const QString &problem)
{
    if (problem == m_problem)
        return;
    m_problem = problem;
    emit problemChanged();
}
