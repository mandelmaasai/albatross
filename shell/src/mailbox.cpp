#include "mailbox.h"

#include <QBuffer>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QImageReader>
#include <QLocale>
#include <QMutex>
#include <QNetworkReply>
#include <QPointer>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QRegularExpression>
#include <QTextDocumentFragment>
#include <QTimer>

namespace {

// How much of the newest mail is listed, and how much of one mail is fetched.
constexpr int listed = 50;
constexpr int largestMail = 2 * 1024 * 1024;
constexpr int silence = 30000;
// The server may want to look through a mail before it says that it has it.
constexpr int lookingThrough = 180000;
// Microsoft takes four megabytes in one request, and files from three megabytes in pieces.
constexpr qsizetype largestRequest = 3900000;
constexpr qsizetype largestWhole = 3 * 1024 * 1024 - 64 * 1024;
constexpr qsizetype piece = 3 * 1024 * 1024;

quint16 testImap = 0;
quint16 testSmtp = 0;

// The pictures that come in the open mails, shown at "image://mail/": by a number for
// each mail that is opened, and their place in it.
QMutex picturesLock;
QHash<QString, QByteArray> openPictures;
int pictureSets = 0;

class Pictures : public QQuickImageProvider
{
public:
    Pictures() : QQuickImageProvider(QQuickImageProvider::Image) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &wanted) override
    {
        QByteArray content;
        {
            QMutexLocker lock(&picturesLock);
            content = openPictures.value(id);
        }
        QBuffer buffer(&content);
        QImageReader reader(&buffer);
        // Never larger than it can be shown: a large photo would take tens of megabytes.
        const QSize largest = wanted.isEmpty() ? QSize(1600, 4000) : wanted;
        const QSize natural = reader.size();
        if (natural.isValid()
                && (natural.width() > largest.width() || natural.height() > largest.height()))
            reader.setScaledSize(natural.scaled(largest, Qt::KeepAspectRatio));
        const QImage picture = reader.read();
        if (size)
            *size = picture.size();
        return picture;
    }
};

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

bool graphFlagged(const QJsonObject &mail)
{
    return mail.value(QLatin1String("flag")).toObject().value(QLatin1String("flagStatus")).toString()
           == QLatin1String("flagged");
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
        // Files can take minutes on a slow line, while the server says nothing.
        const auto going = [this] {
            if (!m_done)
                m_timer.start();
        };
        connect(&m_socket, &QSslSocket::bytesWritten, this, going);
        connect(&m_socket, &QSslSocket::encryptedBytesWritten, this, going);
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
        if (m_steps.isEmpty())
            m_timer.start(lookingThrough);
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

MailBox::~MailBox()
{
    dropPictures();
}

QString MailBox::newPictures()
{
    dropPictures();
    QQmlEngine *engine = qmlEngine(this);
    if (engine && !engine->imageProvider(QStringLiteral("mail")))
        engine->addImageProvider(QStringLiteral("mail"), new Pictures);
    QMutexLocker lock(&picturesLock);
    m_pictures = QString::number(++pictureSets) + QLatin1Char('/');
    return QLatin1String("image://mail/") + m_pictures;
}

void MailBox::keepPictures(const QList<Mime::Picture> &pictures)
{
    QMutexLocker lock(&picturesLock);
    for (qsizetype i = 0; i < pictures.size(); ++i)
        openPictures.insert(m_pictures + QString::number(i), pictures.at(i).content);
}

void MailBox::dropPictures()
{
    if (m_pictures.isEmpty())
        return;
    QMutexLocker lock(&picturesLock);
    openPictures.removeIf([this](const auto &entry) { return entry.key().startsWith(m_pictures); });
    m_pictures.clear();
}

QString MailBox::fitted(const QString &page, int width) const
{
    return Mime::fitted(page, width);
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
            emit signedIn();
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
            emit signedIn();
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

void MailBox::reload()
{
    if (m_auth)
        m_auth->forgetToken();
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
        // An ID that stays when the mail is moved, for On Deck, and the mail as a page,
        // which is made safe before it is shown.
        request.setRawHeader("Prefer",
                             "IdType=\"ImmutableId\", outlook.body-content-type=\"html\"");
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
                             "&$select=id,from,subject,receivedDateTime,isRead,flag&$top=")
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
                    {QStringLiteral("unread"), !mail.value(QLatin1String("isRead")).toBool(true)},
                    {QStringLiteral("flagged"), graphFlagged(mail)}});
        }
        emit messagesChanged();
        listFlaggedOutlook();
    });
}

