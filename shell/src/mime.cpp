#include "mime.h"

#include <QBuffer>
#include <QDateTime>
#include <QImageReader>
#include <QMimeDatabase>
#include <QRegularExpression>
#include <QStringDecoder>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QUrl>
#include <QUuid>

namespace {

// What Windows puts where Latin-1 has nothing, from 0x80.
const char16_t windows1252[32] = {
    0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160,
    0x2039, 0x0152, 0x008D, 0x017D, 0x008F, 0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022,
    0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178};

QString decoded(const QByteArray &bytes, const QByteArray &charset)
{
    const QByteArray name = charset.toLower();
    if (name.isEmpty() || name == "utf-8" || name == "us-ascii")
        return QString::fromUtf8(bytes);
    if (name != "iso-8859-1" && name != "windows-1252") {
        QStringDecoder decoder(name.constData());
        if (decoder.isValid())
            return decoder.decode(bytes);
    }
    QString result = QString::fromLatin1(bytes);
    for (QChar &character : result) {
        if (character.unicode() >= 0x80 && character.unicode() < 0xA0)
            character = windows1252[character.unicode() - 0x80];
    }
    return result;
}

QByteArray fromQuotedPrintable(const QByteArray &bytes, bool header)
{
    QByteArray result;
    result.reserve(bytes.size());
    for (qsizetype i = 0; i < bytes.size(); ++i) {
        const char byte = bytes.at(i);
        if (header && byte == '_') {
            result += ' ';
        } else if (byte != '=') {
            result += byte;
        } else if (i + 1 < bytes.size() && bytes.at(i + 1) == '\n') {
            ++i; // A line that goes on.
        } else if (i + 2 < bytes.size() && bytes.at(i + 1) == '\r' && bytes.at(i + 2) == '\n') {
            i += 2;
        } else {
            bool ok = false;
            const int value = bytes.mid(i + 1, 2).toInt(&ok, 16);
            if (ok) {
                result += char(value);
                i += 2;
            } else {
                result += byte;
            }
        }
    }
    return result;
}

// Where the header ends and the content begins.
qsizetype contentStart(const QByteArray &message)
{
    const qsizetype windows = message.indexOf("\r\n\r\n");
    const qsizetype bare = message.indexOf("\n\n");
    if (windows >= 0 && (bare < 0 || windows < bare))
        return windows + 4;
    return bare >= 0 ? bare + 2 : message.size();
}

// The value of a parameter such as boundary="abc".
QByteArray parameter(const QByteArray &header, const QByteArray &name)
{
    const QRegularExpression pattern(
            QStringLiteral(";\\s*%1(\\*?)=\\s*(?:\"([^\"]*)\"|([^;\\s]*))")
                    .arg(QString::fromLatin1(name)),
            QRegularExpression::CaseInsensitiveOption);
    const auto found = pattern.match(QString::fromUtf8(header));
    const QByteArray value = (found.captured(2).isEmpty() ? found.captured(3)
                                                          : found.captured(2)).toUtf8();
    // With a star it is written as utf-8'en'h%C3%A4lsning.pdf.
    const QList<QByteArray> pieces = value.split('\'');
    if (found.captured(1).isEmpty() || pieces.size() < 3)
        return value;
    return decoded(QByteArray::fromPercentEncoding(value.mid(pieces.at(0).size()
                                                             + pieces.at(1).size() + 2)),
                   pieces.at(0)).toUtf8();
}

struct Parts
{
    QString plain;
    QString page;
    QStringList attachments;
    QList<Mime::Picture> pictures;
    // The names of the pictures, which the page may show instead of naming.
    QStringList pictureNames;
};

QByteArray decodedContent(const QByteArray &content, const QHash<QByteArray, QByteArray> &header)
{
    const QByteArray encoding = header.value("content-transfer-encoding").trimmed().toLower();
    return encoding == "base64" ? QByteArray::fromBase64(content)
           : encoding == "quoted-printable" ? fromQuotedPrintable(content, false)
                                            : content;
}

// A Content-ID as a page points to it: without <> and in small letters.
QString pictureId(QString id)
{
    id = id.trimmed();
    if (id.startsWith(QLatin1Char('<')) && id.endsWith(QLatin1Char('>')))
        id = id.mid(1, id.size() - 2);
    return id.toLower();
}

void read(const QByteArray &part, Parts &parts, int depth)
{
    const auto header = Mime::headers(part);
    const QByteArray content = part.mid(contentStart(part));
    const QByteArray type = header.value("content-type", "text/plain");
    const QByteArray kind = type.split(';').first().trimmed().toLower();
    const QByteArray disposition = header.value("content-disposition");

    if (kind.startsWith("multipart/") && depth < 10) {
        const QByteArray boundary = "--" + parameter(type, "boundary");
        if (boundary.size() == 2)
            return;
        qsizetype at = content.indexOf(boundary);
        while (at >= 0) {
            const qsizetype start = content.indexOf('\n', at);
            if (start < 0 || content.mid(at + boundary.size(), 2) == "--")
                break;
            const qsizetype end = content.indexOf("\n" + boundary, start);
            QByteArray inner = content.mid(start + 1, end < 0 ? -1 : end - start - 1);
            if (inner.endsWith('\r'))
                inner.chop(1);
            read(inner, parts, depth + 1);
            at = end < 0 ? -1 : end + 1;
        }
        return;
    }

    QByteArray name = parameter(disposition, "filename");
    if (name.isEmpty())
        name = parameter(type, "name");
    if (disposition.trimmed().toLower().startsWith("attachment")
            || (kind != "text/plain" && kind != "text/html")) {
        if (!name.isEmpty())
            parts.attachments.append(Mime::text(name));
        const QByteArray id = header.value("content-id");
        if (kind.startsWith("image/") && !id.isEmpty()) {
            parts.pictures.append({pictureId(QString::fromUtf8(id)), decodedContent(content, header)});
            if (!name.isEmpty())
                parts.pictureNames.append(Mime::text(name));
        }
        return;
    }

    const QString words = decoded(decodedContent(content, header), parameter(type, "charset"));
    QString &into = kind == "text/html" ? parts.page : parts.plain;
    if (!into.isEmpty())
        into += QLatin1Char('\n');
    into += words;
}

// A header line that may hold any letters.
QByteArray coded(const QString &value)
{
    bool plain = true;
    for (const QChar character : value)
        plain = plain && character.unicode() >= 32 && character.unicode() < 127;
    if (plain)
        return value.toLatin1();
    QByteArray result;
    for (qsizetype at = 0; at < value.size();) {
        qsizetype length = qMin<qsizetype>(15, value.size() - at);
        if (value.at(at + length - 1).isHighSurrogate() && at + length < value.size())
            ++length; // Not through the middle of a character.
        if (!result.isEmpty())
            result += "\r\n ";
        result += "=?UTF-8?B?" + value.mid(at, length).toUtf8().toBase64() + "?=";
        at += length;
    }
    return result;
}

// In lines of 76 letters, as mail wants it.
void appendBase64(QByteArray &message, const QByteArray &content)
{
    // Exactly one line of it at a time.
    constexpr qsizetype step = 57;
    message.reserve(message.size() + content.size() / step * 78 + 80);
    for (qsizetype at = 0; at < content.size(); at += step)
        message += content.mid(at, step).toBase64() + "\r\n";
}

// Nothing typed by a person may start a new header line.
QString oneLine(QString value)
{
    value.replace(QLatin1Char('\r'), QLatin1Char(' '));
    value.replace(QLatin1Char('\n'), QLatin1Char(' '));
    return value.trimmed();
}

} // namespace

