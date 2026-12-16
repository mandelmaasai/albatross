#include "mailbox.h"

#include "mime.h"

#include <QDateTime>
#include <QLocale>
#include <QPointer>
#include <QRegularExpression>
#include <QTimer>

namespace {

// How much of the newest mail is listed, and how much of one mail is fetched.
constexpr int listed = 50;
constexpr int largestMail = 2 * 1024 * 1024;
constexpr int silence = 30000;

quint16 testImap = 0;
quint16 testSmtp = 0;

struct Server
{
    QString host;
    quint16 port;
    bool encryptedFromStart;
};

Server imapServer(const QString &provider)
{
    if (testImap)
        return {QStringLiteral("127.0.0.1"), testImap, false};
    return {provider == QLatin1String("gmail") ? QStringLiteral("imap.gmail.com")
                                               : QStringLiteral("outlook.office365.com"),
            993, true};
}

Server smtpServer(const QString &provider)
{
    if (testSmtp)
        return {QStringLiteral("127.0.0.1"), testSmtp, false};
    if (provider == QLatin1String("gmail"))
        return {QStringLiteral("smtp.gmail.com"), 465, true};
    return {QStringLiteral("smtp-mail.outlook.com"), 587, false};
}

QByteArray quoted(const QString &value)
{
    QByteArray result = value.toUtf8();
    result.replace('\\', "\\\\");
    result.replace('"', "\\\"");
    return '"' + result + '"';
}

QByteArray xoauth(const QString &address, const QString &token)
{
    return ("user=" + address + QLatin1String("\x01" "auth=Bearer ") + token
            + QLatin1String("\x01\x01")).toUtf8().toBase64();
}

// "Tue, 3 Mar 2026 09:15:00 +0100 (CET)"
QDateTime mailDate(const QByteArray &value)
{
    QString text = QString::fromLatin1(value);
    text.remove(QRegularExpression(QStringLiteral("\\s*\\([^)]*\\)\\s*$")));
    text.replace(QRegularExpression(QStringLiteral("\\b(GMT|UTC)\\b")), QStringLiteral("+0000"));
    return QDateTime::fromString(text.simplified(), Qt::RFC2822Date).toLocalTime();
}

} // namespace

// A connection to an inbox. It deletes itself when it ends.
class MailBox::Imap : public QObject
{
public:
    // What the server says about one thing: the words, and the longer pieces.
    struct Response
    {
        QByteArray text;
        QList<QByteArray> literals;
    };
    using Reply = std::function<void(const QList<Response> &)>;

    Imap(MailBox *box, const Server &server)
        : QObject(box)
        , m_box(box)
    {
        m_timer.setSingleShot(true);
        m_timer.setInterval(silence);
        connect(&m_timer, &QTimer::timeout, this, [this] { fail(tr("No answer.")); });
        connect(&m_socket, &QSslSocket::readyRead, this, &Imap::readReady);
        connect(&m_socket, &QSslSocket::errorOccurred, this,
                [this] { fail(tr("No connection.")); });
        connect(&m_socket, &QSslSocket::disconnected, this,
                [this] { fail(tr("The connection was lost.")); });
        m_timer.start();
        if (server.encryptedFromStart)
            m_socket.connectToHostEncrypted(server.host, server.port);
        else
            m_socket.connectToHost(server.host, server.port);
    }

    void whenGreeted(std::function<void()> then) { m_greeted = std::move(then); }

    // Sends a command. The reply is only called when the server says it went well.
    void command(const QByteArray &words, const QString &failure, Reply reply)
    {
        m_tag = "a" + QByteArray::number(++m_count);
        m_reply = std::move(reply);
        m_failure = failure;
        m_untagged.clear();
        m_timer.start();
        m_socket.write(m_tag + ' ' + words + "\r\n");
    }

    void finish()
    {
        m_done = true;
        m_timer.stop();
        m_socket.write("z LOGOUT\r\n");
        m_socket.disconnectFromHost();
        m_box->setBusy(false);
        deleteLater();
    }