void MailBox::listFlaggedOutlook()
{
    setBusy(true);
    ask("GET", QLatin1String("messages?$filter=flag/flagStatus%20eq%20'flagged'"
                             "&$select=id,from,subject,receivedDateTime&$top=100"),
        {}, tr("The starred mail could not be listed."),
        [this](const QJsonObject &answer, const QString &error) {
        setBusy(false);
        // What was known stays, rather than nothing.
        if (!error.isEmpty())
            return;
        m_flagged.clear();
        for (const QJsonValue &value : answer.value(QLatin1String("value")).toArray()) {
            const QJsonObject mail = value.toObject();
            m_flagged.append(QVariantMap{
                    {QStringLiteral("ref"), mail.value(QLatin1String("id")).toString()},
                    {QStringLiteral("from"),
                     Mime::senderName(person(mail.value(QLatin1String("from"))))},
                    {QStringLiteral("subject"), mail.value(QLatin1String("subject")).toString()},
                    {QStringLiteral("date"), graphDate(mail)}});
        }
        emit flaggedChanged();
    });
}

void MailBox::openOutlook(const QString &ref)
{
    setBusy(true);
    ask("GET", mailPath(ref) + QLatin1String("?$select=from,toRecipients,replyTo,subject,"
                                             "receivedDateTime,internetMessageId,body,"
                                             "hasAttachments,isRead,flag"),
        {}, tr("That mail could not be opened."),
        [this, ref](const QJsonObject &mail, const QString &error) {
        if (!error.isEmpty()) {
            say(error);
            setBusy(false);
            return;
        }
        // Pictures that come in a mail are not counted as attachments.
        const bool pictures = mail.value(QLatin1String("body")).toObject()
                                      .value(QLatin1String("content")).toString()
                                      .contains(QLatin1String("cid:"), Qt::CaseInsensitive);
        if (!mail.value(QLatin1String("hasAttachments")).toBool() && !pictures) {
            showOutlook(ref, mail, {}, {});
            return;
        }
        // What they are called and how large. Only the pictures in the page are fetched.
        ask("GET", mailPath(ref) + QLatin1String("/attachments?$select=name,isInline,contentType,size"),
            {}, QString(), [this, ref, mail](const QJsonObject &answer, const QString &) {
            QStringList names;
            QStringList wanted;
            qint64 total = 0;
            for (const QJsonValue &value : answer.value(QLatin1String("value")).toArray()) {
                const QJsonObject attachment = value.toObject();
                const qint64 size = attachment.value(QLatin1String("size")).toInteger();
                if (!attachment.value(QLatin1String("isInline")).toBool()) {
                    names.append(attachment.value(QLatin1String("name")).toString());
                } else if (attachment.value(QLatin1String("contentType")).toString()
                                   .startsWith(QLatin1String("image/"))
                           && total + size <= largestMail) {
                    // No more than a mail from the others is fetched with.
                    wanted.append(attachment.value(QLatin1String("id")).toString());
                    total += size;
                }
            }
            outlookPictures(ref, mail, names, wanted, {});
        });
    });
}

void MailBox::outlookPictures(const QString &ref, const QJsonObject &mail,
                              const QStringList &attachments, QStringList wanted,
                              QList<Mime::Picture> pictures)
{
    if (wanted.isEmpty()) {
        showOutlook(ref, mail, attachments, pictures);
        return;
    }
    const QString id = wanted.takeFirst();
    ask("GET", mailPath(ref) + QLatin1String("/attachments/")
                       + QString::fromLatin1(QUrl::toPercentEncoding(id)),
        {}, QString(),
        [this, ref, mail, attachments, wanted, pictures](const QJsonObject &picture,
                                                         const QString &error) mutable {
        if (error.isEmpty())
            pictures.append({picture.value(QLatin1String("contentId")).toString(),
                             QByteArray::fromBase64(picture.value(QLatin1String("contentBytes"))
                                                            .toString().toLatin1())});
        outlookPictures(ref, mail, attachments, wanted, pictures);
    });
}

