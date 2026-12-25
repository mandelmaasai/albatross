#include "sound.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

Sound::Sound(QObject *parent) : QObject(parent)
{
    m_file = qEnvironmentVariable("ALBATROSS_VOLUME_FILE");
    if (m_file.isEmpty()) {
        m_file = qEnvironmentVariable("XDG_RUNTIME_DIR", QDir::tempPath())
                + QLatin1String("/albatross-volume");
    }
    // It has to be there to be watched.
    QFile file(m_file);
    if (file.open(QIODevice::WriteOnly | QIODevice::Append))
        file.close();
    m_watcher.addPath(m_file);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &Sound::read);

    connect(&m_tool, &QProcess::finished, this,
            [this] { answered(m_tool.readAllStandardOutput()); });
    connect(&m_tool, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        // Where there is no such program there is no volume to change.
        if (error == QProcess::FailedToStart) {
            m_waiting = false;
            tell(-1, false);
        }
    });
    look();

    m_ask.setInterval(2000);
    m_ask.setSingleShot(true);
    connect(&m_ask, &QTimer::timeout, this, &Sound::ask);
    connect(&m_dump, &QProcess::readyReadStandardOutput, this, [this] {
        m_written += m_dump.readAllStandardOutput();
        for (const QByteArray &array : takeArrays(m_written))
            apply(QJsonDocument::fromJson(array).array());
    });
    connect(&m_dump, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        m_written += m_dump.readAllStandardOutput();
        if (m_listening && status == QProcess::NormalExit && code == 0) {
            for (const QByteArray &array : takeArrays(m_written))
                apply(QJsonDocument::fromJson(array).array());
        }
        m_written.clear();
        // Asked again in a moment: PipeWire may have been started anew.
        if (m_listening)
            m_ask.start();
    });
    connect(&m_dump, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        // Where there is no such program, as on the Mac, nothing is ever playing; it is
        // looked for again in a moment.
        if (error == QProcess::FailedToStart && m_listening)
            m_ask.start();
    });
}

void Sound::setListening(bool listening)
{
    if (listening == m_listening)
        return;
    m_listening = listening;
    if (listening) {
        ask();
    } else {
        m_ask.stop();
        if (m_dump.state() != QProcess::NotRunning)
            m_dump.kill();
        m_objects.clear();
        heard({});
    }
    emit listeningChanged();
}

void Sound::ask()
{
    if (!m_listening || m_dump.state() != QProcess::NotRunning)
        return;
    // It begins with all there is, and then only what changes.
    m_objects.clear();
    m_written.clear();
    const QString own = qEnvironmentVariable("ALBATROSS_PWDUMP");
    m_dump.start(own.isEmpty() ? QStringLiteral("pw-dump") : own, {QStringLiteral("--monitor")});
}

QList<QByteArray> Sound::takeArrays(QByteArray &written)
{
    QList<QByteArray> arrays;
    int depth = 0;
    int start = -1;
    int taken = 0;
    bool quoted = false;
    bool escaped = false;
    for (int at = 0; at < written.size(); ++at) {
        const char c = written.at(at);
        if (quoted) {
            if (escaped)
                escaped = false;
            else if (c == '\\')
                escaped = true;
            else if (c == '"')
                quoted = false;
            continue;
        }
        if (c == '"') {
            quoted = true;
        } else if (c == '[' || c == '{') {
            if (depth++ == 0)
                start = at;
        } else if ((c == ']' || c == '}') && depth > 0) {
            if (--depth == 0 && start >= 0) {
                if (written.at(start) == '[')
                    arrays.append(written.mid(start, at - start + 1));
                taken = at + 1;
                start = -1;
            }
        }
    }
    // What is left begins where the array that is not whole yet begins; nothing is left
    // between the arrays.
    if (depth > 0 && start >= 0)
        taken = start;
    else if (depth == 0 && !quoted)
        taken = written.size();
    written.remove(0, taken);
    return arrays;
}

void Sound::apply(const QJsonArray &objects)
{
    for (const QJsonValue &value : objects) {
        const QJsonObject object = value.toObject();
        const int id = object.value(QLatin1String("id")).toInt(-1);
        if (id < 0)
            continue;
        if (object.value(QLatin1String("info")).isNull()) {
            m_objects.remove(id);
            continue;
        }
        // What is told again replaces what was, part by part.
        QJsonObject kept = m_objects.value(id);
        for (auto part = object.begin(); part != object.end(); ++part) {
            if (part.key() == QLatin1String("info") && kept.value(QLatin1String("info")).isObject()) {
                QJsonObject info = kept.value(QLatin1String("info")).toObject();
                const QJsonObject told = part.value().toObject();
                for (auto field = told.begin(); field != told.end(); ++field)
                    info.insert(field.key(), field.value());
                kept.insert(QLatin1String("info"), info);
            } else {
                kept.insert(part.key(), part.value());
            }
        }
        m_objects.insert(id, kept);
    }
    QJsonArray all;
    for (const QJsonObject &object : std::as_const(m_objects))
        all.append(object);
    heard(playingIn(all));
}

