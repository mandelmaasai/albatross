#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// Tells when the volume has been changed, so that it can be shown. The keys are
// taken care of by the window manager, so that they work also over other
// programs: it runs /usr/libexec/albatross/volume, which writes the new volume
// to a file that is watched here.
class Sound : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Sound(QObject *parent = nullptr);

    // "up", "down" or "mute", for a key that reaches Albatross itself.
    Q_INVOKABLE void change(const QString &direction);

signals:
    // In percent, or -1 if the computer has nothing to play sound with.
    void changed(int level, bool muted);

private:
    void read();

    QString m_file;
    QFileSystemWatcher m_watcher;
};
