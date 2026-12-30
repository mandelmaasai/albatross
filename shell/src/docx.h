#pragma once

#include <QByteArray>
#include <QList>
#include <QVariantList>

class QTextDocument;

// A table or a picture, as InkObjects::Kind.
using InkObjectKind = int;

// Inks documents as DOCX files. What Inks can make is kept: bold, italic,
// underline, font and size, alignment, lists, links and pictures. From files
// made by other programs, what Inks cannot show is left out.
namespace Docx {

// The tables, each as {anchor, x, rows, columns, cells}, where the cells are
// {row, column, text, shown}, and the pictures, {anchor, x, width, height, source},
// where source is the picture as a data URL. Each has a paragraph of its own in the
// text (inkobjects.h), whose anchor it has, and is written there; one without an
// anchor is put before the paragraph at its y, measured from the top of the text.
// They are written twice: as ordinary tables and pictures, which other programs
// show; and exactly, in the order of the text, which only Albatross reads.
// With numberedHeadings the titles are numbered 1, 1.1, 1.1.1 and so on, as Word does it,
// and every page has its number at the bottom right.
QByteArray write(const QTextDocument &document, const QVariantList &tables = {},
                 const QVariantList &images = {}, bool numberedHeadings = false);
// Whether the titles of a file are numbered.
bool numberedHeadings(const QByteArray &bytes);
// The tables in a file that Albatross wrote, checked and limited, in the order
// of the text. Nothing from another program.
QVariantList tables(const QByteArray &bytes);
// The same for the pictures.
QVariantList images(const QByteArray &bytes);
// Where a table or a picture that Albatross keeps comes in the text.
struct Place
{
    InkObjectKind kind;
    // The number of the paragraph that it comes before.
    int before;
};
// Fills an empty document. Returns false if this is not a DOCX file. The default
// font of the document is taken as the one that needs no formatting. The tables
// and pictures that Albatross keeps are not in the text; where they come is put
// in places, in order.
bool read(const QByteArray &bytes, QTextDocument *document, QList<Place> *places = nullptr);
bool madeByAlbatross(const QByteArray &bytes);

} // namespace Docx