void Sound::heard(const QStringList &playing)
{
    if (playing == m_playing)
        return;
    m_playing = playing;
    emit playingChanged();
}

QStringList Sound::playingIn(const QByteArray &dump)
{
    return playingIn(QJsonDocument::fromJson(dump).array());
}

QStringList Sound::playingIn(const QJsonArray &objects)
{
    // A stream says which client it belongs to, and the client which program it is.
    QHash<int, QJsonObject> clients;
    for (const QJsonValue &value : objects) {
        const QJsonObject object = value.toObject();
        if (object.value(QLatin1String("type")).toString() == QLatin1String("PipeWire:Interface:Client"))
            clients.insert(object.value(QLatin1String("id")).toInt(),
                           object.value(QLatin1String("info")).toObject()
                                   .value(QLatin1String("props")).toObject());
    }
    QStringList playing;
    for (const QJsonValue &value : objects) {
        const QJsonObject info = value.toObject().value(QLatin1String("info")).toObject();
        const QJsonObject props = info.value(QLatin1String("props")).toObject();
        // Paused, it is there but not running.
        if (props.value(QLatin1String("media.class")).toString() != QLatin1String("Stream/Output/Audio")
                || info.value(QLatin1String("state")).toString() != QLatin1String("running"))
            continue;
        const QJsonObject client = clients.value(props.value(QLatin1String("client.id")).toInt(-1));
        for (const char *key : {"application.process.binary", "application.id", "application.name",
                                "application.icon_name", "pipewire.access.portal.app_id"}) {
            for (const QJsonObject &from : {props, client}) {
                const QString name = from.value(QLatin1String(key)).toString().toLower();
                if (!name.isEmpty() && !playing.contains(name))
                    playing.append(name);
            }
        }
    }
    playing.sort();
    return playing;
}

QString Sound::program()
{
    const QString own = qEnvironmentVariable("ALBATROSS_VOLUME");
    return own.isEmpty() ? QStringLiteral("/usr/libexec/albatross/volume") : own;
}

void Sound::change(const QString &direction)
{
    QProcess::startDetached(program(), {direction});
}

void Sound::look()
{
    if (m_tool.state() == QProcess::NotRunning)
        m_tool.start(program(), {QStringLiteral("show")});
}

void Sound::set(int level, bool muted)
{
    if (m_level < 0)
        return;
    // Shown at once, so that it follows the finger.
    tell(qBound(0, level, 100), muted);
    if (m_tool.state() == QProcess::NotRunning)
        send();
    else
        m_waiting = true;
}

void Sound::louder()
{
    set(m_level + 5, false);
}

void Sound::quieter()
{
    set(m_level - 5, m_muted);
}

void Sound::toggle()
{
    if (silent())
        set(m_level > 0 ? m_level : 20, false);
    else
        set(m_level, true);
}

void Sound::send()
{
    m_waiting = false;
    m_tool.start(program(), {QStringLiteral("set"), QString::number(m_level),
                             m_muted ? QStringLiteral("off") : QStringLiteral("on")});
}

void Sound::answered(const QByteArray &answer)
{
    if (m_waiting) {
        send();
        return;
    }
    const QList<QByteArray> parts = answer.trimmed().split(' ');
    bool read = false;
    const int level = parts.value(0).toInt(&read);
    tell(read ? level : -1, read && parts.value(1) == "1");
    if (m_level >= 0)
        m_tries = 0;
    else if (m_tries-- > 0)
        QTimer::singleShot(2000, this, &Sound::look);
}

void Sound::tell(int level, bool muted)
{
    if (level == m_level && muted == m_muted)
        return;
    m_level = level;
    m_muted = muted;
    emit volumeChanged();
}

void Sound::read()
{
    // Watched anew, also if it was put there as a new file.
    if (!m_watcher.files().contains(m_file))
        m_watcher.addPath(m_file);
    QFile file(m_file);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QList<QByteArray> parts = file.readAll().trimmed().split(' ');
    bool read = false;
    const int level = parts.value(0).toInt(&read);
    // Empty while it is being written.
    if (!read)
        return;
    const bool muted = parts.value(1) == "1";
    // One that is being set just now wins.
    if (!m_waiting)
        tell(level, muted);
    emit changed(level, muted);
}
