#pragma once

#include "greetd.h"

#include <QJsonArray>
#include <QObject>
#include <QProcess>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

// The people who use this computer. A profile has a name, a password and a home
// folder of its own, where all that Albatross keeps for it lies: documents,
// settings, accounts and chats.
//
// Installed on Linux, the profiles are the system's users (ALBATROSS_SYSTEM=1):
// the program system/profiles.cpp makes them, and greetd logs them in.
//
// Otherwise they are a stand-in, so that the screens can be tried out: Albatross
// runs with HOME set to a folder of the profile's. It keeps others from opening
// a profile in Albatross, but not from reading its files.
class Profiles : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // All of them, as {id, name, owner, role, avatar, code, encryption, quality}, the first made
    // first. The role is "owner", "user" or "restricted" (system/profiles.cpp). The avatar
    // is empty, or {kind: "icon", glyph, tint}, or {kind: "image", image: the address of a
    // round picture}. The code is whether one from the phone is asked for at sign-in.
    // The encryption of its folder is "on", "pending" (done at its next sign-in, when
    // the password is there to lock it with) or empty. The quality is how Debian's rules
    // judged the password when it was set: "fair", "strong", or empty when not known
    // (set before, or by other means). With the system's users only an owner sees it.
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)
    // The one that is logged in; empty when nobody is.
    Q_PROPERTY(QString currentId READ currentId CONSTANT)
    Q_PROPERTY(QString currentName READ currentName NOTIFY changed)
    // The avatar of the one logged in, as in list().
    Q_PROPERTY(QVariantMap currentAvatar READ currentAvatar NOTIFY changed)
    // The most profiles there can be, to keep down what each takes of a small disk.
    Q_PROPERTY(int most READ most CONSTANT)
    // What the one logged in may do. With no profiles, everything.
    Q_PROPERTY(QString role READ role NOTIFY changed)
    // Whether the one logged in also gives a code from the phone at sign-in.
    Q_PROPERTY(bool code READ code NOTIFY changed)
    // Whether that is everything, also handling the other profiles.
    Q_PROPERTY(bool owner READ owner NOTIFY changed)
    // Whether what web pages store on the Mac is kept apart from the others'.
    Q_PROPERTY(bool ownWebData READ ownWebData NOTIFY changed)
    // Whether the profiles are the system's users.
    Q_PROPERTY(bool system READ system CONSTANT)
    // What Albatross is to end with after logging in or out.
    Q_PROPERTY(int exitCode READ exitCode CONSTANT)
    // Whether checkPassword() found that the code from the phone is wanted too.
    Q_PROPERTY(bool codeAsked READ codeAsked NOTIFY changed)
    // Why the last logging in did not work.
    Q_PROPERTY(QString problem READ problem NOTIFY changed)