QHash<QByteArray, QByteArray> Mime::headers(const QByteArray &message)
{
    QHash<QByteArray, QByteArray> result;
    QByteArray name;
    for (QByteArray line : message.left(contentStart(message)).split('\n')) {
        if (line.endsWith('\r'))
            line.chop(1);
        if (line.startsWith(' ') || line.startsWith('\t')) {
            if (!name.isEmpty())
                result[name] += ' ' + line.trimmed();
            continue;
        }
        const qsizetype colon = line.indexOf(':');
        name = colon > 0 ? line.left(colon).toLower() : QByteArray();
        if (!name.isEmpty() && !result.contains(name))
            result.insert(name, line.mid(colon + 1).trimmed());
        else
            name.clear();
    }
    return result;
}

QString Mime::text(const QByteArray &value)
{
    static const QRegularExpression word(
            QStringLiteral("=\\?([^?*]+)(?:\\*[^?]*)?\\?([bBqQ])\\?([^?]*)\\?="));
    // Latin-1 keeps every byte as it is, so that positions fit.
    const QString raw = QString::fromLatin1(value);
    QString result;
    qsizetype at = 0;
    bool afterWord = false;
    auto found = word.globalMatch(raw);
    while (found.hasNext()) {
        const auto match = found.next();
        const QString between = raw.mid(at, match.capturedStart() - at);
        // Space between two coded words is not part of the text.
        if (!afterWord || !between.trimmed().isEmpty())
            result += QString::fromUtf8(between.toLatin1());
        const QByteArray content = match.captured(3).toLatin1();
        result += decoded(match.captured(2).toLower() == QLatin1String("b")
                                  ? QByteArray::fromBase64(content)
                                  : fromQuotedPrintable(content, true),
                          match.captured(1).toLatin1());
        at = match.capturedEnd();
        afterWord = true;
    }
    result += QString::fromUtf8(raw.mid(at).toLatin1());
    return result;
}

