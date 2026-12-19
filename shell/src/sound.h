#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Tells when the volume has been changed, so that it can be shown. The keys are
// taken care of by the window manager, so that they work also over other
// programs: it runs /usr/libexec/albatross/volume, which writes the new volume
// to a file that is watched here.
//
// It also tells which programs are playing sound, which the home screen shows on
// their icons. PipeWire is asked (pw-dump), only while that can be seen.
class Sound : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Set while it is to be found out what is playing.
    Q_PROPERTY(bool listening READ listening WRITE setListening NOTIFY listeningChanged)
    // What the programs that are playing sound call themselves, in small letters:
    // the names of their program files, their ids and their names.
    Q_PROPERTY(QStringList playing READ playing NOTIFY playingChanged)

public:
    explicit Sound(QObject *parent = nullptr);

    // "up", "down" or "mute", for a key that reaches Albatross itself.
    Q_INVOKABLE void change(const QString &direction);

    bool listening() const { return m_ask.isActive(); }
    void setListening(bool listening);
    QStringList playing() const { return m_playing; }

    // Those that are playing, in what pw-dump wrote.
    static QStringList playingIn(const QByteArray &dump);

signals:
    // In percent, or -1 if the computer has nothing to play sound with.
    void changed(int level, bool muted);
    void listeningChanged();
    void playingChanged();

private:
    void read();
    void ask();
    void heard(const QStringList &playing);

    QString m_file;
    QFileSystemWatcher m_watcher;
    QTimer m_ask;
    QProcess m_dump;
    QStringList m_playing;
};
