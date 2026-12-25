#include "cloudgames.h"
#include "firefoxlook.h"
#include "packages.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QVersionNumber>

namespace {

const char address[] = "https://www.xbox.com/play";

// Written again at each start. The policies of the ordinary browser
// (policies.json) apply here too; these are for this profile only.
const char prefs[] =
        "// Albatross: Cloud games (src/cloudgames.cpp). Written again at each start.\n"
        // Microsoft's page each time, not the tabs that were left, which with the
        // page asked for would be two.
        "user_pref(\"browser.startup.page\", 1);\n"
        "user_pref(\"browser.startup.homepage\", \"https://www.xbox.com/play\");\n"
        "user_pref(\"browser.sessionstore.resume_from_crash\", false);\n"
        "user_pref(\"browser.tabs.warnOnClose\", false);\n"
        // The bars hidden (userChrome.css), also if the policies were to change.
        "user_pref(\"toolkit.legacyUserProfileCustomizations.stylesheets\", true);\n"
        // Small, as in the ordinary browser (firefoxlook.cpp).
        "user_pref(\"browser.cache.disk.smart_size.enabled\", false);\n"
        "user_pref(\"browser.cache.disk.capacity\", 102400);\n"
        // Microsoft's question about cookies is answered by Firefox, with "Reject
        // all", so that nobody has to: only the cookies the page needs, among
        // them signing in, are kept. Firefox's own rules for Microsoft's banner
        // cover only microsoft.com and office.com, so this one is for xbox.com:
        // the banner of wcp-consent.js, whose buttons are Accept all, Reject all
        // and More info, in that order.
        "user_pref(\"cookiebanners.service.mode\", 1);\n"
        "user_pref(\"cookiebanners.bannerClicking.enabled\", true);\n"
        R"(user_pref("cookiebanners.listService.testRules", "[{\"id\": \"albatross-xbox\", )"
        R"(\"domains\": [\"xbox.com\"], \"cookies\": {}, \"click\": {)"
        R"(\"presence\": \"#wcpConsentBannerCtrl\", \"hide\": \"#wcpConsentBannerCtrl\", )"
        R"(\"optOut\": \"#wcpConsentBannerCtrl button + button\"}}]");)" "\n";

// No address bar, no tabs, no bookmarks: only the page, below the strip.
const char chrome[] =
        "/* Albatross: Cloud games (src/cloudgames.cpp). Written again at each start. */\n"
        "#navigator-toolbox, #sidebar-box, #sidebar-main { visibility: collapse !important; }\n";

// Writes the file if it is not already so.
bool write(const QString &path, const QByteArray &content)
{
    QFile file(path);
    if (file.open(QIODevice::ReadOnly) && file.readAll() == content)
        return true;
    file.close();
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate)
            && file.write(content) == content.size();
}

bool copyFolder(const QString &from, const QString &to)
{
    if (!QDir().mkpath(to))
        return false;
    const QDir source(from);
    const QFileInfoList entries = source.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        const QString target = QDir(to).filePath(entry.fileName());
        if (entry.isSymLink())
            continue;
        if (entry.isDir() ? !copyFolder(entry.filePath(), target)
                          : !QFile::copy(entry.filePath(), target))
            return false;
    }
    return true;
}

const char codec[] = "gmp-gmpopenh264";

// The codec is in a profile: a folder for it with a version that has something in it.
bool hasCodec(const QString &profile)
{
    const QDir folder(QDir(profile).filePath(QLatin1String(codec)));
    const QStringList versions = folder.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &version : versions) {
        if (!QDir(folder.filePath(version)).isEmpty())
            return true;
    }
    return false;
}

// The ordinary browser's profile with the newest codec, or "".
QString profileWithCodec()
{
    QString best;
    QVersionNumber newest;
    const QStringList roots = FirefoxLook::profileRoots();
    for (const QString &root : roots) {
        const QStringList profiles = QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &name : profiles) {
            const QString profile = QDir(root).filePath(name);
            if (!hasCodec(profile))
                continue;
            const QStringList versions = QDir(QDir(profile).filePath(QLatin1String(codec)))
                    .entryList(QDir::Dirs | QDir::NoDotAndDotDot);
            for (const QString &version : versions) {
                const QVersionNumber number = QVersionNumber::fromString(version);
                if (best.isEmpty() || number > newest) {
                    best = profile;
                    newest = number;
                }
            }
        }
    }
    return best;
}

// A profile that Firefox has not used yet gets the codec from the ordinary
// browser, if it has fetched it: the folder, and the lines in prefs.js that tell
// Firefox which version it is. Firefox looks after it from there as its own.
void copyCodec(const QString &profile)
{
    const QString from = profileWithCodec();
    if (from.isEmpty())
        return;
    QFile theirs(QDir(from).filePath(QStringLiteral("prefs.js")));
    if (!theirs.open(QIODevice::ReadOnly))
        return;
    QByteArray lines;
    const QList<QByteArray> all = theirs.readAll().split('\n');
    for (const QByteArray &line : all) {
        if (line.startsWith("user_pref(\"media.gmp-gmpopenh264."))
            lines += line + '\n';
    }
    if (lines.isEmpty())
        return;
    if (!copyFolder(QDir(from).filePath(QLatin1String(codec)),
                    QDir(profile).filePath(QLatin1String(codec)))) {
        QDir(QDir(profile).filePath(QLatin1String(codec))).removeRecursively();
        return;
    }
    write(QDir(profile).filePath(QStringLiteral("prefs.js")), lines);
}

}

CloudGames::CloudGames(QObject *parent) : QObject(parent) {}

bool CloudGames::available() const { return !browserProgram().isEmpty(); }

bool CloudGames::signedIn() const { return QFileInfo::exists(folder()); }

QString CloudGames::folder()
{
    return QDir::homePath() + QStringLiteral("/.local/share/albatross/cloud-games");
}

QString CloudGames::start()
{
    // Firefox takes a few seconds to show its window. A second press meanwhile
    // would open the page once more.
    if (m_started.isValid() && m_started.elapsed() < 15000)
        return m_how;
    const QString program = browserProgram();
    if (program.isEmpty())
        return QString();
    const QString profile = folder();
    const bool had = signedIn();
    QDir here(profile);
    if (!here.mkpath(QStringLiteral("chrome")))
        return QString();
    if (!QFileInfo::exists(here.filePath(QStringLiteral("prefs.js"))))
        copyCodec(profile);
    if (!write(here.filePath(QStringLiteral("user.js")), prefs)
            || !write(here.filePath(QStringLiteral("chrome/userChrome.css")), chrome))
        return QString();
    if (!had)
        emit signedInChanged();
    // A name of its own for the window, and for Firefox to find this one by
    // when it is started again: the ordinary browser is not asked to open it.
    if (!QProcess::startDetached(program, {QStringLiteral("--name"), appId(),
                                           QStringLiteral("--profile"), profile,
                                           QString::fromLatin1(address)}))
        return QString();
    m_started.start();
    m_how = hasCodec(profile) ? QStringLiteral("ready") : QStringLiteral("waiting");
    return m_how;
}

void CloudGames::appeared()
{
    m_started.invalidate();
}

void CloudGames::forget()
{
    m_started.invalidate();
    const bool had = signedIn();
    QDir(folder()).removeRecursively();
    if (had)
        emit signedInChanged();
}