    void fail(const QString &message)
    {
        if (m_done)
            return;
        m_done = true;
        m_timer.stop();
        m_socket.abort();
        m_box->say(message);
        m_box->setBusy(false);
        deleteLater();
    }

private:
    void readReady()
    {
        m_timer.start();
        m_buffer += m_socket.readAll();
        if (m_buffer.size() > largestMail * 3) {
            fail(tr("The answer was too large."));
            return;
        }
        while (!m_done) {
            if (m_literal >= 0) {
                if (m_buffer.size() < m_literal)
                    return;
                m_current.literals.append(m_buffer.left(m_literal));
                m_buffer.remove(0, m_literal);
                m_literal = -1;
            }
            const qsizetype end = m_buffer.indexOf("\r\n");
            if (end < 0)
                return;
            const QByteArray line = m_buffer.left(end);
            m_buffer.remove(0, end + 2);
            m_current.text += line;
            // "{123}" says that 123 bytes follow as they are.
            const qsizetype open = line.lastIndexOf('{');
            if (line.endsWith('}') && open >= 0) {
                bool ok = false;
                const int length = line.mid(open + 1, line.size() - open - 2).toInt(&ok);
                if (ok && length >= 0 && length <= largestMail * 2) {
                    m_literal = length;
                    continue;
                }
            }
            const Response response = m_current;
            m_current = {};
            handle(response);
        }
    }

    void handle(const Response &response)
    {
        if (response.text.startsWith("* ")) {
            if (m_greeted) {
                const auto greeted = std::move(m_greeted);
                m_greeted = nullptr;
                greeted();
            } else {
                m_untagged.append(response);
            }
        } else if (response.text.startsWith('+')) {
            // Sign-in with a token was turned down; this gets the final answer.
            m_socket.write("\r\n");
        } else if (!m_tag.isEmpty() && response.text.startsWith(m_tag + ' ')) {
            if (!response.text.mid(m_tag.size() + 1).startsWith("OK")) {
                fail(m_failure);
                return;
            }
            const auto reply = std::move(m_reply);
            const auto untagged = m_untagged;
            if (reply)
                reply(untagged);
        }
    }

    MailBox *m_box;
    QSslSocket m_socket;
    QTimer m_timer;
    QByteArray m_buffer;
    QByteArray m_tag;
    Response m_current;
    QList<Response> m_untagged;
    std::function<void()> m_greeted;
    Reply m_reply;
    QString m_failure;
    qsizetype m_literal = -1;
    int m_count = 0;
    bool m_done = false;
};

// Sends one mail. It deletes itself when it ends.
class MailBox::Smtp : public QObject
{
public:
    Smtp(MailBox *box, const Server &server, bool startTls, const QByteArray &signIn,
         const QString &from, const QStringList &to, const QByteArray &message)
        : QObject(box)
        , m_box(box)
        , m_startTls(startTls)
    {
        // What is said, and the code that has to come back.
        m_steps.append({"EHLO albatross", 250});
        if (startTls) {
            m_steps.append({"STARTTLS", 220});
            m_steps.append({"EHLO albatross", 250});
        }
        m_steps.append({signIn, 235});
        m_steps.append({"MAIL FROM:<" + from.toUtf8() + ">", 250});
        for (const QString &address : to)
            m_steps.append({"RCPT TO:<" + address.toUtf8() + ">", 250});
        m_steps.append({"DATA", 354});
        // A line that is only a dot would end the mail too soon.
        QByteArray content = message;
        content.replace("\r\n.", "\r\n..");
        m_steps.append({content + ".", 250});

        m_timer.setSingleShot(true);
        m_timer.setInterval(silence);
        connect(&m_timer, &QTimer::timeout, this, [this] { fail(tr("No answer.")); });
        connect(&m_socket, &QSslSocket::readyRead, this, &Smtp::readReady);
        connect(&m_socket, &QSslSocket::errorOccurred, this,
                [this] { fail(tr("No connection.")); });
        m_timer.start();
        if (server.encryptedFromStart)
            m_socket.connectToHostEncrypted(server.host, server.port);
        else
            m_socket.connectToHost(server.host, server.port);
    }

private:
    void readReady()
    {
        m_timer.start();
        while (!m_done && m_socket.canReadLine()) {
            const QByteArray line = m_socket.readLine(4096);
            if (line.size() < 4 || line.at(3) == '-')
                continue; // More lines of the same answer follow.
            const int code = line.left(3).toInt();
            if (code != m_expected) {
                fail(tr("The mail was not sent."));
                return;
            }
            if (m_last == "STARTTLS") {
                connect(&m_socket, &QSslSocket::encrypted, this, &Smtp::next,
                        Qt::SingleShotConnection);
                m_socket.startClientEncryption();
                return;
            }
            next();
        }
    }

