#pragma once

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class QProcess;

// Looks for a newer version of Albatross and for Debian's updates (Firefox among
// them), and has them installed, when asked to. The work is done by
// /usr/libexec/albatross/update (distro/package/update), through sudo; nothing is
// fetched until check() or checkFirefox() is called. There is one for the whole
// program, so that an installation goes on also if Settings is left.
class Updater : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Only the installed Albatross can be updated.
    Q_PROPERTY(bool available READ available CONSTANT)
    // "", "checking", "current", "found", "installing" or "installed".
    Q_PROPERTY(QString state READ state NOTIFY changed)
    // The newer version of Albatross that was found, if one was, and what is new in it.
    Q_PROPERTY(QString version READ version NOTIFY changed)
    Q_PROPERTY(QStringList notes READ notes NOTIFY changed)
    // How many of Debian's packages have updates.
    Q_PROPERTY(int debian READ debian NOTIFY changed)
    // A newer Firefox among them, as "128.6.0", or "".
    Q_PROPERTY(QString firefox READ firefox NOTIFY changed)
    // A new Linux among them, as "6.12.9", which is only used after a restart.
    Q_PROPERTY(QString linuxVersion READ linuxVersion NOTIFY changed)
    Q_PROPERTY(bool restart READ restart NOTIFY changed)
    // How many of them are neither Firefox nor Linux.
    Q_PROPERTY(int others READ others NOTIFY changed)
    // The password was accepted, and installing has begun.
    Q_PROPERTY(bool begun READ begun NOTIFY changed)
    // What the last installation installed.
    Q_PROPERTY(bool installedAlbatross READ installedAlbatross NOTIFY changed)
    Q_PROPERTY(bool installedDebian READ installedDebian NOTIFY changed)
    // What is being done while installing: "fetch", "albatross", "debian" or "firefox".
    Q_PROPERTY(QString stage READ stage NOTIFY changed)
    // A newer Firefox, looked for when it starts: "", "checking", "found",
    // "installing" or "installed".
    Q_PROPERTY(QString firefoxState READ firefoxState NOTIFY changed)
    // What went wrong the last time.
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    // How far installing has come, or -1 if that is not known.
    Q_PROPERTY(int percent READ percent NOTIFY percentChanged)

public:
    using QObject::QObject;

    bool available() const;
    QString state() const { return m_state; }
    QString version() const { return m_version; }
    QStringList notes() const { return m_notes; }
    int debian() const { return m_debian; }
    QString firefox() const { return m_firefox; }
    QString linuxVersion() const { return m_linux; }
    bool restart() const { return !m_linux.isEmpty(); }
    int others() const { return m_others; }
    bool begun() const { return m_begun; }
    bool installedAlbatross() const { return m_installedAlbatross; }
    bool installedDebian() const { return m_installedDebian; }
    QString stage() const { return m_stage; }
    QString firefoxState() const { return m_firefoxState; }
    QString problem() const { return m_problem; }
    int percent() const { return m_percent; }

    Q_INVOKABLE void check();
    // With the password of the owner of the computer.
    Q_INVOKABLE void install(const QString &password);
    // Whether Debian has a newer Firefox. Quietly: nothing is said if not, or if
    // something else is being done.
    Q_INVOKABLE void checkFirefox();
    // Installs only that, without a password.
    Q_INVOKABLE void installFirefox();

signals:
    void changed();
    void percentChanged();
    // An installation that had begun has ended.
    void finishedInstalling(bool ok);
    // A newer Firefox was found when it started.
    void firefoxFound();
    void firefoxInstalled(bool ok);

private:
    void run(const QString &command, const QString &password = {});
    void finished(const QString &command, bool ok, const QString &output);
    void setState(const QString &state);
    void setPercent(int percent);
    void follow(const QByteArray &line);

    QString m_state;
    QString m_version;
    QStringList m_notes;
    int m_debian = 0;
    QString m_firefox;
    QString m_linux;
    int m_others = 0;
    bool m_installedAlbatross = false;
    bool m_installedDebian = false;
    QString m_stage;
    QString m_firefoxState;
    QString m_problem;
    QProcess *m_process = nullptr;
    int m_percent = -1;
    bool m_begun = false;
    // The share of the whole that the step being done is, in percent. Without
    // being told, fetching Albatross is the first two fifths and installing it
    // the rest.
    int m_from = 0;
    int m_to = 40;
    bool m_parts = false;
    // What has been written so far, and the line that is not finished.
    QByteArray m_written;
    QByteArray m_line;
};
