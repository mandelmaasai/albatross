#include "profiles.h"

#include "../system/totp.h"
#include "greetd.h"
#include "keyring.h"
#include "qrcode.h"

#include <QDateTime>

#include <QBuffer>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QUrl>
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

// Profiles made before there were roles have none written: the first is the
// owner.
QString roleOf(const QJsonObject &profile, bool isFirst)
{
    const QString role = profile[u"role"].toString();
    if (!role.isEmpty())
        return role;
    return isFirst ? QStringLiteral("owner") : QStringLiteral("user");
}

bool knownRole(const QString &role)
{
    return role == QLatin1String("owner") || role == QLatin1String("user")
            || role == QLatin1String("restricted");
}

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

// With how Debian's rules judged it, when that is known.
void setPassword(QJsonObject &profile, const QString &password, const QString &quality)
{
    quint32 random[4];
    QRandomGenerator::system()->fillRange(random);
    const QByteArray salt(reinterpret_cast<const char *>(random), sizeof random);
    profile[u"salt"] = QString::fromLatin1(salt.toBase64());
    profile[u"hash"] = QString::fromLatin1(hashOf(password, salt).toBase64());
    if (quality.isEmpty())
        profile.remove(u"quality");
    else
        profile[u"quality"] = quality;
}

bool matches(const QJsonObject &profile, const QString &password)
{
    const QByteArray salt = QByteArray::fromBase64(profile[u"salt"].toString().toLatin1());
    const QByteArray hash = QByteArray::fromBase64(profile[u"hash"].toString().toLatin1());
    return !hash.isEmpty() && hashOf(password, salt) == hash;
}

