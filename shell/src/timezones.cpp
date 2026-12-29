#include "timezones.h"

#include <QDateTime>
#include <QLocale>
#include <QProcess>
#include <QSet>
#include <QStandardPaths>
#include <QTimeZone>

#include <algorithm>
#include <ctime>

namespace {

struct Region
{
    const char *key;
    const char *name;
};

// In the order they are shown. Antarctica and the zones without a place, such
// as Etc/GMT+3, are left out.
const Region regionList[] = {
    {"Europe", "Europe"},
    {"Africa", "Africa"},
    {"America", "America"},
    {"Asia", "Asia"},
    {"Pacific", "Australia and the Pacific"},
    {"Islands", "Islands"},
};

// Islands in the Atlantic that people count as Europe.
const char *const europeanIslands[] = {
    "Atlantic/Reykjavik", "Atlantic/Faroe", "Atlantic/Canary", "Atlantic/Madeira",
    "Atlantic/Azores", "Arctic/Longyearbyen",
};

struct Place
{
    QString zone;
    QString city;
    QString country;
    QString region;
    QString flag;
};

// The flag of a country, written as two letters of its code that a colour emoji
// font draws as the flag. Empty for a code that is not two letters.
QString flagOf(QLocale::Territory territory)
{
    const QString code = QLocale::territoryToCode(territory);
    if (code.size() != 2)
        return {};
    QString flag;
    for (const QChar letter : code) {
        const char32_t symbol = 0x1F1E6 + (letter.toUpper().unicode() - u'A');
        flag += QString::fromUcs4(&symbol, 1);
    }
    return flag;
}

// Every zone that has a place, read once.
const QList<Place> &allPlaces()
{
    static const QList<Place> places = [] {
        QList<Place> found;
        QSet<QString> seen;
        const QList<QByteArray> ids = QTimeZone::availableTimeZoneIds();
        for (const QByteArray &id : ids) {
            const QString zone = QString::fromUtf8(id);
            const QString region = TimeZones::regionOf(zone);
            if (region.isEmpty())
                continue;
            const QLocale::Territory territory = QTimeZone(id).territory();
            if (territory == QLocale::AnyTerritory)
                continue;
            Place place;
            place.zone = zone;
            place.city = zone.section(u'/', -1).replace(u'_', u' ');
            place.country = QLocale::territoryToString(territory);
            place.region = region;
            place.flag = flagOf(territory);
            // Some systems also list an older name for the same place.
            const QString key = place.country + u'/' + place.city;
            if (seen.contains(key))
                continue;
            seen.insert(key);
            found.append(place);
        }
        std::sort(found.begin(), found.end(), [](const Place &a, const Place &b) {
            const int country = QString::localeAwareCompare(a.country, b.country);
            return country != 0 ? country < 0 : QString::localeAwareCompare(a.city, b.city) < 0;
        });
        return found;
    }();
    return places;
}

}

TimeZones::TimeZones(QObject *parent)
    : QObject(parent)
{
    refresh();
}

QString TimeZones::program() const
{
    const QString own = qEnvironmentVariable("ALBATROSS_TIMEDATECTL");
    if (!own.isEmpty())
        return own;
#ifdef Q_OS_LINUX
    return QStandardPaths::findExecutable(QStringLiteral("timedatectl"));
#else
    return {};
#endif
}

bool TimeZones::available() const
{
    return !program().isEmpty();
}

void TimeZones::refresh()
{
    if (!available()) {
        m_zone = QString::fromUtf8(QTimeZone::systemTimeZoneId());
        m_automatic = true;
        emit changed();
        return;
    }
    if (!m_running && m_queue.isEmpty())
        enqueue({QStringLiteral("show")});
}

QVariantList TimeZones::regions()
{
    QVariantList list;
    for (const Region &region : regionList) {
        list.append(QVariantMap{{QStringLiteral("key"), QString::fromLatin1(region.key)},
                                {QStringLiteral("name"), QString::fromLatin1(region.name)}});
    }
    return list;
}

QString TimeZones::regionOf(const QString &zone)
{
    if (!zone.contains(u'/'))
        return {};
    for (const char *island : europeanIslands) {
        if (zone == QLatin1String(island))
            return QStringLiteral("Europe");
    }
    const QString first = zone.section(u'/', 0, 0);
    if (first == u"Europe" || first == u"Africa" || first == u"America" || first == u"Asia")
        return first;
    if (first == u"Australia" || first == u"Pacific")
        return QStringLiteral("Pacific");
    if (first == u"Atlantic" || first == u"Indian")
        return QStringLiteral("Islands");
    return {};
}

