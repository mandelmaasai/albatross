#include "profiles.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QUuid>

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
}

QVariantList Profiles::list() const
{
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

QString Profiles::currentId() const { return qEnvironmentVariable("ALBATROSS_PROFILE"); }

QString Profiles::currentName() const
{
    QJsonArray profiles;
    read(&profiles);
    const int at = indexOf(profiles, currentId());
    return at < 0 ? QString() : profiles[at].toObject()[u"name"].toString();
}

bool Profiles::owner() const
{
    QJsonArray profiles;
    read(&profiles);
    return !currentId().isEmpty() && indexOf(profiles, currentId()) == 0;
}

bool Profiles::ownWebData() const
{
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
    qputenv("HOME", QFile::encodeName(baseHome()));
    qunsetenv("ALBATROSS_BASE_HOME");
    qunsetenv("ALBATROSS_PROFILE");
}