// Whether a code is right now: from the phone, or one of the reserve codes,
// which is then used up.
bool takeCode(QJsonObject &profile, const QString &code)
{
    if (totp::matches(profile[u"code"].toString().toStdString(), code.toStdString(),
                      QDateTime::currentSecsSinceEpoch())) {
        return true;
    }
    QJsonArray reserve = profile[u"reserve"].toArray();
    const QString typed = QString::fromStdString(totp::digits(code.toStdString()));
    for (int i = 0; i < reserve.size(); ++i) {
        if (reserve.at(i).toString() == typed) {
            reserve.removeAt(i);
            profile[u"reserve"] = reserve;
            return true;
        }
    }
    return false;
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

// Debian's program that judges a password by its rules (libpwquality-tools), or
// nothing where there is none. ALBATROSS_PWSCORE is a stand-in for the tests.
QString pwscoreProgram()
{
    const QString own = qEnvironmentVariable("ALBATROSS_PWSCORE");
    if (!own.isEmpty())
        return own;
    const QString debian = QStringLiteral("/usr/bin/pwscore");
    return Profiles::system() && QFileInfo::exists(debian) ? debian : QString();
}

// Only the two that a password that was let through can have.
QString qualityOf(const QString &word)
{
    return word == QLatin1String("fair") || word == QLatin1String("strong") ? word : QString();
}

// pwscore prints a score from 0 to 100 and ends well, or ends badly with the rule that was
// broken last. Under 50 its manual calls the password moderate, above it fairly strong.
void readScore(QProcess &process, QString *quality, QString *problem)
{
    const QStringList lines = QString::fromUtf8(process.readAll())
                                      .split(u'\n', Qt::SkipEmptyParts);
    const QString last = lines.isEmpty() ? QString() : lines.last().trimmed();
    if (process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0) {
        bool number = false;
        const int score = last.toInt(&number);
        *quality = !number ? QString() : score < 50 ? QStringLiteral("fair") : QStringLiteral("strong");
        problem->clear();
        return;
    }
    *quality = QStringLiteral("weak");
    *problem = last.isEmpty() ? QStringLiteral("The password is too weak.")
                              : last.endsWith(u'.') ? last : last + u'.';
}

QString tooMany()
{
    return QStringLiteral("There are already %1 profiles, which is the most.").arg(Profiles::mostProfiles);
}

// Where the avatars are kept. On a computer with the system's users the login screen, which is
// nobody's, has to read them, so they lie where the program that runs as administrator puts them.
QString avatarFolder()
{
    const QString own = qEnvironmentVariable("ALBATROSS_AVATARS");
    if (!own.isEmpty())
        return own;
    return Profiles::system() ? QStringLiteral("/var/lib/albatross/avatars")
                              : baseHome() + QLatin1String("/.config/albatross/avatars");
}

QString avatarFile(const QString &id) { return avatarFolder() + u'/' + id + QLatin1String(".png"); }

bool validGlyph(const QString &glyph)
{
    static const QRegularExpression pattern(QStringLiteral("^[a-z]{1,16}$"));
    return pattern.match(glyph).hasMatch();
}

bool validTint(const QString &tint)
{
    static const QRegularExpression pattern(QStringLiteral("^#[0-9a-fA-F]{6}$"));
    return pattern.match(tint).hasMatch();
}

QVariantMap avatarOf(const QString &id, const QString &kind, const QString &glyph, const QString &tint)
{
    if (kind == QLatin1String("icon") && validGlyph(glyph) && validTint(tint)) {
        return {{QStringLiteral("kind"), kind}, {QStringLiteral("glyph"), glyph},
                {QStringLiteral("tint"), tint}};
    }
    const QFileInfo file(avatarFile(id));
    if (kind == QLatin1String("image") && file.isFile()) {
        // A new picture has the same name, so the time says that it is another.
        return {{QStringLiteral("kind"), kind},
                {QStringLiteral("image"), QUrl::fromLocalFile(file.filePath()).toString() + u'?'
                                                  + QString::number(file.lastModified().toMSecsSinceEpoch())}};
    }
    return {};
}

// A picture from a file as a round PNG that is small, whatever it was. Empty if it cannot be read.
QByteArray roundPicture(const QString &path)
{
    constexpr int size = 160;
    const QFileInfo info(path);
    if (!info.isFile() || info.size() > 30 * 1024 * 1024)
        return {};
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QImage loaded = reader.read();
    if (loaded.isNull())
        return {};
    // The middle of it, as a square.
    const int side = qMin(loaded.width(), loaded.height());
    const QImage square = loaded.copy((loaded.width() - side) / 2, (loaded.height() - side) / 2, side, side)
                                  .scaled(size, size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QImage round(size, size, QImage::Format_ARGB32_Premultiplied);
    round.fill(Qt::transparent);
    QPainter painter(&round);
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath circle;
    circle.addEllipse(0, 0, size, size);
    painter.setClipPath(circle);
    painter.drawImage(0, 0, square);
    painter.end();
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    round.save(&buffer, "PNG");
    return png;
}

struct Answer
{
    bool ok = false;
    QString text;
};

// Runs the program that knows the system's users. What needs an administrator
// goes through sudo, which lets only this through. The tests name a program of
// their own, which is run as it is.
Answer ask(const QString &command, const QStringList &lines = {}, bool asAdministrator = false,
           const QByteArray &rest = {})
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
    // What comes after the lines, as it is.
    if (!rest.isEmpty())
        process.write(rest);
    process.closeWriteChannel();
    if (!process.waitForFinished(30000) || process.exitStatus() != QProcess::NormalExit)
        return {};
    return {process.exitCode() == 0, QString::fromUtf8(process.readAllStandardOutput())};
}
}

bool Profiles::system() { return qEnvironmentVariableIntValue("ALBATROSS_SYSTEM") == 1; }

QString Profiles::userToJudge(const QString &who) const
{
    if (!system() || who.isEmpty())
        return {};
    for (const QVariant &profile : users()) {
        if (profile.toMap().value(QStringLiteral("id")).toString() == who)
            return who;
    }
    return userFor(who);
}

Profiles::Judgement Profiles::judge(const QString &password, const QString &who) const
{
    if (password.size() < shortestPassword)
        return {QStringLiteral("weak"), tooShort()};
    const QString program = pwscoreProgram();
    if (program.isEmpty())
        return {};
    QProcess process;
    process.setProcessChannelMode(QProcess::MergedChannels);
    const QString user = userToJudge(who);
    process.start(program, user.isEmpty() ? QStringList() : QStringList{user});
    if (!process.waitForStarted())
        return {};
    process.write(password.toUtf8() + '\n');
    process.closeWriteChannel();
    if (!process.waitForFinished(5000)) {
        process.kill();
        process.waitForFinished();
        return {};
    }
    Judgement judgement;
    readScore(process, &judgement.quality, &judgement.problem);
    return judgement;
}