void MailBox::showOutlook(const QString &ref, const QJsonObject &mail,
                          const QStringList &attachments, const QList<Mime::Picture> &pictures)
{
    const QString from = person(mail.value(QLatin1String("from")));
    const QString replyTo = people(mail.value(QLatin1String("replyTo")));
    const QJsonObject body = mail.value(QLatin1String("body")).toObject();
    const QString content = body.value(QLatin1String("content")).toString();
    const bool page = body.value(QLatin1String("contentType")).toString()
                      == QLatin1String("html");
    const QString prefix = newPictures();
    keepPictures(pictures);
    m_message = {
        {QStringLiteral("ref"), ref},
        {QStringLiteral("from"), from},
        {QStringLiteral("to"), people(mail.value(QLatin1String("toRecipients")))},
        {QStringLiteral("replyTo"), replyTo.isEmpty() ? from : replyTo},
        {QStringLiteral("subject"), mail.value(QLatin1String("subject")).toString()},
        {QStringLiteral("date"), graphDate(mail)},
        {QStringLiteral("messageId"), mail.value(QLatin1String("internetMessageId")).toString()},
        {QStringLiteral("flagged"), graphFlagged(mail)},
        {QStringLiteral("text"),
         Mime::shown(page ? QTextDocumentFragment::fromHtml(content).toPlainText() : content,
                     attachments)},
        {QStringLiteral("page"),
         page ? Mime::safePage(content, pictures, prefix, attachments) : QString()}};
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

void MailBox::sendInPieces(const QByteArray &message, const QList<Mime::Attachment> &files)
{
    ask("POST", QStringLiteral("messages"), message.toBase64(), tr("The mail was not sent."),
        [this, files](const QJsonObject &answer, const QString &error) {
        const QString draft = answer.value(QLatin1String("id")).toString();
        if (!error.isEmpty() || draft.isEmpty()) {
            setBusy(false);
            say(error.isEmpty() ? tr("The mail was not sent.") : error);
            return;
        }
        attachTo(draft, files);
    });
}

// The first of the files, and then the rest. When there are none left the mail is sent.
void MailBox::attachTo(const QString &draft, const QList<Mime::Attachment> &files)
{
    const QString failure = tr("The mail was not sent.");
    if (files.isEmpty()) {
        ask("POST", mailPath(draft) + QLatin1String("/send"), {}, failure,
            [this, draft](const QJsonObject &, const QString &error) {
            if (!error.isEmpty()) {
                dropDraft(draft, error);
                return;
            }
            setBusy(false);
            say(tr("Sent."));
            emit sent();
        });
        return;
    }
    const Mime::Attachment &file = files.first();
    say(tr("Sending “%1”...").arg(file.name));
    if (file.content.size() < largestWhole) {
        const QJsonObject attachment{
                {QStringLiteral("@odata.type"), QStringLiteral("#microsoft.graph.fileAttachment")},
                {QStringLiteral("name"), file.name},
                {QStringLiteral("contentType"), Mime::kind(file.name)},
                {QStringLiteral("contentBytes"), QString::fromLatin1(file.content.toBase64())}};
        ask("POST", mailPath(draft) + QLatin1String("/attachments"),
            QJsonDocument(attachment).toJson(QJsonDocument::Compact), failure,
            [this, draft, files](const QJsonObject &, const QString &error) {
            if (error.isEmpty())
                attachTo(draft, files.mid(1));
            else
                dropDraft(draft, error);
        });
        return;
    }
    const QJsonObject item{{QStringLiteral("AttachmentItem"),
                            QJsonObject{{QStringLiteral("attachmentType"), QStringLiteral("file")},
                                        {QStringLiteral("name"), file.name},
                                        {QStringLiteral("size"), file.content.size()}}}};
    ask("POST", mailPath(draft) + QLatin1String("/attachments/createUploadSession"),
        QJsonDocument(item).toJson(QJsonDocument::Compact), failure,
        [this, draft, files, failure](const QJsonObject &answer, const QString &error) {
        const QUrl place(answer.value(QLatin1String("uploadUrl")).toString());
        if (!error.isEmpty() || place.isEmpty() || !place.isValid()
                || (place.scheme() != QLatin1String("https")
                    && place.host() != Net::url(QStringLiteral("https://graph.microsoft.com")).host())) {
            dropDraft(draft, error.isEmpty() ? failure : error);
            return;
        }
        upload(draft, place, files, 0);
    });
}

void MailBox::upload(const QString &draft, const QUrl &place, const QList<Mime::Attachment> &files,
                     qsizetype from)
{
    const QByteArray &content = files.first().content;
    if (from >= content.size()) {
        attachTo(draft, files.mid(1));
        return;
    }
    const QByteArray bytes = content.mid(from, piece);
    // The address is only for this file. It says who one is, so no token goes there.
    QNetworkRequest request = Net::request(place);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/octet-stream"));
    request.setRawHeader("Content-Range", "bytes " + QByteArray::number(from) + '-'
                         + QByteArray::number(from + bytes.size() - 1) + '/'
                         + QByteArray::number(content.size()));
    Net::send(&m_network, request, "PUT", bytes, this,
              [this, draft, place, files, from](int status, const QByteArray &answer, QNetworkReply *) {
        if (status < 200 || status >= 300)
            dropDraft(draft, Net::errorText(status, answer, tr("The mail was not sent.")));
        else
            upload(draft, place, files, from + piece);
    });
}

// It could not be sent, so it is not to be left among the drafts either.
void MailBox::dropDraft(const QString &draft, const QString &error)
{
    ask("DELETE", mailPath(draft), {}, QString(),
        [this, error](const QJsonObject &, const QString &) {
        setBusy(false);
        say(error);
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
        m_flagged.clear();
        emit flaggedChanged();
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
                                                        .contains(QLatin1String("\\Seen"))},
                    {QStringLiteral("flagged"), flags.match(text).captured(1)
                                                        .contains(QLatin1String("\\Flagged"))}});
        }
        emit messagesChanged();
        listFlagged(imap, validity);
    });
}

