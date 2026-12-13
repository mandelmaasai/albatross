#include "profiles.h"

#include "greetd.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPasswordDigestor>
#include <QProcess>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QUuid>

#include <grp.h>
#include <pwd.h>

namespace {
// Slows down guessing; about a tenth of a second on an old computer.
constexpr int rounds = 200000;

// The home folder that Albatross was first started in. The list of profiles is
// kept there, and the first profile has it as its own.
QString baseHome()
{
    const QString kept = qEnvironmentVariable("ALBATROSS_BASE_HOME");
    return kept.isEmpty() ? QDir::homePath() : kept;
}

QString registry() { return baseHome() + QLatin1String("/.config/albatross/profiles.json"); }

// False if the list is there but cannot be read, which must not be taken for
// there being no profiles.
bool read(QJsonArray *profiles)
{
    QFile file(registry());
    if (!file.exists())
        return true;
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray())
        return false;
    *profiles = document.array();
    return true;
}

bool write(const QJsonArray &profiles)
{
    QDir().mkpath(baseHome() + QLatin1String("/.config/albatross"));
    QSaveFile file(registry());
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    file.write(QJsonDocument(profiles).toJson());
    return file.commit();
}

QByteArray hashOf(const QString &password, const QByteArray &salt)
{
    return QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256, password.toUtf8(), salt,
                                              rounds, 32);
}

void setPassword(QJsonObject &profile, const QString &password)
{
    quint32 random[4];
    QRandomGenerator::system()->fillRange(random);
    const QByteArray salt(reinterpret_cast<const char *>(random), sizeof random);
    profile[u"salt"] = QString::fromLatin1(salt.toBase64());
    profile[u"hash"] = QString::fromLatin1(hashOf(password, salt).toBase64());
}

bool matches(const QJsonObject &profile, const QString &password)
{
    const QByteArray salt = QByteArray::fromBase64(profile[u"salt"].toString().toLatin1());
    const QByteArray hash = QByteArray::fromBase64(profile[u"hash"].toString().toLatin1());
    return !hash.isEmpty() && hashOf(password, salt) == hash;
}

int indexOf(const QJsonArray &profiles, const QString &id)
{
    for (int i = 0; i < profiles.size(); ++i) {
        if (profiles[i].toObject()[u"id"].toString() == id)
            return i;
    }
    return -1;
}

QString linkName(const QString &id) { return QLatin1String("albatross-") + id.left(8); }

QString tooShort()
{
    return QStringLiteral("The password needs at least %1 characters.").arg(Profiles::shortestPassword);
}

struct Answer
{
    bool ok = false;
    QString text;
};

// Runs the program that knows the system's users. What needs an administrator
// goes through sudo, which lets only this through. The tests name a program of
// their own, which is run as it is.
Answer ask(const QString &command, const QStringList &lines = {}, bool asAdministrator = false)
{
    for (const QString &line : lines) {
        if (line.contains(u'\n'))
            return {false, QStringLiteral("A line break cannot be used.")};
    }
    const QString own = qEnvironmentVariable("ALBATROSS_HELPER");
    QString program = own.isEmpty() ? QStringLiteral("/usr/libexec/albatross/profiles") : own;
    QStringList arguments{command};
    if (asAdministrator && own.isEmpty()) {
        arguments.prepend(program);
        arguments.prepend(QStringLiteral("-n")); // Never ask for a password here.
        program = QStringLiteral("sudo");
    }
    QProcess process;
    process.start(program, arguments);
    if (!process.waitForStarted())
        return {};
    for (const QString &line : lines)
        process.write(line.toUtf8() + '\n');
    process.closeWriteChannel();
    if (!process.waitForFinished(30000) || process.exitStatus() != QProcess::NormalExit)
        return {};
    return {process.exitCode() == 0, QString::fromUtf8(process.readAllStandardOutput())};
}
}

bool Profiles::system() { return qEnvironmentVariableIntValue("ALBATROSS_SYSTEM") == 1; }