    void next()
    {
        if (m_steps.isEmpty()) {
            m_done = true;
            m_timer.stop();
            m_socket.write("QUIT\r\n");
            m_socket.disconnectFromHost();
            m_box->say(tr("Sent."));
            m_box->setBusy(false);
            emit m_box->sent();
            deleteLater();
            return;
        }
        const auto step = m_steps.takeFirst();
        m_last = step.first;
        m_expected = step.second;
        m_socket.write(step.first + "\r\n");
    }

    void fail(const QString &message)
    {
        if (m_done)
            return;
        m_done = true;
        m_timer.stop();
        m_socket.abort();
        m_box->say(message);
        m_box->setBusy(false);
        deleteLater();
    }

    MailBox *m_box;
    QSslSocket m_socket;
    QTimer m_timer;
    QList<std::pair<QByteArray, int>> m_steps;
    QByteArray m_last;
    int m_expected = 220; // The greeting.
    bool m_startTls;
    bool m_done = false;
};

void MailBox::setTestServer(quint16 imapPort, quint16 smtpPort)
{
    testImap = imapPort;
    testSmtp = smtpPort;
}

MailBox::MailBox(QObject *parent)
    : QObject(parent)
{
}

void MailBox::setProvider(const QString &provider)
{
    if (provider == m_provider || !m_provider.isEmpty())
        return;
    m_provider = provider;
    if (provider == QLatin1String("outlook")) {
        m_auth = new OAuth(provider,
                {OAuth::Way::DeviceCode,
                 QStringLiteral("https://login.microsoftonline.com/common/oauth2/v2.0/devicecode"),
                 QStringLiteral("https://login.microsoftonline.com/common/oauth2/v2.0/token"),
                 QStringLiteral("offline_access openid email "
                                "https://outlook.office.com/IMAP.AccessAsUser.All "
                                "https://outlook.office.com/SMTP.Send")},
                &m_network, this);
        connect(m_auth, &OAuth::waiting, this, [this](const QString &code, const QUrl &page) {
            m_waiting = true;
            m_code = code;
            m_codePage = page;
            say(QString());
            emit stateChanged();
        });
        connect(m_auth, &OAuth::succeeded, this, [this] {
            m_waiting = false;
            say(QString());
            emit stateChanged();
        });
        connect(m_auth, &OAuth::failed, this, [this](const QString &message) {
            m_waiting = false;
            say(message);
            emit stateChanged();
        });
    }
    emit stateChanged();
}

QString MailBox::state() const
{
    if (m_waiting)
        return QStringLiteral("waiting");
    const bool ready = m_auth ? m_auth->signedIn()
                              : !Accounts::load(m_provider).value(QLatin1String("password"))
                                         .toString().isEmpty();
    return ready ? QStringLiteral("ready") : QStringLiteral("signedout");
}

QString MailBox::address() const
{
    return Accounts::load(m_provider).value(QLatin1String("address")).toString();
}

QString MailBox::clientId() const
{
    const QString own = m_auth ? m_auth->clientId() : QString();
    if (!own.isEmpty())
        return own;
    // Outlook and OneDrive can use the same app at Microsoft.
    return m_auth ? Accounts::ownClientId(QStringLiteral("onedrive")) : QString();
}

bool MailBox::registered() const
{
    return m_auth && m_auth->hasRegistered();
}

void MailBox::say(const QString &notice)
{
    if (notice == m_notice)
        return;
    m_notice = notice;
    emit noticeChanged();
}

void MailBox::setBusy(bool busy)
{
    const bool was = m_busy > 0;
    m_busy += busy ? 1 : -1;
    if (was != (m_busy > 0))
        emit busyChanged();
}

