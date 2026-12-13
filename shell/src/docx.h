#pragma once

#include <QByteArray>

class QTextDocument;

// Inks documents as DOCX files. What Inks can make is kept: bold, italic,
// underline, font and size, alignment, lists, links and pictures. From files
// made by other programs, what Inks cannot show is left out.
namespace Docx {

QByteArray write(const QTextDocument &document);
// Fills an empty document. Returns false if this is not a DOCX file. The default
// font of the document is taken as the one that needs no formatting.
bool read(const QByteArray &bytes, QTextDocument *document);
bool madeByAlbatross(const QByteArray &bytes);

} // namespace Docx
