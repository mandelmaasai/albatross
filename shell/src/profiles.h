#pragma once

#include <QJsonArray>
#include <QObject>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

// The people who use this computer. A profile has a name, a password and a home
// folder of its own, where all that Albatross keeps for it lies: documents,
// settings, accounts and chats. Albatross runs with HOME set to that folder.
//
// This is a stand-in for the prototype, so that the screens can be tried out. It
// keeps others from opening a profile in Albatross, but not from reading its
// files. On Linux the profiles are to be the system's users (docs/decisions.md).
class Profiles : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // All of them, as {id, name, owner}. The owner is first.
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)
    // The one that is logged in; empty when nobody is.
    Q_PROPERTY(QString currentId READ currentId CONSTANT)
    Q_PROPERTY(QString currentName READ currentName NOTIFY changed)
    // Whether the one logged in is the first profile.
    Q_PROPERTY(bool owner READ owner NOTIFY changed)
    // Whether what web pages store on the Mac is kept apart from the others'.
    Q_PROPERTY(bool ownWebData READ ownWebData NOTIFY changed)

public:
    // What Albatross ends with to be started again, after logging in or out.
    static constexpr int restart = 10;
    static constexpr int shortestPassword = 4;

    using QObject::QObject;

    QVariantList list() const;
    QString currentId() const;
    QString currentName() const;
    bool owner() const;
    bool ownWebData() const;

    // Adds a profile. When there are others, the owner's password is needed.
    // Gives what is wrong, or nothing.
    Q_INVOKABLE QString create(const QString &name, const QString &password,
                               const QString &ownerPassword = {});
    // For the one logged in. Gives what is wrong, or nothing.
    Q_INVOKABLE QString changePassword(const QString &password, const QString &newPassword);
    // Sets up the environment for the profile. Albatross is then to be started
    // again with Qt.exit(10). False if the password is wrong.
    Q_INVOKABLE bool logIn(const QString &id, const QString &password);
    // Back to nobody. Albatross is then to be started again.
    Q_INVOKABLE void logOut();

    static QString homeOf(const QString &id);
    // What the program is to be started as for the one logged in. The Mac keeps
    // the logins and other data of web pages under the name of the program, so
    // every profile but the first has a name of its own: a link beside the
    // program. Gives the program itself for the first one and for nobody, and
    // if the link cannot be made.
    static QString programFor(const QString &program);

signals:
    void changed();
};