public:
    // What Albatross ends with to be started again, after logging in or out.
    static constexpr int restart = 10;
    static constexpr int shortestPassword = 4;
    static constexpr int mostProfiles = 5;

    using QObject::QObject;

    QVariantList list() const;
    static int most() { return mostProfiles; }
    QString currentId() const;
    QString currentName() const;
    QVariantMap currentAvatar() const;
    QString role() const;
    bool owner() const { return role() == QLatin1String("owner"); }
    bool code() const;
    bool ownWebData() const;
    static bool system();
    // The system's users are logged in and out by ending Albatross; the
    // stand-in starts it again.
    static int exitCode() { return system() ? 0 : restart; }
    QString problem() const { return m_problem; }
    bool codeAsked() const { return m_codeAsked; }

    // Adds a profile, a "user" unless another role is given; the first is always
    // the owner. When there are others, an owner's password is needed. Encrypting
    // is done at its first sign-in. Gives what is wrong, or nothing.
    Q_INVOKABLE QString create(const QString &name, const QString &password,
                               const QString &ownerPassword = {}, const QString &role = {},
                               bool encrypt = false);
    // What an owner does to another profile, with their own password. Each gives
    // what is wrong, or nothing. The role counts the next time it logs in.
    Q_INVOKABLE QString setRole(const QString &id, const QString &role, const QString &password);
    // Takes the profile away, with all that it has.
    Q_INVOKABLE QString remove(const QString &id, const QString &password);
    // A new password for another profile. One that is encrypted loses its files,
    // which are locked with the old password, starts over empty, and is encrypted
    // again at its next sign-in.
    Q_INVOKABLE QString resetPassword(const QString &id, const QString &newPassword,
                                      const QString &password);
    // Encrypts the folder of a profile at its next sign-in, or no longer, if that
    // has not happened yet. For one's own profile, or an owner's for another, with
    // the password of the one asking. Once done it cannot be undone here.
    Q_INVOKABLE QString setEncryption(const QString &id, bool on, const QString &password);
    // Whether a new password passes Debian's rules for passwords (libpwquality, in
    // /etc/security/pwquality.conf), which its program pwscore checks. Albatross makes
    // up no rules of its own: without pwscore only the shortest length counts. The one
    // it is for is the id of a profile, or the name of a new one. Gives what is wrong,
    // or nothing.
    Q_INVOKABLE QString check(const QString &password, const QString &who = {});
    // The same, for the bar under a new password, without waiting: rated() comes.
    Q_INVOKABLE void rate(const QString &password, const QString &who = {});
    // For the one logged in. Gives what is wrong, or nothing.
    Q_INVOKABLE QString changePassword(const QString &password, const QString &newPassword);
    // Whether the password of the one logged in is right, to open the locked
    // screen: gives what is wrong, or nothing. Also for a restricted profile.
    Q_INVOKABLE QString unlock(const QString &password);
    // A picture for the one logged in, shown on the login screen: a picture and a colour
    // from the choice in IconChooser, or a file with a picture, which is made round and
    // small. Each gives what is wrong, or nothing.
    Q_INVOKABLE QString setAvatar(const QString &glyph, const QString &tint);
    Q_INVOKABLE QString setAvatarPicture(const QString &path);
    // Back to the first letter of the name.
    Q_INVOKABLE QString removeAvatar();
    // The code from the phone (system/totp.h), for the one logged in. First
    // startCode(), which asks for the password and gives {problem, secret, key,
    // picture}: the secret, the same in groups of four to type by hand, and the
    // rows of the QR picture that the phone's camera reads.
    Q_INVOKABLE QVariantMap startCode(const QString &password);
    // Turned on only once the phone shows that it has the secret. Gives
    // {problem, reserve}: codes to write down, each of which works once.
    Q_INVOKABLE QVariantMap turnCodeOn(const QString &password, const QString &secret,
                                       const QString &code);
    // With the password and a code, from the phone or a reserve code.
    Q_INVOKABLE QString turnCodeOff(const QString &password, const QString &code);
    // The first of the two steps for one with a code: whether the password is
    // right, or problem is set. If codeAsked, logIn() with the code is next;
    // otherwise this has logged in.
    Q_INVOKABLE bool checkPassword(const QString &id, const QString &password);
    // Gives up between the two steps.
    Q_INVOKABLE void cancelLogIn();
    // Logs in. Albatross is then to end with Qt.exit(exitCode). False if the
    // password or the code is wrong, or with problem set.
    Q_INVOKABLE bool logIn(const QString &id, const QString &password,
                           const QString &code = {});
    // Back to nobody. Albatross is then to end the same way.
    Q_INVOKABLE void logOut();

    static QString homeOf(const QString &id);
    // What the program is to be started as for the one logged in. The Mac keeps
    // the logins and other data of web pages under the name of the program, so
    // every profile but the first has a name of its own: a link beside the
    // program. Gives the program itself for the first one and for nobody, and
    // if the link cannot be made.
    static QString programFor(const QString &program);
    // The system's name for the user behind a profile name, one that is free.
    static QString userFor(const QString &name);

signals:
    void changed();
    // What rate() found: the quality is "weak" with the problem, "fair", "strong", or
    // empty when it cannot be known.
    void rated(const QString &password, const QString &quality, const QString &problem);

private:
    struct Judgement
    {
        QString quality;
        QString problem;
    };
    // pwscore's word on a password, or only the length without it.
    Judgement judge(const QString &password, const QString &who) const;
    // The system's user that pwscore compares the password with, or nothing.
    QString userToJudge(const QString &who) const;
    // The system's users that are profiles, as list() gives them.
    QVariantList users() const;
    // Whether the one logged in is the first profile, which in the stand-in has the
    // folder that was there before there were profiles.
    bool first() const;
    // For setRole and remove with the system's users.
    QString askForOther(const QString &command, const QStringList &lines,
                        const QString &otherwise);
    // Keeps what the avatar of the one logged in is to be: "icon", "image" or "none". The
    // picture is a PNG.
    QString keepAvatar(const QString &kind, const QString &glyph, const QString &tint,
                       const QByteArray &picture);

    // The rating under way, which a newer one replaces.
    QProcess *m_rating = nullptr;
    mutable QVariantList m_users;
    mutable bool m_read = false;
    QString m_problem;
    // Between the two steps of signing in: what greetd is in the middle of, whose
    // password has been accepted, and whether the code is wanted.
    greetd::Session m_session;
    QString m_passed;
    bool m_codeAsked = false;
};