QString Mime::senderName(const QString &from)
{
    const qsizetype angle = from.indexOf(QLatin1Char('<'));
    QString name = angle > 0 ? from.left(angle).trimmed() : QString();
    name.remove(QLatin1Char('"'));
    if (!name.isEmpty())
        return name;
    QString address = from.mid(angle + 1);
    address.remove(QLatin1Char('>'));
    return address.trimmed();
}

QStringList Mime::addresses(const QString &list)
{
    static const QRegularExpression separator(
            QStringLiteral("[,;](?=(?:[^\"]*\"[^\"]*\")*[^\"]*$)"));
    static const QRegularExpression angled(QStringLiteral("<([^<>]*)>\\s*$"));
    static const QRegularExpression address(
            QStringLiteral("^[^\\s<>@,;:\"()]+@[^\\s<>@,;:\"()]+\\.[^\\s<>@,;:\"()]+$"));
    QStringList result;
    const QStringList pieces = list.split(separator, Qt::SkipEmptyParts);
    for (const QString &piece : pieces) {
        QString one = piece.trimmed();
        if (one.isEmpty())
            continue;
        const auto found = angled.match(one);
        if (found.hasMatch())
            one = found.captured(1).trimmed();
        if (!address.match(one).hasMatch())
            return {};
        result.append(one);
    }
    return result;
}

QString Mime::body(const QByteArray &message)
{
    Parts parts;
    read(message, parts, 0);
    return shown(!parts.plain.trimmed().isEmpty() ? parts.plain
                 : QTextDocumentFragment::fromHtml(parts.page).toPlainText(), parts.attachments);
}

QString Mime::shown(QString text, const QStringList &attachments)
{
    text.remove(QLatin1Char('\r'));
    text.remove(QChar::ObjectReplacementCharacter); // Where pictures were.
    static const QRegularExpression gaps(QStringLiteral("\n[ \t]*\n([ \t]*\n)+"));
    text.replace(gaps, QStringLiteral("\n\n"));
    text = text.trimmed();
    if (!attachments.isEmpty())
        text += (text.isEmpty() ? QString() : QStringLiteral("\n\n")) + QStringLiteral("Attached: ")
                + attachments.join(QStringLiteral(", "));
    return text;
}