// In the same connection: the starred mail in the inbox, also the older ones.
void MailBox::listFlagged(Imap *imap, qint64 validity)
{
    imap->command("UID SEARCH FLAGGED", tr("The starred mail could not be listed."),
                  [this, imap, validity](const QList<Imap::Response> &answers) {
        QList<QByteArray> uids;
        for (const auto &answer : answers) {
            if (answer.text.startsWith("* SEARCH"))
                uids += answer.text.mid(8).simplified().split(' ');
        }
        uids.removeAll(QByteArray());
        if (uids.isEmpty()) {
            m_flagged.clear();
            emit flaggedChanged();
            imap->finish();
            return;
        }
        // The newest hundred are enough.
        uids = uids.mid(qMax<qsizetype>(0, uids.size() - 100));
        imap->command("UID FETCH " + uids.join(',')
                      + " (UID BODY.PEEK[HEADER.FIELDS (FROM SUBJECT DATE)])",
                      tr("The starred mail could not be listed."),
                      [this, imap, validity](const QList<Imap::Response> &found) {
            static const QRegularExpression uid(QStringLiteral("\\bUID (\\d+)"));
            m_flagged.clear();
            for (const auto &answer : found) {
                const auto id = uid.match(QString::fromLatin1(answer.text));
                if (!id.hasMatch() || answer.literals.isEmpty())
                    continue;
                const auto header = Mime::headers(answer.literals.first());
                m_flagged.prepend(QVariantMap{
                        {QStringLiteral("ref"), QString::number(validity) + QLatin1Char(':')
                                                + id.captured(1)},
                        {QStringLiteral("from"), Mime::senderName(Mime::text(header.value("from")))},
                        {QStringLiteral("subject"), Mime::text(header.value("subject"))},
                        {QStringLiteral("date"), mailDate(header.value("date"))}});
            }
            emit flaggedChanged();
            imap->finish();
        });
    });
}

bool MailBox::isFlagged(const QString &ref) const
{
    return std::any_of(m_flagged.cbegin(), m_flagged.cend(), [&ref](const QVariant &entry) {
        return entry.toMap().value(QStringLiteral("ref")).toString() == ref;
    });
}

