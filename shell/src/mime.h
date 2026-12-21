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