Mime::Page Mime::page(const QByteArray &message, const QString &prefix)
{
    Parts parts;
    read(message, parts, 0);
    if (parts.page.trimmed().isEmpty())
        return {};
    // A picture that is shown in the page is not named as an attachment too.
    QStringList attachments = parts.attachments;
    const QString lower = parts.page.toLower();
    for (qsizetype i = 0; i < parts.pictures.size() && i < parts.pictureNames.size(); ++i) {
        if (lower.contains(QLatin1String("cid:") + parts.pictures.at(i).id))
            attachments.removeOne(parts.pictureNames.at(i));
    }
    return {safePage(parts.page, parts.pictures, prefix, attachments), parts.pictures};
}

QString Mime::safePage(QString html, const QList<Picture> &pictures, const QString &prefix,
                       const QStringList &attachments)
{
    // Backgrounds, style sheets and fonts from elsewhere are taken out before
    // Qt reads the page, so that it never looks for them, not even on the disk.
    static const QRegularExpression elsewhere(
            QStringLiteral("<link\\b[^>]*>|@import[^;]*;?|\\bbackground\\s*=\\s*(\"[^\"]*\"|'[^']*'|[^\\s>]*)"
                           "|url\\s*\\([^)]*\\)"),
            QRegularExpression::CaseInsensitiveOption);
    html.replace(elsewhere, QString());

    QHash<QString, qsizetype> places;
    for (qsizetype i = 0; i < pictures.size(); ++i)
        places.insert(pictureId(pictures.at(i).id), i);

    QTextDocument document;
    document.setHtml(html);

    // Every picture: the mail's own get their address and size, the others
    // are left out.
    struct Change
    {
        int start;
        int length;
        QTextImageFormat format;
        bool keep;
    };
    QList<Change> changes;
    for (QTextBlock block = document.begin(); block.isValid(); block = block.next()) {
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            if (!fragment.charFormat().isImageFormat())
                continue;
            QTextImageFormat format = fragment.charFormat().toImageFormat();
            const QUrl source(format.name());
            const qsizetype place = source.scheme().compare(QLatin1String("cid"), Qt::CaseInsensitive)
                            ? -1 : places.value(pictureId(source.path(QUrl::FullyDecoded)), -1);
            QSize natural;
            if (place >= 0) {
                QByteArray content = pictures.at(place).content;
                QBuffer buffer(&content);
                natural = QImageReader(&buffer).size();
            }
            const bool keep = natural.isValid() && !natural.isEmpty();
            if (keep) {
                // The size the page asks for, or else its own, in the same shape.
                const qreal wide = format.width(), high = format.height();
                const qreal width = wide > 0 ? wide
                                    : high > 0 ? natural.width() * high / natural.height()
                                               : natural.width();
                format.setWidth(width);
                format.setHeight(high > 0 ? high : natural.height() * width / natural.width());
                format.setName(prefix + QString::number(place));
            }
            changes.append({fragment.position(), fragment.length(), format, keep});
        }
    }
    for (auto change = changes.crbegin(); change != changes.crend(); ++change) {
        QTextCursor cursor(&document);
        cursor.setPosition(change->start);
        cursor.setPosition(change->start + change->length, QTextCursor::KeepAnchor);
        if (change->keep)
            cursor.setCharFormat(change->format);
        else
            cursor.removeSelectedText();
    }

    if (!attachments.isEmpty()) {
        QTextCursor cursor(&document);
        cursor.movePosition(QTextCursor::End);
        cursor.insertBlock(QTextBlockFormat(), QTextCharFormat());
        cursor.insertBlock();
        cursor.insertText(QStringLiteral("Attached: ") + attachments.join(QStringLiteral(", ")));
    }

    QString result = document.toHtml();
    // The page takes the letters of Emails, not those of the document.
    static const QRegularExpression body(QStringLiteral("<body\\b[^>]*>"));
    result.replace(body, QStringLiteral("<body>"));
    // Whatever Qt may still point to that is not the mail's own picture.
    static const QRegularExpression leftover(
            QStringLiteral("\\bbackground(-image)?\\s*[=:]\\s*(\"[^\"]*\"|'[^']*'|[^\\s;>]*)"),
            QRegularExpression::CaseInsensitiveOption);
    result.replace(leftover, QString());
    result.replace(elsewhere, QString());
    const QRegularExpression foreign(QStringLiteral("<img\\b(?![^>]*\\bsrc=\"%1)[^>]*>")
                                             .arg(QRegularExpression::escape(prefix)),
                                     QRegularExpression::CaseInsensitiveOption);
    result.replace(foreign, QString());
    return result;
}

