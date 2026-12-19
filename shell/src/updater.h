#pragma once

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class QProcess;

// Looks for a newer version and has it installed, when asked to. The work is
// done by /usr/libexec/albatross/update (distro/package/update); nothing is
// fetched until check() is called. There is one for the whole program, so that
// an installation goes on also if Settings is left.
class Updater : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Only the installed Albatross can be updated.
    Q_PROPERTY(bool available READ available CONSTANT)
    // "", "checking", "current", "found", "installing" or "installed".
    Q_PROPERTY(QString state READ state NOTIFY changed)
    // The newer version that was found, and what is new in it.
    Q_PROPERTY(QString version READ version NOTIFY changed)
    Q_PROPERTY(QStringList notes READ notes NOTIFY changed)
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
    QString problem() const { return m_problem; }
    int percent() const { return m_percent; }

    Q_INVOKABLE void check();
    // With the password of the owner of the computer.
    Q_INVOKABLE void install(const QString &password);

signals:
    void changed();
    void percentChanged();
    // An installation that had begun has ended.
    void finishedInstalling(bool ok);

private:
    void run(const QString &command, const QString &password = {});
    void finished(const QString &command, bool ok, const QString &output);
    void setState(const QString &state);
    void setPercent(int percent);
    void follow(const QByteArray &line);

    QString m_state;
    QString m_version;
    QStringList m_notes;
    QString m_problem;
    QProcess *m_process = nullptr;
    int m_percent = -1;
    bool m_begun = false;
    // What has been written so far, and the line that is not finished.
    QByteArray m_written;
    QByteArray m_line;
};
