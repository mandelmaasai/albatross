#pragma once

#include <QString>
#include <QStringList>

// greetd checks the password and starts the session of the one who logs in. The
// login screen talks to it through the socket named in GREETD_SOCK.
namespace greetd {

// Logs the user in and asks for the command to be run as them once the login
// screen has ended. Gives what is wrong, or nothing.
QString startSession(const QString &socket, const QString &user, const QString &password,
                     const QStringList &command);

}