QString Mime::fitted(const QString &page, int width)
{
    if (width <= 0)
        return page;
    static const QRegularExpression picture(QStringLiteral("<img\\b[^>]*>"));
    static const QRegularExpression wide(QStringLiteral("\\bwidth=\"([0-9.]+)\""));
    static const QRegularExpression high(QStringLiteral("\\bheight=\"([0-9.]+)\""));
    QString result;
    qsizetype at = 0;
    auto found = picture.globalMatch(page);
    while (found.hasNext()) {
        const auto match = found.next();
        QString tag = match.captured();
        const auto w = wide.match(tag);
        const auto h = high.match(tag);
        const qreal shown = w.captured(1).toDouble();
        if (shown > width) {
            tag.replace(w.capturedStart(1), w.capturedLength(1), QString::number(width));
            const auto h2 = high.match(tag);
            if (h2.hasMatch())
                tag.replace(h2.capturedStart(1), h2.capturedLength(1),
                            QString::number(qRound(h.captured(1).toDouble() * width / shown)));
        }
        result += page.mid(at, match.capturedStart() - at) + tag;
        at = match.capturedEnd();
    }
    if (at == 0)
        return page;
    return result + page.mid(at);
}

QString Mime::kind(const QString &name)
{
    return QMimeDatabase().mimeTypeForFile(name, QMimeDatabase::MatchExtension).name();
}

QByteArray Mime::compose(const QString &from, const QStringList &to, const QString &subject,
                         const QString &text, const QString &inReplyTo,
                         const QList<Attachment> &files)
{
    QByteArray message;
    message += "From: <" + from.toUtf8() + ">\r\n";
    message += "To: " + to.join(QStringLiteral(",\r\n ")).toUtf8() + "\r\n";
    message += "Subject: " + coded(oneLine(subject)) + "\r\n";
    message += "Date: " + QDateTime::currentDateTime().toString(Qt::RFC2822Date).toLatin1() + "\r\n";
    message += "Message-ID: <" + QUuid::createUuid().toByteArray(QUuid::WithoutBraces) + "@"
               + from.section(QLatin1Char('@'), 1).toUtf8() + ">\r\n";
    const QString answered = oneLine(inReplyTo);
    if (!answered.isEmpty()) {
        message += "In-Reply-To: " + answered.toUtf8() + "\r\n";
        message += "References: " + answered.toUtf8() + "\r\n";
    }
    message += "MIME-Version: 1.0\r\n";
    const QByteArray boundary = "albatross-" + QUuid::createUuid().toByteArray(QUuid::WithoutBraces);
    if (!files.isEmpty())
        message += "Content-Type: multipart/mixed; boundary=\"" + boundary + "\"\r\n\r\n--"
                   + boundary + "\r\n";
    message += "Content-Type: text/plain; charset=utf-8\r\n"
               "Content-Transfer-Encoding: base64\r\n\r\n";
    QString lines = text;
    lines.remove(QLatin1Char('\r'));
    lines.replace(QLatin1Char('\n'), QLatin1String("\r\n"));
    appendBase64(message, lines.toUtf8());
    if (files.isEmpty())
        return message;
    for (const Attachment &file : files) {
        // The name twice: as the standard wants it, and as older programs read it.
        QString name = oneLine(file.name);
        name.remove(QLatin1Char('"'));
        name.remove(QLatin1Char('\\'));
        message += "--" + boundary + "\r\nContent-Type: " + kind(name).toLatin1()
                   + ";\r\n name=\"" + coded(name)
                   + "\"\r\nContent-Transfer-Encoding: base64\r\n"
                     "Content-Disposition: attachment;\r\n filename*=UTF-8''"
                   + QUrl::toPercentEncoding(name) + "\r\n\r\n";
        appendBase64(message, file.content);
    }
    message += "--" + boundary + "--\r\n";
    return message;
}
