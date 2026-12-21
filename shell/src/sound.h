#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// The volume of the computer: how loud it is, and to change it. The keys are taken
// care of by the window manager, so that they work also over other programs: it
// runs /usr/libexec/albatross/volume, which writes the new volume to a file that
// is watched here. The buttons on the screen run the same program from here.
//
// It also tells which programs are playing sound, which the home screen shows on
// their icons and the strip over a program with buttons for the volume. PipeWire
// is asked (pw-dump), only while that can be seen.
class Sound : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // In percent, or -1 if the computer has nothing to play sound with, or it is
    // not known yet.
    Q_PROPERTY(int level READ level NOTIFY volumeChanged)
    // Turned off, with the level kept for when it is turned on again.
    Q_PROPERTY(bool muted READ muted NOTIFY volumeChanged)
    // Nothing is heard: turned off, or all the way down.
    Q_PROPERTY(bool silent READ silent NOTIFY volumeChanged)
    // Set while it is to be found out what is playing.
    Q_PROPERTY(bool listening READ listening WRITE setListening NOTIFY listeningChanged)
    // What the programs that are playing sound call themselves, in small letters:
    // the names of their program files, their ids and their names.
    Q_PROPERTY(QStringList playing READ playing NOTIFY playingChanged)

public:
    explicit Sound(QObject *parent = nullptr);

    // "up", "down" or "mute", for a key that reaches Albatross itself.
    Q_INVOKABLE void change(const QString &direction);

    int level() const { return m_level; }
    bool muted() const { return m_muted; }
    bool silent() const { return m_muted || m_level == 0; }

    // Asks how loud it is, which another program may have changed.
    Q_INVOKABLE void look();
    // While it is dragged this is called far more often than the volume can be
    // changed: then only the last one counts.
    Q_INVOKABLE void set(int level, bool muted);
    // One step, as with the keys. Louder also turns the sound on.
    Q_INVOKABLE void louder();
    Q_INVOKABLE void quieter();
    // Turns the sound off, or on again.
    Q_INVOKABLE void toggle();

    bool listening() const { return m_ask.isActive(); }
    void setListening(bool listening);
    QStringList playing() const { return m_playing; }

    // Those that are playing, in what pw-dump wrote.
    static QStringList playingIn(const QByteArray &dump);

signals:
    // With the keys, which is shown for a moment.
    void changed(int level, bool muted);
    void volumeChanged();
    void listeningChanged();
    void playingChanged();

private:
    static QString program();
    void send();
    void answered(const QByteArray &answer);
    void tell(int level, bool muted);
    void read();
    void ask();
    void heard(const QStringList &playing);

    int m_level = -1;
    bool m_muted = false;
    QProcess m_tool;
    // The volume was changed again before the program was done.
    bool m_waiting = false;
    // How many more times to ask at the start, when the sound may not be there yet.
    int m_tries = 5;

    QString m_file;
    QFileSystemWatcher m_watcher;
    QTimer m_ask;
    QProcess m_dump;
    QStringList m_playing;
};
