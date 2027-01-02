#include "keyring.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QDebug>

namespace {

// A secret as the Secret Service carries it: the session it came through, what the
// session needs to read it (nothing, unencrypted on the profile's own bus), the
// secret, and what kind of text it is.
struct Secret
{
    QDBusObjectPath session;
    QByteArray parameters;
    QByteArray value;
    QString contentType;
};

QDBusArgument &operator<<(QDBusArgument &argument, const Secret &secret)
{
    argument.beginStructure();
    argument << secret.session << secret.parameters << secret.value << secret.contentType;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, Secret &secret)
{
    argument.beginStructure();
    argument >> secret.session >> secret.parameters >> secret.value >> secret.contentType;
    argument.endStructure();
    return argument;
}

const QString service = QStringLiteral("org.freedesktop.secrets");
const QString servicePath = QStringLiteral("/org/freedesktop/secrets");
const QString login = QStringLiteral("/org/freedesktop/secrets/collection/login");
// A few seconds at most: the keyring writes itself anew with the new password.
constexpr int waitMs = 10000;

}

Q_DECLARE_METATYPE(Secret)

namespace Keyring {

bool follow(const QString &present, const QString &next)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return false;
    qDBusRegisterMetaType<Secret>();

    // A session to hand the passwords over in.
    QDBusMessage open = QDBusMessage::createMethodCall(
            service, servicePath, QStringLiteral("org.freedesktop.Secret.Service"),
            QStringLiteral("OpenSession"));
    open << QStringLiteral("plain") << QVariant::fromValue(QDBusVariant(QString()));
    const QDBusMessage opened = bus.call(open, QDBus::Block, waitMs);
    if (opened.type() != QDBusMessage::ReplyMessage || opened.arguments().size() < 2) {
        qInfo() << "Keyring: none to change";
        return false;
    }
    const QDBusObjectPath session = opened.arguments().at(1).value<QDBusObjectPath>();

    const QString type = QStringLiteral("text/plain");
    const Secret original{session, {}, present.toUtf8(), type};
    const Secret master{session, {}, next.toUtf8(), type};
    // GNOME Keyring's own way to change a keyring's password without asking.
    QDBusMessage change = QDBusMessage::createMethodCall(
            service, servicePath,
            QStringLiteral("org.gnome.keyring.InternalUnsupportedGuiltRiddenInterface"),
            QStringLiteral("ChangeWithMasterPassword"));
    change << QVariant::fromValue(QDBusObjectPath(login)) << QVariant::fromValue(original)
           << QVariant::fromValue(master);
    const QDBusMessage changed = bus.call(change, QDBus::Block, waitMs);

    QDBusMessage close = QDBusMessage::createMethodCall(
            service, session.path(), QStringLiteral("org.freedesktop.Secret.Session"),
            QStringLiteral("Close"));
    bus.call(close, QDBus::NoBlock);

    if (changed.type() != QDBusMessage::ReplyMessage) {
        // Never what the passwords were, only that it failed.
        qWarning() << "Keyring: the password of the login keyring was not changed:"
                   << changed.errorName();
        return false;
    }
    return true;
}

}
