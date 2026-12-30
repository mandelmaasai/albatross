#include "firefoxlook.h"

#include "spelling.h"

#include <algorithm>

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QSet>
#include <QStandardPaths>

namespace {

QByteArray wanted()
{
    QFile file(QStringLiteral(":/qt/qml/Albatross/firefox/userChrome.css"));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// Whether the file in a profile can be written: it is not there, or it is ours, which
// it is when it begins with one of the first lines.
bool ours(const QString &path, const QList<QByteArray> &firstLines, bool *same, const QByteArray &content)
{
    QFile file(path);
    if (!file.exists())
        return true;
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QByteArray there = file.readAll();
    *same = there == content;
    return std::any_of(firstLines.cbegin(), firstLines.cend(),
                       [&there](const QByteArray &line) { return there.startsWith(line); });
}

// The first line of a user.js of ours, and the one that earlier versions wrote.
const char userFirstLine[] = "// Albatross: written again at each start.";
const char olderUserFirstLine[] =
        "// Albatross: keeps what Firefox has saved of pages small. Written again at each start.";

// What is set in a profile's user.js. Firefox keeps up to a gigabyte of pages and pictures
// it has seen, so that they load again fast. On a computer with little room that is too
// much, and 100 MB is enough for that. The spell check, when Albatross knows its languages:
// Debian's dictionaries, those in use (all at once), or none, which turns it off.
QByteArray userPrefs()
{
    QByteArray prefs = QByteArray(userFirstLine) + "\n"
            "user_pref(\"browser.cache.disk.smart_size.enabled\", false);\n"
            "user_pref(\"browser.cache.disk.capacity\", 102400);\n";
    const Spelling *spelling = Spelling::instance();
    if (!spelling || !spelling->available())
        return prefs;
    static const QRegularExpression plain(QStringLiteral("^[A-Za-z0-9-]+$"));
    QStringList names = spelling->firefoxNames();
    names.removeIf([](const QString &name) { return !plain.match(name).hasMatch(); });
    prefs += "user_pref(\"spellchecker.dictionary_path\", \"/usr/share/hunspell\");\n"
             "user_pref(\"spellchecker.dictionary\", \"" + names.join(u',').toLatin1() + "\");\n"
             "user_pref(\"layout.spellcheckDefault\", " + (names.isEmpty() ? "0" : "1") + ");\n";
    return prefs;
}

// The words in Firefox's own list in a profile, one on each line.
QStringList firefoxWords(const QDir &profile)
{
    QFile file(profile.filePath(QStringLiteral("persdict.dat")));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    QStringList words = QString::fromUtf8(file.readAll()).split(u'\n', Qt::SkipEmptyParts);
    for (QString &word : words)
        word = word.trimmed();
    words.removeAll(QString());
    return words;
}

// Adds the words it lacks to that list. Firefox reads it when it starts.
void giveWords(const QDir &profile, const QStringList &words)
{
    const QStringList there = firefoxWords(profile);
    const QSet<QString> have(there.cbegin(), there.cend());
    QStringList all = there;
    for (const QString &word : words) {
        if (!have.contains(word))
            all.append(word);
    }
    if (all.size() == there.size())
        return;
    QSaveFile file(profile.filePath(QStringLiteral("persdict.dat")));
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(all.join(u'\n').toUtf8() + '\n');
        file.commit();
    }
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
    const QByteArray prefs = userPrefs();
    Spelling *spelling = Spelling::instance();
    QList<QDir> found;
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
            found.append(profile);
            const QString target = profile.filePath(QStringLiteral("chrome/userChrome.css"));
            bool same = false;
            if (!ours(target, {firstLine}, &same, content))
                continue;
            if (!same) {
                if (!profile.mkpath(QStringLiteral("chrome")))
                    continue;
                QFile file(target);
                if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)
                    || file.write(content) != content.size())
                    continue;
            }
            // The limit for the saved pages and the spell check. A user.js of somebody's
            // own is left alone.
            const QString userFile = profile.filePath(QStringLiteral("user.js"));
            bool prefsSame = false;
            if (ours(userFile, {userFirstLine, olderUserFirstLine}, &prefsSame, prefs) && !prefsSame) {
                QFile file(userFile);
                if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
                    file.write(prefs);
            }
            done++;
        }
    }
    // The words one has added, in every profile and in Albatross: those of each come
    // to the others.
    if (spelling) {
        QStringList words = spelling->ownWords();
        for (const QDir &profile : std::as_const(found))
            words += firefoxWords(profile);
        words.removeDuplicates();
        spelling->addWords(words);
        for (const QDir &profile : std::as_const(found))
            giveWords(profile, words);
    }
    return done;
}