void MailBox::signInWithPassword(const QString &address, const QString &password)
{
    const QString who = address.trimmed();
    // Google shows app passwords in groups of four.
    QString word = password;
    word.remove(QLatin1Char(' '));
    if (Mime::addresses(who).size() != 1 || word.isEmpty()
            || word.contains(QRegularExpression(QStringLiteral("[\\r\\n]")))) {
        say(tr("The address and the app password are needed."));
        return;
    }
    say(tr("Signing in..."));
    setBusy(true);
    // Kept only if the server accepts it.
    auto *imap = new Imap(this, imapServer(m_provider));
    imap->whenGreeted([this, imap, who, word] {
        imap->command("LOGIN " + quoted(who) + ' ' + quoted(word),
                      tr("The address or the app password was not accepted."),
                      [this, imap, who, word](const QList<Imap::Response> &) {
            Accounts::save(m_provider, {{QStringLiteral("address"), who},
                                        {QStringLiteral("password"), word}});
            imap->finish();
            say(QString());
            emit stateChanged();
        });
    });
}

void MailBox::signIn(const QString &clientId)
{
    say(QString());
    if (m_auth)
        m_auth->start(clientId, QString());
}

void MailBox::cancelSignIn()
{
    if (m_auth)
        m_auth->cancel();
    m_waiting = false;
    say(QString());
    emit stateChanged();
}

void MailBox::signOut()
{
    if (m_auth)
        m_auth->signOut();
    else
        Accounts::remove(m_provider);
    m_messages.clear();
    m_message.clear();
    say(QString());
    emit messagesChanged();
    emit messageChanged();
    emit stateChanged();
}

void MailBox::secret(std::function<void(const QString &)> done)
{
    if (!m_auth) {
        done(Accounts::load(m_provider).value(QLatin1String("password")).toString());
        return;
    }
    m_auth->token(this, [this, done](const QString &token, const QString &error) {
        if (error.isEmpty()) {
            done(token);
            return;
        }
        say(error);
        setBusy(false);
        emit stateChanged();
    });
}

void MailBox::withInbox(std::function<void(Imap *, qint64, int)> work)
{
    if (state() != QLatin1String("ready"))
        return;
    setBusy(true);
    secret([this, work](const QString &secret) {
        auto *imap = new Imap(this, imapServer(m_provider));
        imap->whenGreeted([this, imap, work, secret] {
            const QByteArray signIn = m_auth
                    ? "AUTHENTICATE XOAUTH2 " + xoauth(address(), secret)
                    : "LOGIN " + quoted(address()) + ' ' + quoted(secret);
            imap->command(signIn, tr("Signing in did not work."),
                          [this, imap, work](const QList<Imap::Response> &) {
                imap->command("SELECT INBOX", tr("The inbox could not be opened."),
                              [imap, work](const QList<Imap::Response> &answers) {
                    static const QRegularExpression exists(QStringLiteral("^\\* (\\d+) EXISTS"));
                    static const QRegularExpression validity(QStringLiteral("UIDVALIDITY (\\d+)"));
                    int count = 0;
                    qint64 version = 0;
                    for (const auto &answer : answers) {
                        const QString text = QString::fromLatin1(answer.text);
                        if (const auto found = exists.match(text); found.hasMatch())
                            count = found.captured(1).toInt();
                        if (const auto found = validity.match(text); found.hasMatch())
                            version = found.captured(1).toLongLong();
                    }
                    work(imap, version, count);
                });
            });
        });
    });
}

void MailBox::refresh()
{
    say(QString());
    withInbox([this](Imap *imap, qint64 validity, int count) { listInbox(imap, validity, count); });
}

void MailBox::listInbox(Imap *imap, qint64 validity, int count)
{
    if (count == 0) {
        m_messages.clear();
        emit messagesChanged();
        imap->finish();
        return;
    }
    const QByteArray range = QByteArray::number(qMax(1, count - listed + 1)) + ':'
                             + QByteArray::number(count);
    imap->command("FETCH " + range
                  + " (UID FLAGS BODY.PEEK[HEADER.FIELDS (FROM SUBJECT DATE)])",
                  tr("The mail could not be listed."),
                  [this, imap, validity](const QList<Imap::Response> &answers) {
        static const QRegularExpression uid(QStringLiteral("\\bUID (\\d+)"));
        static const QRegularExpression flags(QStringLiteral("FLAGS \\(([^)]*)\\)"));
        m_messages.clear();
        for (const auto &answer : answers) {
            const QString text = QString::fromLatin1(answer.text);
            const auto id = uid.match(text);
            if (!id.hasMatch() || answer.literals.isEmpty())
                continue;
            const auto header = Mime::headers(answer.literals.first());
            const QString from = Mime::text(header.value("from"));
            m_messages.prepend(QVariantMap{
                    {QStringLiteral("ref"), QString::number(validity) + QLatin1Char(':')
                                            + id.captured(1)},
                    {QStringLiteral("from"), Mime::senderName(from)},
                    {QStringLiteral("subject"), Mime::text(header.value("subject"))},
                    {QStringLiteral("date"), mailDate(header.value("date"))},
                    {QStringLiteral("unread"), !flags.match(text).captured(1)
                                                        .contains(QLatin1String("\\Seen"))}});
        }
        emit messagesChanged();
        imap->finish();
    });
}

