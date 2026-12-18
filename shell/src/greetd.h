#pragma once

#include <QString>
#include <QStringList>

#include <memory>

class QLocalSocket;

// greetd checks the password and starts the session of the one who logs in. The
// login screen talks to it through the socket named in GREETD_SOCK.
namespace greetd {

// One logging in: first the password, and then, for those who have turned it on,
// the code from the phone, which PAM asks for only when the password is right.
class Session
{
public:
    Session();
    ~Session(); // Gives up what is under way.

    // Gives what is wrong, or nothing. Then asksCode() tells whether the code is
    // wanted; if not, the user is logged in and the command is to be run as them
    // once the login screen has ended.
    QString start(const QString &socket, const QString &user, const QString &password,
                  const QStringList &command);
    bool asksCode() const { return m_asking; }
    // Only when asksCode(). Gives what is wrong, or nothing. A wrong code ends it,
    // and it is started again.
    QString giveCode(const QString &code, const QStringList &command);
    void cancel();

private:
    QString proceed(const QString &password, const QStringList &command);
    QString giveUp(const QString &problem);

    std::unique_ptr<QLocalSocket> m_socket;
    bool m_asking = false;
    // How many questions have been answered.
    int m_answered = 0;
};

// Both at once. Gives what is wrong, or nothing.
QString startSession(const QString &socket, const QString &user, const QString &password,
                     const QString &code, const QStringList &command);

}
