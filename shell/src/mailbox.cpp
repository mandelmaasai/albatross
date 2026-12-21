#include "mailbox.h"

#include "mime.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>
#include <QNetworkReply>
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
    // Encrypted from the start, or after asking for it (STARTTLS). Nothing is said
    // about who one is before that.
    bool encryptedFromStart;
    bool startTls = false;
};

Server imapServer(const QString &provider)
{
    if (testImap)
        return {QStringLiteral("127.0.0.1"), testImap, false};
    if (provider == QLatin1String("icloudmail"))
        return {QStringLiteral("imap.mail.me.com"), 993, true};
    if (provider == QLatin1String("yahoomail"))
        return {QStringLiteral("imap.mail.yahoo.com"), 993, true};
    return {QStringLiteral("imap.gmail.com"), 993, true};
}

Server smtpServer(const QString &provider)
{
    if (testSmtp)
        return {QStringLiteral("127.0.0.1"), testSmtp, false};
    if (provider == QLatin1String("icloudmail"))
        return {QStringLiteral("smtp.mail.me.com"), 587, false, true};
    if (provider == QLatin1String("yahoomail"))
        return {QStringLiteral("smtp.mail.yahoo.com"), 465, true};
    return {QStringLiteral("smtp.gmail.com"), 465, true};
}

// Apple wants only the name before the @ when mail is read, but all of it when it is sent.
QString imapName(const QString &provider, const QString &address)
{
    return provider == QLatin1String("icloudmail") ? address.section(QLatin1Char('@'), 0, 0)
                                                   : address;
}

QByteArray quoted(const QString &value)
{
    QByteArray result = value.toUtf8();
    result.replace('\\', "\\\\");
    result.replace('"', "\\\"");
    return '"' + result + '"';
}

// Somebody in a mail from Graph, as it is written in a mail: Name <address>.
QString person(const QJsonValue &value)
{
    const QJsonObject who = value.toObject().value(QLatin1String("emailAddress")).toObject();
    const QString address = who.value(QLatin1String("address")).toString();
    QString name = who.value(QLatin1String("name")).toString().simplified();
    if (name.isEmpty() || name == address)
        return address;
    // A comma would otherwise look like the start of the next one.
    static const QRegularExpression special(QStringLiteral("[,;:<>@()\\[\\]\"\\\\]"));
    if (name.contains(special))
        name = QLatin1Char('"') + name.remove(QLatin1Char('"')).remove(QLatin1Char('\\'))
                + QLatin1Char('"');
    return name + QLatin1String(" <") + address + QLatin1Char('>');
}

QString people(const QJsonValue &list)
{
    QStringList result;
    for (const QJsonValue &one : list.toArray())
        result.append(person(one));
    return result.join(QLatin1String(", "));
}

QDateTime graphDate(const QJsonObject &mail)
{
    return QDateTime::fromString(mail.value(QLatin1String("receivedDateTime")).toString(),
                                 Qt::ISODate).toLocalTime();
}