QVariantList Profiles::users() const
{
    if (m_read)
        return m_users;
    const Answer answer = ask(QStringLiteral("list"));
    if (!answer.ok)
        return {};
    m_users.clear();
    const QStringList lines = answer.text.split(u'\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const qsizetype tab = line.indexOf(u'\t');
        if (tab > 0) {
            m_users.append(QVariantMap{{QStringLiteral("id"), line.left(tab)},
                                       {QStringLiteral("name"), line.mid(tab + 1)},
                                       {QStringLiteral("owner"), m_users.isEmpty()}});
        }
    }
    m_read = true;
    return m_users;
}

QString Profiles::userFor(const QString &name)
{
    // Without accents, so that "Åsa" becomes "asa".
    const QString decomposed = name.simplified().toLower().normalized(QString::NormalizationForm_D);
    QString base;
    for (const QChar c : decomposed) {
        if ((c >= u'a' && c <= u'z') || (c >= u'0' && c <= u'9'))
            base += c;
        else if (c == u' ' || c == u'-' || c == u'_')
            base += u'-';
    }
    if (base.isEmpty() || base.at(0) < u'a' || base.at(0) > u'z')
        base.prepend(QLatin1String("user"));
    base.truncate(24);
    QString user = base;
    // Not the name of anybody or any group that the system already has.
    for (int number = 2; getpwnam(user.toLatin1().constData())
                         || getgrnam(user.toLatin1().constData()); ++number) {
        user = base + QString::number(number);
    }
    return user;
}

QVariantList Profiles::list() const
{
    if (system())
        return users();
    QJsonArray profiles;
    read(&profiles);
    QVariantList result;
    for (const QJsonValue &value : std::as_const(profiles)) {
        const QJsonObject profile = value.toObject();
        result.append(QVariantMap{{QStringLiteral("id"), profile[u"id"].toString()},
                                  {QStringLiteral("name"), profile[u"name"].toString()},
                                  {QStringLiteral("owner"), result.isEmpty()}});
    }
    return result;
}

QString Profiles::currentId() const
{
    if (!system())
        return qEnvironmentVariable("ALBATROSS_PROFILE");
    // The login screen runs as a user that is no profile.
    const QString user = qEnvironmentVariable("USER");
    const QVariantList all = users();
    for (const QVariant &profile : all) {
        if (profile.toMap().value(QStringLiteral("id")).toString() == user)
            return user;
    }
    return {};
}

QString Profiles::currentName() const
{
    if (system()) {
        const QString id = currentId();
        const QVariantList all = users();
        for (const QVariant &profile : all) {
            if (profile.toMap().value(QStringLiteral("id")).toString() == id)
                return profile.toMap().value(QStringLiteral("name")).toString();
        }
        return {};
    }
    QJsonArray profiles;
    read(&profiles);
    const int at = indexOf(profiles, currentId());
    return at < 0 ? QString() : profiles[at].toObject()[u"name"].toString();
}

bool Profiles::owner() const
{
    if (system()) {
        const QVariantList all = users();
        return !all.isEmpty()
                && all.first().toMap().value(QStringLiteral("id")).toString() == currentId();
    }
    QJsonArray profiles;
    read(&profiles);
    return !currentId().isEmpty() && indexOf(profiles, currentId()) == 0;
}

bool Profiles::ownWebData() const
{
    // The system's users have each their own data.
    if (system())
        return true;
    // The first has the program's own name, as before there were profiles.
    return currentId().isEmpty() || owner()
            || QFileInfo(QCoreApplication::arguments().value(0)).fileName() == linkName(currentId());
}

QString Profiles::programFor(const QString &program)
{
    const Profiles profiles;
    const QString id = profiles.currentId();
    if (id.isEmpty() || profiles.owner() || homeOf(id).isEmpty())
        return program;
    const QString real = QFileInfo(program).canonicalFilePath();
    const QString link = QFileInfo(real).dir().filePath(linkName(id));
    if (QFileInfo(link).canonicalFilePath() != real) {
        QFile::remove(link);
        if (!QFile::link(real, link))
            return program;
    }
    return link;
}

QString Profiles::homeOf(const QString &id)
{
    QJsonArray profiles;
    read(&profiles);
    const int at = indexOf(profiles, id);
    if (at < 0)
        return {};
    // The first takes over what was there before there were profiles.
    return at == 0 ? baseHome() : baseHome() + QLatin1String("/.local/share/albatross-profiles/") + id;
}