void MailBox::noteFlagged(const QString &ref, bool on)
{
    for (QVariant &entry : m_messages) {
        QVariantMap message = entry.toMap();
        if (message.value(QStringLiteral("ref")).toString() == ref) {
            message.insert(QStringLiteral("flagged"), on);
            entry = message;
        }
    }
    emit messagesChanged();
    if (m_message.value(QStringLiteral("ref")).toString() == ref) {
        m_message.insert(QStringLiteral("flagged"), on);
        emit messageChanged();
    }
    if (on == isFlagged(ref))
        return;
    if (on) {
        // What is known of it, from the list or from the open one.
        QVariantMap known = m_message.value(QStringLiteral("ref")).toString() == ref
                ? m_message : QVariantMap();
        for (const QVariant &entry : std::as_const(m_messages)) {
            if (entry.toMap().value(QStringLiteral("ref")).toString() == ref)
                known = entry.toMap();
        }
        m_flagged.prepend(QVariantMap{{QStringLiteral("ref"), ref},
                                      {QStringLiteral("from"), Mime::senderName(
                                               known.value(QStringLiteral("from")).toString())},
                                      {QStringLiteral("subject"), known.value(QStringLiteral("subject"))},
                                      {QStringLiteral("date"), known.value(QStringLiteral("date"))}});
    } else {
        m_flagged.removeIf([&ref](const QVariant &entry) {
            return entry.toMap().value(QStringLiteral("ref")).toString() == ref;
        });
    }
    emit flaggedChanged();
}