QString mailPath(const QString &ref)
{
    return QLatin1String("messages/") + QString::fromLatin1(QUrl::toPercentEncoding(ref));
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
    Smtp(MailBox *box, const Server &server, const QByteArray &signIn,
         const QString &from, const QStringList &to, const QByteArray &message)
        : QObject(box)
        , m_box(box)
    {
        // What is said, and the code that has to come back.
        m_steps.append({"EHLO albatross", 250});
        if (server.startTls) {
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
    prepare();
}

void MailBox::setAccount(const QString &account)
{
    if (account == m_account || !m_account.isEmpty())
        return;
    m_account = account;
    prepare();
}

// Once both the service and the account are known.
void MailBox::prepare()
{
    if (m_provider.isEmpty() || m_account.isEmpty())
        return;
    if (m_provider == QLatin1String("outlook")) {
        m_auth = new OAuth(m_account,
                OAuth::microsoft(QStringLiteral("Mail.ReadWrite Mail.Send")),
                &m_network, this);
        connect(m_auth, &OAuth::waiting, this, [this](const QUrl &page) {
            m_waiting = true;
            m_signInPage = page;
            say(QString());
            emit stateChanged();
        });
        connect(m_auth, &OAuth::backAsked, this, &MailBox::backAsked);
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
    if (m_account.isEmpty())
        return QStringLiteral("signedout");
    const bool ready = m_auth ? m_auth->signedIn()
                              : !Accounts::load(m_account).value(QLatin1String("password"))
                                         .toString().isEmpty();
    return ready ? QStringLiteral("ready") : QStringLiteral("signedout");
}

QString MailBox::address() const
{
    return Accounts::load(m_account).value(QLatin1String("address")).toString();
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
    // Google and Yahoo show app passwords in groups of four.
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
        imap->command("LOGIN " + quoted(imapName(m_provider, who)) + ' ' + quoted(word),
                      tr("The address or the app password was not accepted."),
                      [this, imap, who, word](const QList<Imap::Response> &) {
            Accounts::save(m_account, {{QStringLiteral("address"), who},
                                        {QStringLiteral("password"), word}});
            imap->finish();
            say(QString());
            emit stateChanged();
        });
    });
}

void MailBox::signIn()
{
    say(QString());
    if (!m_auth)
        return;
    m_auth->setHome(m_home);
    m_auth->start(QString(), QString());
}

void MailBox::cancelSignIn()
{
    if (m_auth)
        m_auth->cancel();
    m_waiting = false;
    say(QString());
    emit stateChanged();
}

void MailBox::forget(const QString &account)
{
    Accounts::remove(account);
}

void MailBox::withInbox(std::function<void(Imap *, qint64, int)> work)
{
    if (state() != QLatin1String("ready"))
        return;
    setBusy(true);
    const QString password = Accounts::load(m_account).value(QLatin1String("password")).toString();
    auto *imap = new Imap(this, imapServer(m_provider));
    imap->whenGreeted([this, imap, work, password] {
        imap->command("LOGIN " + quoted(imapName(m_provider, address())) + ' ' + quoted(password),
                      tr("Signing in did not work."),
                      [imap, work](const QList<Imap::Response> &) {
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
}

void MailBox::ask(const QByteArray &verb, const QString &path, const QByteArray &body,
                  const QString &failure, Answer done)
{
    m_auth->token(this, [this, verb, path, body, failure, done](const QString &token,
                                                                const QString &error) {
        if (!error.isEmpty()) {
            emit stateChanged(); // Perhaps signed out.
            done({}, error);
            return;
        }
        QNetworkRequest request = Net::request(
                Net::url(QLatin1String("https://graph.microsoft.com/v1.0/me/") + path), token);
        // An ID that stays when the mail is moved, for On Deck, and text rather than pages.
        request.setRawHeader("Prefer",
                             "IdType=\"ImmutableId\", outlook.body-content-type=\"text\"");
        if (!body.isEmpty())
            // A mail that is sent goes as it is written, the rest is JSON.
            request.setHeader(QNetworkRequest::ContentTypeHeader,
                              body.startsWith('{') ? QStringLiteral("application/json")
                                                   : QStringLiteral("text/plain"));
        Net::send(&m_network, request, verb, body, this,
                  [this, failure, done](int status, const QByteArray &answer, QNetworkReply *reply) {
            if (status == 401)
                m_auth->forgetToken();
            if (status < 200 || status >= 300 || reply->error() != QNetworkReply::NoError)
                done({}, Net::errorText(status, answer, failure));
            else
                done(QJsonDocument::fromJson(answer).object(), QString());
        });
    });
}

void MailBox::listOutlook()
{
    setBusy(true);
    ask("GET", QLatin1String("mailFolders/inbox/messages?$orderby=receivedDateTime%20desc"
                             "&$select=id,from,subject,receivedDateTime,isRead&$top=")
                + QString::number(listed),
        {}, tr("The mail could not be listed."),
        [this](const QJsonObject &answer, const QString &error) {
        setBusy(false);
        if (!error.isEmpty()) {
            say(error);
            return;
        }
        m_messages.clear();
        for (const QJsonValue &value : answer.value(QLatin1String("value")).toArray()) {
            const QJsonObject mail = value.toObject();
            m_messages.append(QVariantMap{
                    {QStringLiteral("ref"), mail.value(QLatin1String("id")).toString()},
                    {QStringLiteral("from"),
                     Mime::senderName(person(mail.value(QLatin1String("from"))))},
                    {QStringLiteral("subject"), mail.value(QLatin1String("subject")).toString()},
                    {QStringLiteral("date"), graphDate(mail)},
                    {QStringLiteral("unread"), !mail.value(QLatin1String("isRead")).toBool(true)}});
        }
        emit messagesChanged();
    });
}

void MailBox::openOutlook(const QString &ref)
{
    setBusy(true);
    ask("GET", mailPath(ref) + QLatin1String("?$select=from,toRecipients,replyTo,subject,"
                                             "receivedDateTime,internetMessageId,body,"
                                             "hasAttachments,isRead"),
        {}, tr("That mail could not be opened."),
        [this, ref](const QJsonObject &mail, const QString &error) {
        if (!error.isEmpty()) {
            say(error);
            setBusy(false);
            return;
        }
        if (!mail.value(QLatin1String("hasAttachments")).toBool()) {
            showOutlook(ref, mail, {});
            return;
        }
        // Only what they are called: they are not fetched.
        ask("GET", mailPath(ref) + QLatin1String("/attachments?$select=name,isInline"), {},
            QString(), [this, ref, mail](const QJsonObject &answer, const QString &) {
            QStringList names;
            for (const QJsonValue &value : answer.value(QLatin1String("value")).toArray()) {
                const QJsonObject attachment = value.toObject();
                if (!attachment.value(QLatin1String("isInline")).toBool())
                    names.append(attachment.value(QLatin1String("name")).toString());
            }
            showOutlook(ref, mail, names);
        });
    });
}

void MailBox::showOutlook(const QString &ref, const QJsonObject &mail,
                          const QStringList &attachments)
{
    const QString from = person(mail.value(QLatin1String("from")));
    const QString replyTo = people(mail.value(QLatin1String("replyTo")));
    m_message = {
        {QStringLiteral("ref"), ref},
        {QStringLiteral("from"), from},
        {QStringLiteral("to"), people(mail.value(QLatin1String("toRecipients")))},
        {QStringLiteral("replyTo"), replyTo.isEmpty() ? from : replyTo},
        {QStringLiteral("subject"), mail.value(QLatin1String("subject")).toString()},
        {QStringLiteral("date"), graphDate(mail)},
        {QStringLiteral("messageId"), mail.value(QLatin1String("internetMessageId")).toString()},
        {QStringLiteral("text"), Mime::shown(mail.value(QLatin1String("body")).toObject()
                                                     .value(QLatin1String("content")).toString(),
                                             attachments)}};
    emit messageChanged();
    if (mail.value(QLatin1String("isRead")).toBool()) {
        setBusy(false);
        return;
    }
    ask("PATCH", mailPath(ref), "{\"isRead\":true}", tr("The mail could not be marked as read."),
        [this, ref](const QJsonObject &, const QString &error) {
        setBusy(false);
        if (error.isEmpty())
            markRead(ref);
        else
            say(error);
    });
}

void MailBox::markRead(const QString &ref)
{
    for (QVariant &entry : m_messages) {
        QVariantMap message = entry.toMap();
        if (message.value(QStringLiteral("ref")).toString() == ref) {
            message.insert(QStringLiteral("unread"), false);
            entry = message;
        }
    }
    emit messagesChanged();
}

void MailBox::sendOutlook(const QByteArray &message)
{
    ask("POST", QStringLiteral("sendMail"), message.toBase64(), tr("The mail was not sent."),
        [this](const QJsonObject &, const QString &error) {
        setBusy(false);
        say(error.isEmpty() ? tr("Sent.") : error);
        if (error.isEmpty())
            emit sent();
    });
}

void MailBox::refresh()
{
    if (state() != QLatin1String("ready"))
        return;
    say(QString());
    if (m_auth)
        listOutlook();
    else
        withInbox([this](Imap *imap, qint64 validity, int count) {
            listInbox(imap, validity, count);
        });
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
    if (m_auth) {
        if (state() != QLatin1String("ready") || ref.isEmpty())
            return;
        say(QString());
        openOutlook(ref);
        return;
    }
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
                markRead(ref);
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
    const QString from = address();
    const QByteArray message = Mime::compose(from, recipients, subject, text, inReplyTo);
    if (m_auth) {
        sendOutlook(message);
        return;
    }
    QByteArray plain;
    plain += '\0';
    plain += from.toUtf8();
    plain += '\0';
    plain += Accounts::load(m_account).value(QLatin1String("password")).toString().toUtf8();
    new Smtp(this, smtpServer(m_provider), "AUTH PLAIN " + plain.toBase64(), from, recipients, message);
}