QString Profiles::create(const QString &name, const QString &password, const QString &ownerPassword)
{
    if (system()) {
        const QString wanted = name.simplified();
        if (wanted.isEmpty())
            return QStringLiteral("Give the profile a name.");
        if (wanted.size() > 40)
            return QStringLiteral("The name is too long.");
        if (wanted.contains(u':') || wanted.contains(u','))
            return QStringLiteral("The name cannot contain : or ,");
        const QVariantList all = users();
        for (const QVariant &profile : all) {
            if (profile.toMap().value(QStringLiteral("name")).toString()
                        .compare(wanted, Qt::CaseInsensitive) == 0) {
                return QStringLiteral("There is already a profile with that name.");
            }
        }
        if (password.size() < shortestPassword)
            return tooShort();
        const Answer answer = ask(QStringLiteral("create"),
                                  {userFor(wanted), wanted, password, ownerPassword}, true);
        if (!answer.ok) {
            const QString problem = answer.text.trimmed();
            return problem.isEmpty() ? QStringLiteral("The profile could not be made.") : problem;
        }
        m_read = false;
        emit changed();
        return {};
    }
    QJsonArray profiles;
    if (!read(&profiles))
        return QStringLiteral("The list of profiles cannot be read.");
    const QString wanted = name.simplified();
    if (wanted.isEmpty())
        return QStringLiteral("Give the profile a name.");
    if (wanted.size() > 40)
        return QStringLiteral("The name is too long.");
    for (const QJsonValue &value : std::as_const(profiles)) {
        if (value.toObject()[u"name"].toString().compare(wanted, Qt::CaseInsensitive) == 0)
            return QStringLiteral("There is already a profile with that name.");
    }
    if (password.size() < shortestPassword)
        return tooShort();
    if (!profiles.isEmpty() && !matches(profiles.first().toObject(), ownerPassword)) {
        return QStringLiteral("That is not the password of %1.")
                .arg(profiles.first().toObject()[u"name"].toString());
    }

    QJsonObject profile{{QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
                        {QStringLiteral("name"), wanted}};
    setPassword(profile, password);
    profiles.append(profile);
    if (!write(profiles))
        return QStringLiteral("The profile could not be saved.");
    emit changed();
    return {};
}

QString Profiles::changePassword(const QString &password, const QString &newPassword)
{
    if (system()) {
        if (newPassword.size() < shortestPassword)
            return tooShort();
        const Answer answer = ask(QStringLiteral("password"), {password, newPassword}, true);
        if (answer.ok)
            return {};
        const QString problem = answer.text.trimmed();
        return problem.isEmpty() ? QStringLiteral("The password could not be saved.") : problem;
    }
    QJsonArray profiles;
    read(&profiles);
    const int at = indexOf(profiles, currentId());
    if (at < 0)
        return QStringLiteral("No profile is logged in.");
    QJsonObject profile = profiles[at].toObject();
    if (!matches(profile, password))
        return QStringLiteral("The present password is wrong.");
    if (newPassword.size() < shortestPassword)
        return tooShort();
    setPassword(profile, newPassword);
    profiles[at] = profile;
    return write(profiles) ? QString() : QStringLiteral("The password could not be saved.");
}

bool Profiles::logIn(const QString &id, const QString &password)
{
    if (system()) {
        m_problem = greetd::startSession(qEnvironmentVariable("GREETD_SOCK"), id, password,
                                         {QStringLiteral("/usr/libexec/albatross/session")});
        emit changed();
        return m_problem.isEmpty();
    }
    QJsonArray profiles;
    read(&profiles);
    const int at = indexOf(profiles, id);
    if (at < 0 || !matches(profiles[at].toObject(), password))
        return false;
    const QString base = baseHome();
    const QString home = homeOf(id);
    if (!QDir().mkpath(home))
        return false;
    if (home != base)
        QFile::setPermissions(home, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    qputenv("ALBATROSS_BASE_HOME", QFile::encodeName(base));
    qputenv("ALBATROSS_PROFILE", id.toLatin1());
    qputenv("HOME", QFile::encodeName(home));
    return true;
}

void Profiles::logOut()
{
    // The system's users are logged out when their session's Albatross ends.
    if (system())
        return;
    qputenv("HOME", QFile::encodeName(baseHome()));
    qunsetenv("ALBATROSS_BASE_HOME");
    qunsetenv("ALBATROSS_PROFILE");
}