QVariantList TimeZones::places(const QString &region)
{
    QVariantList list;
    for (const Place &place : allPlaces()) {
        if (place.region != region)
            continue;
        list.append(QVariantMap{{QStringLiteral("zone"), place.zone},
                                {QStringLiteral("city"), place.city},
                                {QStringLiteral("country"), place.country},
                                {QStringLiteral("flag"), place.flag}});
    }
    return list;
}

QString TimeZones::placeName(const QString &zone)
{
    for (const Place &place : allPlaces()) {
        if (place.zone == zone)
            return place.city + QStringLiteral(", ") + place.country;
    }
    return QString(zone).replace(u'_', u' ');
}

QString TimeZones::countryOf(const QString &zone)
{
    const QTimeZone timeZone(zone.toUtf8());
    if (!timeZone.isValid() || timeZone.territory() == QLocale::AnyTerritory)
        return {};
    const QString code = QLocale::territoryToCode(timeZone.territory());
    return code.size() == 2 ? code : QString();
}

QString TimeZones::timeIn(const QString &zone, bool clock24)
{
    const QTimeZone timeZone(zone.toUtf8());
    if (!timeZone.isValid())
        return {};
    const QDateTime there = QDateTime::currentDateTimeUtc().toTimeZone(timeZone);
    return QLocale(QLocale::English).toString(there.time(), clock24 ? QStringLiteral("HH:mm")
                                                                    : QStringLiteral("h:mm AP"));
}

void TimeZones::setZone(const QString &zone)
{
    if (!available() || regionOf(zone).isEmpty() || !QTimeZone::isTimeZoneIdAvailable(zone.toUtf8()))
        return;
    m_problem.clear();
    enqueue({QStringLiteral("set-timezone"), zone});
}

void TimeZones::setAutomatic(bool on)
{
    if (!available())
        return;
    m_problem.clear();
    enqueue({QStringLiteral("set-ntp"), on ? QStringLiteral("true") : QStringLiteral("false")});
}

void TimeZones::setTime(int year, int month, int day, int hour, int minute)
{
    const QDateTime when(QDate(year, month, day), QTime(hour, minute));
    if (!available() || !when.isValid())
        return;
    m_problem.clear();
    // The clock cannot be set by hand while it sets itself.
    enqueue({QStringLiteral("set-ntp"), QStringLiteral("false")});
    enqueue({QStringLiteral("set-time"), when.toString(QStringLiteral("yyyy-MM-dd HH:mm:00"))});
}

void TimeZones::enqueue(const QStringList &arguments)
{
    m_queue.append(arguments);
    if (!m_running)
        next();
    emit changed();
}

// One at a time, in order. After the last change, how it now is is read again.
void TimeZones::next()
{
    if (m_queue.isEmpty()) {
        m_running = false;
        emit changed();
        return;
    }
    m_running = true;
    const QStringList arguments = m_queue.takeFirst();
    const bool reading = arguments.constFirst() == u"show";

    auto *process = new QProcess(this);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    // In English whatever the computer speaks, so that it can be read.
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C.UTF-8"));
    process->setProcessEnvironment(environment);

    const auto done = [this, process, reading](bool ok) {
        process->deleteLater();
        if (reading && ok) {
            const QStringList lines = QString::fromUtf8(process->readAllStandardOutput())
                                              .split(u'\n', Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                if (line.startsWith(QLatin1String("Timezone=")))
                    m_zone = line.mid(9).trimmed();
                else if (line.startsWith(QLatin1String("NTP=")))
                    m_automatic = line.mid(4).trimmed() == u"yes";
            }
        } else if (!reading && !ok) {
            m_problem = QStringLiteral("That did not work. Nothing was changed.");
            m_queue.clear();
        }
        if (!reading && m_queue.isEmpty()) {
            // The C library reads the zone anew, so that the time shown follows.
            tzset();
            m_queue.append({QStringLiteral("show")});
        }
        next();
    };
    connect(process, &QProcess::finished, this,
            [done](int code, QProcess::ExitStatus status) {
                done(status == QProcess::NormalExit && code == 0);
            });
    connect(process, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            done(false);
    });
    // Nobody is there to type a password: polkit decides.
    process->start(program(), QStringList{QStringLiteral("--no-ask-password")} + arguments);
}