void MailBox::setFlagged(const QString &ref, bool on)
{
    if (state() != QLatin1String("ready") || ref.isEmpty())
        return;
    const QString failure = m_auth ? tr("The flag could not be changed.")
                                   : tr("The star could not be changed.");
    if (m_auth) {
        setBusy(true);
        ask("PATCH", mailPath(ref),
            on ? "{\"flag\":{\"flagStatus\":\"flagged\"}}" : "{\"flag\":{\"flagStatus\":\"notFlagged\"}}",
            failure, [this, ref, on](const QJsonObject &, const QString &error) {
            setBusy(false);
            if (error.isEmpty())
                noteFlagged(ref, on);
            else
                say(error);
        });
        return;
    }
    const qint64 version = ref.section(QLatin1Char(':'), 0, 0).toLongLong();
    bool number = false;
    const qint64 uid = ref.section(QLatin1Char(':'), 1).toLongLong(&number);
    if (!number || uid <= 0)
        return;
    withInbox([this, ref, on, version, uid, failure](Imap *imap, qint64 validity, int) {
        if (validity != version) {
            imap->fail(tr("That mail is no longer in the inbox."));
            return;
        }
        imap->command("UID STORE " + QByteArray::number(uid) + (on ? " +" : " -")
                      + "FLAGS.SILENT (\\Flagged)", failure,
                      [this, imap, ref, on](const QList<Imap::Response> &) {
            imap->finish();
            noteFlagged(ref, on);
        });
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
            const Mime::Page page = Mime::page(raw, newPictures());
            keepPictures(page.pictures);
            m_message = {
                {QStringLiteral("ref"), ref},
                {QStringLiteral("from"), from},
                {QStringLiteral("to"), Mime::text(header.value("to"))},
                {QStringLiteral("replyTo"), replyTo.isEmpty() ? from : replyTo},
                {QStringLiteral("subject"), Mime::text(header.value("subject"))},
                {QStringLiteral("date"), mailDate(header.value("date"))},
                {QStringLiteral("messageId"), QString::fromUtf8(header.value("message-id"))},
                {QStringLiteral("flagged"), isFlagged(ref)},
                {QStringLiteral("text"), Mime::body(raw)},
                {QStringLiteral("page"), page.html}};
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

void MailBox::forgetMail(const QString &ref)
{
    m_messages.removeIf([&ref](const QVariant &entry) {
        return entry.toMap().value(QStringLiteral("ref")).toString() == ref;
    });
    emit messagesChanged();
    if (m_message.value(QStringLiteral("ref")).toString() == ref) {
        dropPictures();
        m_message.clear();
        emit messageChanged();
    }
    say(tr("The mail is in the trash."));
    emit removed(ref);
}

void MailBox::remove(const QString &ref)
{
    if (state() != QLatin1String("ready") || ref.isEmpty())
        return;
    const QString failure = tr("The mail could not be put in the trash.");
    say(QString());
    if (m_auth) {
        setBusy(true);
        ask("POST", mailPath(ref) + QLatin1String("/move"), "{\"destinationId\":\"deleteditems\"}",
            failure, [this, ref](const QJsonObject &, const QString &error) {
            setBusy(false);
            if (error.isEmpty())
                forgetMail(ref);
            else
                say(error);
        });
        return;
    }
    const qint64 version = ref.section(QLatin1Char(':'), 0, 0).toLongLong();
    bool number = false;
    const qint64 uid = ref.section(QLatin1Char(':'), 1).toLongLong(&number);
    if (!number || uid <= 0)
        return;
    withInbox([this, ref, version, uid, failure](Imap *imap, qint64 validity, int) {
        if (validity != version) {
            imap->fail(tr("That mail is no longer in the inbox."));
            return;
        }
        const QByteArray id = QByteArray::number(uid);
        imap->command("CAPABILITY", failure, [this, imap, id, ref, failure](
                                                      const QList<Imap::Response> &abilities) {
            QByteArray can;
            for (const auto &answer : abilities)
                can += ' ' + answer.text.toUpper() + ' ';
            // The trash has a name of its own in each service and language, and is
            // marked \Trash.
            imap->command("LIST \"\" \"*\"", failure, [this, imap, id, ref, failure, can](
                                                        const QList<Imap::Response> &folders) {
                static const QRegularExpression line(
                        QStringLiteral("^\\* LIST \\(([^)]*)\\) (?:\"[^\"]*\"|NIL) (.+)$"),
                        QRegularExpression::CaseInsensitiveOption);
                QByteArray trash;
                for (const auto &folder : folders) {
                    const auto found = line.match(QString::fromUtf8(folder.text));
                    if (!found.hasMatch()
                            || !found.captured(1).contains(QLatin1String("\\Trash"), Qt::CaseInsensitive))
                        continue;
                    const QString name = found.captured(2).trimmed();
                    // A long name comes on its own, as a literal.
                    trash = name.startsWith(QLatin1Char('{')) && !folder.literals.isEmpty()
                            ? quoted(QString::fromUtf8(folder.literals.first())) : name.toUtf8();
                    break;
                }
                if (trash.isEmpty()) {
                    imap->fail(failure);
                    return;
                }
                const auto gone = [this, imap, ref](const QList<Imap::Response> &) {
                    imap->finish();
                    forgetMail(ref);
                };
                if (can.contains(" MOVE ")) {
                    imap->command("UID MOVE " + id + ' ' + trash, failure, gone);
                    return;
                }
                // Without MOVE: a copy in the trash, and the one in the inbox taken away.
                const bool one = can.contains(" UIDPLUS ");
                imap->command("UID COPY " + id + ' ' + trash, failure,
                              [=](const QList<Imap::Response> &) {
                    imap->command("UID STORE " + id + " +FLAGS.SILENT (\\Deleted)", failure,
                                  [=](const QList<Imap::Response> &) {
                        imap->command(one ? "UID EXPUNGE " + id : QByteArray("EXPUNGE"), failure,
                                      gone);
                    });
                });
            });
        });
    });
}

void MailBox::close()
{
    if (m_message.isEmpty())
        return;
    dropPictures();
    m_message.clear();
    emit messageChanged();
}

// The services count a mail as it is sent, which is a third more than its files: 20 MB
// for Apple, and 25 for the others.
qint64 MailBox::mostAttached() const
{
    return (m_provider == QLatin1String("icloudmail") ? 14 : 18) * qint64(1000000);
}

qint64 MailBox::fileSize(const QString &path) const
{
    const QFileInfo file(path);
    return file.isFile() && file.isReadable() ? file.size() : -1;
}

void MailBox::send(const QString &to, const QString &subject, const QString &text,
                   const QString &inReplyTo, const QStringList &files)
{
    if (state() != QLatin1String("ready"))
        return;
    const QStringList recipients = Mime::addresses(to);
    if (recipients.isEmpty()) {
        say(tr("Write an e-mail address to send to."));
        return;
    }
    // They may have been changed or removed since they were chosen.
    QList<Mime::Attachment> attached;
    qint64 size = 0;
    for (const QString &path : files) {
        QFile file(path);
        const QString name = QFileInfo(path).fileName();
        if (!QFileInfo(path).isFile() || !file.open(QIODevice::ReadOnly)) {
            say(tr("“%1” is not there any more.").arg(name));
            return;
        }
        size += file.size();
        if (size > mostAttached()) {
            say(tr("The files are too large to send."));
            return;
        }
        attached.append({name, file.readAll()});
    }
    say(tr("Sending..."));
    setBusy(true);
    const QString from = address();
    const QByteArray message = Mime::compose(from, recipients, subject, text, inReplyTo, attached);
    if (m_auth) {
        // It goes as base64, which is a third larger.
        if (!attached.isEmpty() && message.size() / 3 * 4 > largestRequest)
            sendInPieces(Mime::compose(from, recipients, subject, text, inReplyTo), attached);
        else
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
