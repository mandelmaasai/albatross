#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// The time zone and the clock of the computer, which are the same for every
// profile (Settings, Regional settings). They are asked of systemd through timedatectl,
// which a polkit rule (distro/package/network.rules) lets a profile at the
// computer use, except a restricted one. "Set the time by itself" is
// systemd-timesyncd, which asks Debian's time servers (docs/privacy.md).
//
// Without timedatectl, as on the Mac, the time zone is only shown. The tests put
// a program of their own in its place with ALBATROSS_TIMEDATECTL.
class TimeZones : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The zone can be changed and the clock set here.
    Q_PROPERTY(bool available READ available NOTIFY changed)
    // Such as "Europe/Stockholm".
    Q_PROPERTY(QString zone READ zone NOTIFY changed)
    // The clock is set by itself over the internet.
    Q_PROPERTY(bool automatic READ automatic NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    // What went wrong the last time, for the user, or "".
    Q_PROPERTY(QString problem READ problem NOTIFY changed)

public:
    explicit TimeZones(QObject *parent = nullptr);

    bool available() const;
    QString zone() const { return m_zone; }
    bool automatic() const { return m_automatic; }
    bool busy() const { return !m_queue.isEmpty() || m_running; }
    QString problem() const { return m_problem; }

    // Reads the zone and whether the clock sets itself anew.
    Q_INVOKABLE void refresh();

    // The parts of the world to choose among, each { key, name }.
    Q_INVOKABLE static QVariantList regions();
    // The part of the world a zone is listed under, or "".
    Q_INVOKABLE static QString regionOf(const QString &zone);
    // The zones in a part of the world, each { zone, city, country }, by country
    // and then city.
    Q_INVOKABLE static QVariantList places(const QString &region);
    // "Stockholm, Sweden", or the zone itself when it is not one of the places.
    Q_INVOKABLE static QString placeName(const QString &zone);
    // The two letters of the zone's country, such as "SE", or "" (Settings,
    // Regional settings, suggests a keyboard and spell check from it).
    Q_INVOKABLE static QString countryOf(const QString &zone);
    // What the clock shows in that zone now, as "14:32" or "2:32 PM".
    Q_INVOKABLE static QString timeIn(const QString &zone, bool clock24);

    Q_INVOKABLE void setZone(const QString &zone);
    Q_INVOKABLE void setAutomatic(bool on);
    // Stops the clock from setting itself, and sets it to this local time.
    Q_INVOKABLE void setTime(int year, int month, int day, int hour, int minute);

signals:
    void changed();

private:
    QString program() const;
    void enqueue(const QStringList &arguments);
    void next();

    QString m_zone;
    bool m_automatic = true;
    bool m_running = false;
    QString m_problem;
    QList<QStringList> m_queue;
};
