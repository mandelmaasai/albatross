#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

// The form e-mail is written in: what Emails needs to read and write it.
namespace Mime {

// The header lines, with names in small letters.
QHash<QByteArray, QByteArray> headers(const QByteArray &message);

// A header value with its coded words, such as =?utf-8?B?...?=, spelled out.
QString text(const QByteArray &value);

// The name in "Name <address>", or else the address.
QString senderName(const QString &from);

// The addresses in a list such as "a@b.se, Name <c@d.se>". Empty if one of
// them is not an address.
QStringList addresses(const QString &list);

// The message as plain text. Pages are turned into text, so that nothing is
// ever fetched from the net to show a mail. Attachments are only named.
QString body(const QByteArray &message);

// Text as it is shown: without needless empty lines, and with the names of the attachments.
QString shown(QString text, const QStringList &attachments);

// A picture that comes in a mail, such as a logo, by its Content-ID.
struct Picture
{
    QString id;
    QByteArray content;
};

// A mail as a page: its formatting and the pictures that come in it. Empty
// html if the mail is only text.
struct Page
{
    QString html;
    QList<Picture> pictures;
};

// The page of a mail, made safe (see safePage). Pictures are shown at
// `prefix` followed by their place in the list.
Page page(const QByteArray &message, const QString &prefix);

// A page from a mail made safe to show: only the formatting that Qt draws
// itself, the mail's own pictures (cid:) at `prefix` and their place in
// `pictures`, and nothing that would be fetched from the net or the disk.
// Other pictures are left out. The attachments are named at the end.
QString safePage(QString html, const QList<Picture> &pictures, const QString &prefix,
                 const QStringList &attachments);

// The page with every picture made small enough for `width`.
QString fitted(const QString &page, int width);

// A file that goes with a mail.
struct Attachment
{
    QString name;
    QByteArray content;
};

// What kind of file it is, by its name, such as "application/pdf".
QString kind(const QString &name);

// A plain text message with the files that go with it, ready to be sent.
QByteArray compose(const QString &from, const QStringList &to, const QString &subject,
                   const QString &text, const QString &inReplyTo,
                   const QList<Attachment> &files = {});

} // namespace Mime
