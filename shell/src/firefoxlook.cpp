#include "firefoxlook.h"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>

namespace {

QByteArray wanted()
{
    QFile file(QStringLiteral(":/qt/qml/Albatross/firefox/userChrome.css"));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// Whether the file in a profile can be written: it is not there, or it is ours.
bool ours(const QString &path, const QByteArray &firstLine, bool *same, const QByteArray &content)
{
    QFile file(path);
    if (!file.exists())
        return true;
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QByteArray there = file.readAll();
    *same = there == content;
    return there.startsWith(firstLine);
}

}

QStringList FirefoxLook::profileRoots()
{
    QString config = qEnvironmentVariable("XDG_CONFIG_HOME");
    if (config.isEmpty() || !QDir::isAbsolutePath(config))
        config = QDir::home().filePath(QStringLiteral(".config"));
    return {QDir::home().filePath(QStringLiteral(".mozilla/firefox")),
            QDir(config).filePath(QStringLiteral("mozilla/firefox"))};
}

int FirefoxLook::apply(const QStringList &roots)
{
    const QByteArray content = wanted();
    const QByteArray firstLine = content.left(content.indexOf('\n'));
    if (content.isEmpty() || firstLine.isEmpty())
        return 0;
    int done = 0;
    for (const QString &root : roots) {
        const QString list = QDir(root).filePath(QStringLiteral("profiles.ini"));
        if (!QFile::exists(list))
            continue;
        QSettings profiles(list, QSettings::IniFormat);
        const QStringList groups = profiles.childGroups();
        for (const QString &group : groups) {
            if (!group.startsWith(QLatin1String("Profile")))
                continue;
            const QString path = profiles.value(group + QStringLiteral("/Path")).toString();
            const bool relative = profiles.value(group + QStringLiteral("/IsRelative"), 1).toInt() != 0;
            if (path.isEmpty())
                continue;
            const QDir profile(relative ? QDir(root).filePath(path) : path);
            if (!profile.exists())
                continue;
            const QString target = profile.filePath(QStringLiteral("chrome/userChrome.css"));
            bool same = false;
            if (!ours(target, firstLine, &same, content))
                continue;
            if (!same) {
                if (!profile.mkpath(QStringLiteral("chrome")))
                    continue;
                QFile file(target);
                if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)
                    || file.write(content) != content.size())
                    continue;
            }
            done++;
        }
    }
    return done;
}