QString Profiles::check(const QString &password, const QString &who)
{
    return judge(password, who).problem;
}

void Profiles::rate(const QString &password, const QString &who)
{
    if (m_rating) {
        m_rating->disconnect(this);
        m_rating->kill();
        m_rating->deleteLater();
        m_rating = nullptr;
    }
    const QString program = pwscoreProgram();
    if (password.size() < shortestPassword || program.isEmpty()) {
        const Judgement judgement = judge(password, who);
        emit rated(password, judgement.quality, judgement.problem);
        return;
    }
    auto *process = new QProcess(this);
    m_rating = process;
    process->setProcessChannelMode(QProcess::MergedChannels);
    connect(process, &QProcess::finished, this, [this, process, password] {
        QString quality, problem;
        readScore(*process, &quality, &problem);
        if (m_rating == process)
            m_rating = nullptr;
        process->deleteLater();
        emit rated(password, quality, problem);
    });
    connect(process, &QProcess::errorOccurred, this, [this, process, password](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        if (m_rating == process)
            m_rating = nullptr;
        process->deleteLater();
        emit rated(password, {}, {});
    });
    const QString user = userToJudge(who);
    process->start(program, user.isEmpty() ? QStringList() : QStringList{user});
    process->write(password.toUtf8() + '\n');
    process->closeWriteChannel();
}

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
        // The user, the name, and what the avatar is: "icon" or "image", with the picture and the colour.
        const QStringList parts = line.split(u'\t');
        if (parts.size() >= 2 && !parts.at(0).isEmpty()) {
            QString role = parts.value(5);
            if (!knownRole(role))
                role = m_users.isEmpty() ? QStringLiteral("owner") : QStringLiteral("user");
            QString encryption = parts.value(7);
            if (encryption != QLatin1String("on") && encryption != QLatin1String("pending"))
                encryption.clear();
            m_users.append(QVariantMap{{QStringLiteral("id"), parts.at(0)},
                                       {QStringLiteral("name"), parts.at(1)},
                                       {QStringLiteral("encryption"), encryption},
                                       {QStringLiteral("owner"), role == QLatin1String("owner")},
                                       {QStringLiteral("role"), role},
                                       {QStringLiteral("code"),
                                        parts.value(6) == QLatin1String("code")},
                                       {QStringLiteral("quality"), qualityOf(parts.value(8))},
                                       {QStringLiteral("avatar"),
                                        avatarOf(parts.at(0), parts.value(2), parts.value(3), parts.value(4))}});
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
        const QJsonObject avatar = profile[u"avatar"].toObject();
        const QString role = roleOf(profile, result.isEmpty());
        result.append(QVariantMap{{QStringLiteral("id"), profile[u"id"].toString()},
                                  {QStringLiteral("name"), profile[u"name"].toString()},
                                  {QStringLiteral("encryption"), profile[u"encryption"].toString()},
                                  {QStringLiteral("owner"), role == QLatin1String("owner")},
                                  {QStringLiteral("role"), role},
                                  {QStringLiteral("code"), !profile[u"code"].toString().isEmpty()},
                                  {QStringLiteral("quality"), qualityOf(profile[u"quality"].toString())},
                                  {QStringLiteral("avatar"),
                                   avatarOf(profile[u"id"].toString(), avatar[u"kind"].toString(),
                                            avatar[u"glyph"].toString(), avatar[u"tint"].toString())}});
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

QVariantMap Profiles::currentAvatar() const
{
    const QString id = currentId();
    const QVariantList all = list();
    for (const QVariant &profile : all) {
        if (profile.toMap().value(QStringLiteral("id")).toString() == id)
            return profile.toMap().value(QStringLiteral("avatar")).toMap();
    }
    return {};
}

QString Profiles::role() const
{
    const QString id = currentId();
    // With the system's users, not knowing who it is must not give any rights.
    if (id.isEmpty())
        return system() ? QStringLiteral("restricted") : QStringLiteral("owner");
    const QVariantList all = list();
    for (const QVariant &profile : all) {
        if (profile.toMap().value(QStringLiteral("id")).toString() == id)
            return profile.toMap().value(QStringLiteral("role")).toString();
    }
    return QStringLiteral("restricted");
}

bool Profiles::code() const
{
    const QString id = currentId();
    const QVariantList all = list();
    for (const QVariant &profile : all) {
        if (profile.toMap().value(QStringLiteral("id")).toString() == id)
            return profile.toMap().value(QStringLiteral("code")).toBool();
    }
    return false;
}

bool Profiles::first() const
{
    const QVariantList all = list();
    return !all.isEmpty()
            && all.first().toMap().value(QStringLiteral("id")).toString() == currentId();
}

bool Profiles::ownWebData() const
{
    // The system's users have each their own data.
    if (system())
        return true;
    // The first has the program's own name, as before there were profiles.
    return currentId().isEmpty() || first()
            || QFileInfo(QCoreApplication::arguments().value(0)).fileName() == linkName(currentId());
}

QString Profiles::programFor(const QString &program)
{
    const Profiles profiles;
    const QString id = profiles.currentId();
    if (id.isEmpty() || profiles.first() || homeOf(id).isEmpty())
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

QString Profiles::create(const QString &name, const QString &password, const QString &ownerPassword,
                         const QString &role, bool encrypt)
{
    if (!role.isEmpty() && !knownRole(role))
        return QStringLiteral("That role cannot be chosen yet.");
    if (system()) {
        const QString wanted = name.simplified();
        if (wanted.isEmpty())
            return QStringLiteral("Give the profile a name.");
        if (wanted.size() > 40)
            return QStringLiteral("The name is too long.");
        if (wanted.contains(u':') || wanted.contains(u','))
            return QStringLiteral("The name cannot contain : or ,");
        const QVariantList all = users();
        if (all.size() >= mostProfiles)
            return tooMany();
        for (const QVariant &profile : all) {
            if (profile.toMap().value(QStringLiteral("name")).toString()
                        .compare(wanted, Qt::CaseInsensitive) == 0) {
                return QStringLiteral("There is already a profile with that name.");
            }
        }
        if (password.size() < shortestPassword)
            return tooShort();
        const Answer answer = ask(QStringLiteral("create"),
                                  {userFor(wanted), wanted, password, ownerPassword,
                                   role.isEmpty() ? QStringLiteral("user") : role,
                                   encrypt ? QStringLiteral("encrypt") : QString()},
                                  true);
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
    if (profiles.size() >= mostProfiles)
        return tooMany();
    for (const QJsonValue &value : std::as_const(profiles)) {
        if (value.toObject()[u"name"].toString().compare(wanted, Qt::CaseInsensitive) == 0)
            return QStringLiteral("There is already a profile with that name.");
    }
    const Judgement judgement = judge(password, wanted);
    if (!judgement.problem.isEmpty())
        return judgement.problem;
    if (!profiles.isEmpty()) {
        // The owner who is logged in; with nobody logged in, the first one.
        int at = indexOf(profiles, currentId());
        for (int i = 0; at < 0 && i < profiles.size(); ++i) {
            if (roleOf(profiles[i].toObject(), i == 0) == QLatin1String("owner"))
                at = i;
        }
        if (at < 0 || roleOf(profiles[at].toObject(), at == 0) != QLatin1String("owner"))
            return QStringLiteral("Only an owner of the computer can do that.");
        if (!matches(profiles[at].toObject(), ownerPassword)) {
            return QStringLiteral("That is not the password of %1.")
                    .arg(profiles[at].toObject()[u"name"].toString());
        }
    }

    QJsonObject profile{{QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
                        {QStringLiteral("name"), wanted},
                        {QStringLiteral("role"), profiles.isEmpty() ? QStringLiteral("owner")
                                                 : role.isEmpty()   ? QStringLiteral("user")
                                                                    : role}};
    if (encrypt)
        profile[u"encryption"] = QStringLiteral("pending");
    setPassword(profile, password, judgement.quality);
    profiles.append(profile);
    if (!write(profiles))
        return QStringLiteral("The profile could not be saved.");
    emit changed();
    return {};
}

QString Profiles::askForOther(const QString &command, const QStringList &lines,
                              const QString &otherwise)
{
    const Answer answer = ask(command, lines, true);
    m_read = false;
    emit changed();
    if (answer.ok)
        return {};
    const QString problem = answer.text.trimmed();
    return problem.isEmpty() ? otherwise : problem;
}

namespace {
// The place in the list of the one an owner wants to change in the stand-in, or
// -1 with what is wrong.
int otherProfile(const QJsonArray &profiles, const QString &asking, const QString &id,
                 const QString &password, QString *problem)
{
    const int own = indexOf(profiles, asking);
    const int at = indexOf(profiles, id);
    if (own < 0 || roleOf(profiles[own].toObject(), own == 0) != QLatin1String("owner"))
        *problem = QStringLiteral("Only an owner of the computer can do that.");
    else if (!matches(profiles[own].toObject(), password))
        *problem = QStringLiteral("Wrong password.");
    else if (id == asking)
        *problem = QStringLiteral("You cannot do that to your own profile.");
    else if (at < 0)
        *problem = QStringLiteral("There is no such profile.");
    else
        return at;
    return -1;
}
}

QString Profiles::setRole(const QString &id, const QString &role, const QString &password)
{
    const QString failed = QStringLiteral("That could not be changed.");
    if (!knownRole(role))
        return failed;
    if (system())
        return askForOther(QStringLiteral("role"), {id, role, password}, failed);
    QJsonArray profiles;
    if (!read(&profiles))
        return QStringLiteral("The list of profiles cannot be read.");
    QString problem;
    const int at = otherProfile(profiles, currentId(), id, password, &problem);
    if (at < 0)
        return problem;
    QJsonObject profile = profiles[at].toObject();
    profile[u"role"] = role;
    profiles[at] = profile;
    if (!write(profiles))
        return failed;
    emit changed();
    return {};
}

QString Profiles::remove(const QString &id, const QString &password)
{
    const QString failed = QStringLiteral("The profile could not be removed.");
    if (system())
        return askForOther(QStringLiteral("remove"), {id, password}, failed);
    QJsonArray profiles;
    if (!read(&profiles))
        return QStringLiteral("The list of profiles cannot be read.");
    QString problem;
    const int at = otherProfile(profiles, currentId(), id, password, &problem);
    if (at < 0)
        return problem;
    // The first one's folder is the computer's own home, with more in it than
    // what is Albatross's.
    if (at == 0)
        return QStringLiteral("The first profile cannot be removed here.");
    const QString home = homeOf(id);
    profiles.removeAt(at);
    if (!write(profiles))
        return failed;
    QFile::remove(avatarFile(id));
    // Only a folder made for a profile, named after it.
    if (!QUuid::fromString(id).isNull() && home.endsWith(u'/' + id))
        QDir(home).removeRecursively();
    emit changed();
    return {};
}

QString Profiles::resetPassword(const QString &id, const QString &newPassword,
                                const QString &password)
{
    const QString failed = QStringLiteral("The password could not be saved.");
    if (newPassword.size() < shortestPassword)
        return tooShort();
    if (system())
        return askForOther(QStringLiteral("reset"), {id, newPassword, password}, failed);
    const Judgement judgement = judge(newPassword, id);
    if (!judgement.problem.isEmpty())
        return judgement.problem;
    QJsonArray profiles;
    if (!read(&profiles))
        return QStringLiteral("The list of profiles cannot be read.");
    QString problem;
    const int at = otherProfile(profiles, currentId(), id, password, &problem);
    if (at < 0)
        return problem;
    QJsonObject profile = profiles[at].toObject();
    if (profile[u"encryption"].toString() == QLatin1String("on")) {
        // As the system's users: the files are gone. Only a folder made for a profile.
        const QString home = homeOf(id);
        if (at > 0 && !QUuid::fromString(id).isNull() && home.endsWith(u'/' + id)) {
            QDir(home).removeRecursively();
            QDir().mkpath(home);
        }
        profile[u"encryption"] = QStringLiteral("pending");
    }
    setPassword(profile, newPassword, judgement.quality);
    profiles[at] = profile;
    if (!write(profiles))
        return failed;
    emit changed();
    return {};
}

QString Profiles::setEncryption(const QString &id, bool on, const QString &password)
{
    const QString failed = QStringLiteral("That could not be changed.");
    if (system())
        return askForOther(QStringLiteral("encrypt"), {id, on ? QStringLiteral("on") : QStringLiteral("off"),
                                                       password},
                           failed);
    QJsonArray profiles;
    if (!read(&profiles))
        return QStringLiteral("The list of profiles cannot be read.");
    const int own = indexOf(profiles, currentId());
    const int at = indexOf(profiles, id);
    if (own < 0)
        return QStringLiteral("No profile is logged in.");
    if (at < 0)
        return QStringLiteral("There is no such profile.");
    if (at != own && roleOf(profiles[own].toObject(), own == 0) != QLatin1String("owner"))
        return QStringLiteral("Only an owner of the computer can do that.");
    if (!matches(profiles[own].toObject(), password))
        return QStringLiteral("Wrong password.");
    QJsonObject profile = profiles[at].toObject();
    const QString now = profile[u"encryption"].toString();
    if (on && now.isEmpty())
        profile[u"encryption"] = QStringLiteral("pending");
    else if (!on && now == QLatin1String("on"))
        return QStringLiteral("Encryption cannot be turned off.");
    else if (!on)
        profile.remove(u"encryption");
    profiles[at] = profile;
    if (!write(profiles))
        return failed;
    emit changed();
    return {};
}

QString Profiles::changePassword(const QString &password, const QString &newPassword)
{
    if (system()) {
        if (newPassword.size() < shortestPassword)
            return tooShort();
        const Answer answer = ask(QStringLiteral("password"), {password, newPassword}, true);
        if (answer.ok) {
            // The passwords that apps saved are locked with the old one: they follow,
            // or the keyring would ask for the old password at the next sign-in.
            Keyring::follow(password, newPassword);
            // How strong the new one is, in the list.
            m_read = false;
            emit changed();
            return {};
        }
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
    const Judgement judgement = judge(newPassword, currentId());
    if (!judgement.problem.isEmpty())
        return judgement.problem;
    setPassword(profile, newPassword, judgement.quality);
    profiles[at] = profile;
    if (!write(profiles))
        return QStringLiteral("The password could not be saved.");
    emit changed();
    return {};
}

QString Profiles::unlock(const QString &password)
{
    const QString wrong = QStringLiteral("Wrong password.");
    if (password.isEmpty())
        return wrong;
    if (system()) {
        const Answer answer = ask(QStringLiteral("unlock"), {password}, true);
        if (answer.ok)
            return {};
        const QString problem = answer.text.trimmed();
        return problem.isEmpty() ? QStringLiteral("The password could not be checked.") : problem;
    }
    QJsonArray profiles;
    read(&profiles);
    const int at = indexOf(profiles, currentId());
    return at >= 0 && matches(profiles[at].toObject(), password) ? QString() : wrong;
}

QString Profiles::keepAvatar(const QString &kind, const QString &glyph, const QString &tint,
                             const QByteArray &picture)
{
    const QString id = currentId();
    if (id.isEmpty())
        return QStringLiteral("No profile is logged in.");
    if (system()) {
        QStringList lines{kind};
        if (kind == QLatin1String("icon"))
            lines << glyph << tint;
        const Answer answer = ask(QStringLiteral("avatar"), lines, true, picture);
        if (!answer.ok) {
            const QString problem = answer.text.trimmed();
            return problem.isEmpty() ? QStringLiteral("The picture could not be saved.") : problem;
        }
        m_read = false;
        emit changed();
        return {};
    }
    QJsonArray profiles;
    if (!read(&profiles))
        return QStringLiteral("The list of profiles cannot be read.");
    const int at = indexOf(profiles, id);
    if (at < 0)
        return QStringLiteral("No profile is logged in.");
    QJsonObject profile = profiles[at].toObject();
    if (kind == QLatin1String("image")) {
        QDir().mkpath(avatarFolder());
        QSaveFile file(avatarFile(id));
        if (!file.open(QIODevice::WriteOnly) || file.write(picture) != picture.size() || !file.commit())
            return QStringLiteral("The picture could not be saved.");
        profile[u"avatar"] = QJsonObject{{QStringLiteral("kind"), kind}};
    } else if (kind == QLatin1String("icon")) {
        QFile::remove(avatarFile(id));
        profile[u"avatar"] = QJsonObject{{QStringLiteral("kind"), kind}, {QStringLiteral("glyph"), glyph},
                                         {QStringLiteral("tint"), tint}};
    } else {
        QFile::remove(avatarFile(id));
        profile.remove(u"avatar");
    }
    profiles[at] = profile;
    if (!write(profiles))
        return QStringLiteral("The picture could not be saved.");
    emit changed();
    return {};
}

QString Profiles::setAvatar(const QString &glyph, const QString &tint)
{
    if (!validGlyph(glyph) || !validTint(tint))
        return QStringLiteral("That picture cannot be used.");
    return keepAvatar(QStringLiteral("icon"), glyph, tint, {});
}

QString Profiles::setAvatarPicture(const QString &path)
{
    const QByteArray picture = roundPicture(path);
    if (picture.isEmpty())
        return QStringLiteral("That picture cannot be read.");
    return keepAvatar(QStringLiteral("image"), {}, {}, picture);
}

QString Profiles::removeAvatar()
{
    return keepAvatar(QStringLiteral("none"), {}, {}, {});
}

QVariantMap Profiles::startCode(const QString &password)
{
    const auto wrong = [](const QString &problem) {
        return QVariantMap{{QStringLiteral("problem"), problem}};
    };
    const QString failed = QStringLiteral("The phone code could not be turned on.");
    QString secret;
    // The name the phone shows: a user name, which is short and without accents.
    QString account;
    if (system()) {
        const Answer answer = ask(QStringLiteral("code-start"), {password}, true);
        if (!answer.ok)
            return wrong(answer.text.trimmed().isEmpty() ? failed : answer.text.trimmed());
        secret = answer.text.trimmed();
        account = currentId();
    } else {
        QJsonArray profiles;
        read(&profiles);
        const int at = indexOf(profiles, currentId());
        if (at < 0)
            return wrong(QStringLiteral("No profile is logged in."));
        if (!matches(profiles[at].toObject(), password))
            return wrong(QStringLiteral("Wrong password."));
        if (!profiles[at].toObject()[u"code"].toString().isEmpty())
            return wrong(QStringLiteral("The phone code is already on."));
        std::vector<std::uint8_t> bytes(totp::secretBytes);
        for (std::uint8_t &byte : bytes)
            byte = static_cast<std::uint8_t>(QRandomGenerator::system()->bounded(256));
        secret = QString::fromStdString(totp::toBase32(bytes));
        account = userFor(currentName());
    }

    const QString address = QStringLiteral("otpauth://totp/Albatross:%1?secret=%2&issuer=Albatross")
                                    .arg(account, secret);
    QStringList picture;
    for (const std::string &row : qr::make(address.toStdString()))
        picture << QString::fromStdString(row);
    QStringList key;
    for (int i = 0; i < secret.size(); i += 4)
        key << secret.mid(i, 4);
    return {{QStringLiteral("problem"), QString()},
            {QStringLiteral("secret"), secret},
            {QStringLiteral("key"), key.join(u' ')},
            {QStringLiteral("picture"), picture}};
}

QVariantMap Profiles::turnCodeOn(const QString &password, const QString &secret,
                                 const QString &code)
{
    const auto wrong = [](const QString &problem) {
        return QVariantMap{{QStringLiteral("problem"), problem}};
    };
    const QString failed = QStringLiteral("The phone code could not be turned on.");
    const QString notRight = QStringLiteral(
            "That code is not right. Check that the clocks of the phone and the computer are right.");
    QStringList reserve;
    if (system()) {
        const Answer answer = ask(QStringLiteral("code-on"), {password, secret, code}, true);
        if (!answer.ok)
            return wrong(answer.text.trimmed().isEmpty() ? failed : answer.text.trimmed());
        reserve = answer.text.split(u'\n', Qt::SkipEmptyParts);
        m_read = false;
    } else {
        QJsonArray profiles;
        read(&profiles);
        const int at = indexOf(profiles, currentId());
        if (at < 0)
            return wrong(QStringLiteral("No profile is logged in."));
        QJsonObject profile = profiles[at].toObject();
        if (!matches(profile, password))
            return wrong(QStringLiteral("Wrong password."));
        if (!profile[u"code"].toString().isEmpty())
            return wrong(QStringLiteral("The phone code is already on."));
        if (!totp::matches(secret.toStdString(), code.toStdString(),
                           QDateTime::currentSecsSinceEpoch())) {
            return wrong(notRight);
        }
        for (int i = 0; i < totp::reserveCodes; ++i) {
            reserve << QString::number(QRandomGenerator::system()->bounded(10000000u, 100000000u));
        }
        profile[u"code"] = secret;
        profile[u"reserve"] = QJsonArray::fromStringList(reserve);
        profiles[at] = profile;
        if (!write(profiles))
            return wrong(failed);
    }
    emit changed();
    return {{QStringLiteral("problem"), QString()}, {QStringLiteral("reserve"), reserve}};
}

QString Profiles::turnCodeOff(const QString &password, const QString &code)
{
    const QString failed = QStringLiteral("The phone code could not be turned off.");
    if (code.trimmed().isEmpty())
        return QStringLiteral("Enter the code from your phone.");
    if (system())
        return askForOther(QStringLiteral("code-off"), {password, code}, failed);
    QJsonArray profiles;
    read(&profiles);
    const int at = indexOf(profiles, currentId());
    if (at < 0)
        return QStringLiteral("No profile is logged in.");
    QJsonObject profile = profiles[at].toObject();
    if (!matches(profile, password))
        return QStringLiteral("Wrong password.");
    if (profile[u"code"].toString().isEmpty())
        return QStringLiteral("The phone code is not on.");
    if (!takeCode(profile, code))
        return QStringLiteral("That code is not right.");
    profile.remove(u"code");
    profile.remove(u"reserve");
    profiles[at] = profile;
    if (!write(profiles))
        return failed;
    emit changed();
    return {};
}

namespace {
const QStringList sessionCommand{QStringLiteral("/usr/libexec/albatross/session")};
}

bool Profiles::checkPassword(const QString &id, const QString &password)
{
    cancelLogIn();
    m_problem.clear();
    if (system()) {
        m_problem = m_session.start(qEnvironmentVariable("GREETD_SOCK"), id, password,
                                    sessionCommand);
        m_codeAsked = m_session.asksCode();
    } else {
        QJsonArray profiles;
        read(&profiles);
        const int at = indexOf(profiles, id);
        if (at < 0 || !matches(profiles[at].toObject(), password))
            m_problem = QStringLiteral("Wrong password.");
        else
            m_codeAsked = !profiles[at].toObject()[u"code"].toString().isEmpty();
    }
    const bool right = m_problem.isEmpty();
    if (right)
        m_passed = id;
    emit changed();
    // Without a code, this was all there was to it.
    if (right && !m_codeAsked && !system())
        return logIn(id, password);
    return right;
}

void Profiles::cancelLogIn()
{
    m_session.cancel();
    m_passed.clear();
    m_codeAsked = false;
}

bool Profiles::logIn(const QString &id, const QString &password, const QString &code)
{
    m_problem.clear();
    if (system()) {
        // Between the two steps greetd is waiting for the code. After a wrong one
        // it starts over, with the password again.
        const bool passed = m_passed == id;
        if (!passed || !m_session.asksCode()) {
            m_problem = m_session.start(qEnvironmentVariable("GREETD_SOCK"), id, password,
                                        sessionCommand);
            // The password was right a moment ago: PAM has had too many codes,
            // and takes three in half a minute.
            if (passed && m_problem == QLatin1String("Wrong password."))
                m_problem = QStringLiteral("Too many tries. Wait half a minute and try again.");
        }
        if (m_problem.isEmpty() && m_session.asksCode())
            m_problem = m_session.giveCode(code, sessionCommand);
        emit changed();
        return m_problem.isEmpty();
    }
    QJsonArray profiles;
    read(&profiles);
    const int at = indexOf(profiles, id);
    if (at < 0 || !matches(profiles[at].toObject(), password))
        return false;
    QJsonObject profile = profiles[at].toObject();
    // As the system's users are encrypted at sign-in; here nothing is, it is only
    // shown.
    if (profile[u"encryption"].toString() == QLatin1String("pending")) {
        profile[u"encryption"] = QStringLiteral("on");
        profiles[at] = profile;
        write(profiles);
    }
    if (!profile[u"code"].toString().isEmpty()) {
        if (code.trimmed().isEmpty())
            m_problem = QStringLiteral("Enter the code from your phone.");
        else if (!takeCode(profile, code))
            m_problem = QStringLiteral("That code is not right.");
        if (!m_problem.isEmpty()) {
            emit changed();
            return false;
        }
        // A reserve code that was used is gone.
        profiles[at] = profile;
        if (!write(profiles))
            return false;
    }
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
