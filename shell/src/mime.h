#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>

// The form e-mail is written in: what Robin Email needs to read and write it.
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

// A plain text message, ready to be sent.
QByteArray compose(const QString &from, const QStringList &to, const QString &subject,
                   const QString &text, const QString &inReplyTo);

} // namespace Mime