void MailBox::open(const QString &ref)
{
    const qint64 version = ref.section(QLatin1Char(':'), 0, 0).toLongLong();
    bool number = false;
    const qint64 uid = ref.section(QLatin1Char(':'), 1).toLongLong(&number);
    if (!number || uid <= 0)
        return;
    say(QString());
    withInbox([this, ref, version, uid](Imap *imap, qint64 validity, int) {
        const QString gone = tr("That mail is no longer in the inbox.");
        if (validity != version) {
            imap->fail(gone);
            return;
        }
        const QByteArray id = QByteArray::number(uid);
        imap->command("UID FETCH " + id + " (BODY.PEEK[]<0."
                      + QByteArray::number(largestMail) + ">)", gone,
                      [this, imap, ref, id, gone](const QList<Imap::Response> &answers) {
            QByteArray raw;
            for (const auto &answer : answers) {
                if (!answer.literals.isEmpty())
                    raw = answer.literals.first();
            }
            if (raw.isEmpty()) {
                imap->fail(gone);
                return;
            }
            const auto header = Mime::headers(raw);
            const QString from = Mime::text(header.value("from"));
            const QString replyTo = Mime::text(header.value("reply-to"));
            m_message = {
                {QStringLiteral("ref"), ref},
                {QStringLiteral("from"), from},
                {QStringLiteral("to"), Mime::text(header.value("to"))},
                {QStringLiteral("replyTo"), replyTo.isEmpty() ? from : replyTo},
                {QStringLiteral("subject"), Mime::text(header.value("subject"))},
                {QStringLiteral("date"), mailDate(header.value("date"))},
                {QStringLiteral("messageId"), QString::fromUtf8(header.value("message-id"))},
                {QStringLiteral("text"), Mime::body(raw)}};
            emit messageChanged();
            // It has been read.
            imap->command("UID STORE " + id + " +FLAGS.SILENT (\\Seen)", gone,
                          [this, imap, ref](const QList<Imap::Response> &) {
                for (QVariant &entry : m_messages) {
                    QVariantMap message = entry.toMap();
                    if (message.value(QStringLiteral("ref")).toString() == ref) {
                        message.insert(QStringLiteral("unread"), false);
                        entry = message;
                    }
                }
                emit messagesChanged();
                imap->finish();
            });
        });
    });
}

void MailBox::close()
{
    if (m_message.isEmpty())
        return;
    m_message.clear();
    emit messageChanged();
}

void MailBox::send(const QString &to, const QString &subject, const QString &text,
                   const QString &inReplyTo)
{
    if (state() != QLatin1String("ready"))
        return;
    const QStringList recipients = Mime::addresses(to);
    if (recipients.isEmpty()) {
        say(tr("Write an e-mail address to send to."));
        return;
    }
    say(tr("Sending..."));
    setBusy(true);
    secret([this, recipients, subject, text, inReplyTo](const QString &secret) {
        const QString from = address();
        QByteArray signIn = "AUTH XOAUTH2 " + xoauth(from, secret);
        if (!m_auth) {
            QByteArray plain;
            plain += '\0';
            plain += from.toUtf8();
            plain += '\0';
            plain += secret.toUtf8();
            signIn = "AUTH PLAIN " + plain.toBase64();
        }
        const Server server = smtpServer(m_provider);
        new Smtp(this, server, !server.encryptedFromStart && !testSmtp, signIn, from, recipients,
                 Mime::compose(from, recipients, subject, text, inReplyTo));
    });
}
