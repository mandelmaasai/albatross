#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QSet>
#include <QtQml/qqmlregistration.h>

// Tells when earlyoom has ended one of this user's programs to free memory, so that
// a notice can say so instead of a tab or an app just being gone. earlyoom writes a
// small file for each, "<uid> <name>", in /run/albatross-earlyoom
// (distro/package/ended); the folder is watched, which costs nothing while nothing
// happens. ALBATROSS_ENDED names another folder, for the tests.
class Ended : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Ended(QObject *parent = nullptr);

    // Reads the folder for what is new.
    Q_INVOKABLE void look();

signals:
    // The name of the program, as Linux knows it, such as "Web Content" for a tab of Firefox.
    void ended(const QString &name);

private:
    QString m_folder;
    QFileSystemWatcher m_watcher;
    QSet<QString> m_seen;
};
