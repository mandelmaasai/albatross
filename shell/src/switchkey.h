#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// Alt+Tab, also while another program, such as Firefox, is in front. The window
// manager takes the keys itself and runs /usr/libexec/albatross/switch
// (distro/package/rc.xml), which writes a small file that this watches: only that
// these two keys were pressed, nothing else of what is typed.
//
// The tests give their own file with ALBATROSS_SWITCH_FILE.
class SwitchKey : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit SwitchKey(QObject *parent = nullptr);

signals:
    void pressed();

private:
    void changed();

    QString m_file;
    QFileSystemWatcher m_watcher;
};
