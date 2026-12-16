#pragma once

#include <QByteArray>
#include <QVariantList>

class QTextDocument;

// Inks documents as DOCX files. What Inks can make is kept: bold, italic,
// underline, font and size, alignment, lists, links and pictures. From files
// made by other programs, what Inks cannot show is left out.
namespace Docx {

// The tables float over the page, each as {x, y, rows, columns, cells}, where the
// cells are {row, column, text, shown} and y is measured from the top of the
// text. They are written twice: as ordinary tables, where the text is that
// near them, which other programs show; and exactly, which only Albatross reads.
// The pictures that float over the page are {x, y, width, height, source}, where
// source is the picture as a data URL, and are kept in the same way.
// With numberedHeadings the titles are numbered 1, 1.1, 1.1.1 and so on, as Word does it,
// and every page has its number at the bottom right.
QByteArray write(const QTextDocument &document, const QVariantList &tables = {},
                 const QVariantList &images = {}, bool numberedHeadings = false);
// Whether the titles of a file are numbered.
bool numberedHeadings(const QByteArray &bytes);
// The tables in a file that Albatross wrote, checked and limited. Nothing from
// another program.
QVariantList tables(const QByteArray &bytes);
// The same for the pictures that float.
QVariantList images(const QByteArray &bytes);
// Fills an empty document. Returns false if this is not a DOCX file. The default
// font of the document is taken as the one that needs no formatting.
bool read(const QByteArray &bytes, QTextDocument *document);
bool madeByAlbatross(const QByteArray &bytes);

} // namespace Docx
