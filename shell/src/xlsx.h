#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

// How the text in a cell looks. Nothing set means as usual.
struct CellFormat
{
    bool bold = false;
    bool italic = false;
    bool underline = false;
    // 0 for numbers to the right and text to the left, else a Qt::Alignment.
    int alignment = 0;
    // In points, or 0.
    int size = 0;
    QString family;
    // The colour of the letters and behind the cell, as #rrggbb, or empty for the usual.
    QString color;
    QString fill;

    bool isPlain() const { return *this == CellFormat(); }
    bool operator==(const CellFormat &other) const
    {
        return bold == other.bold && italic == other.italic && underline == other.underline
                && alignment == other.alignment && size == other.size && family == other.family
                && color == other.color && fill == other.fill;
    }
};

// Spreadsheets as XLSX files: the first sheet, with values, formulas and the
// formatting that Cells has.
namespace Xlsx {

struct Cell
{
    enum Result { Number, Text, Boolean, Error };

    int row = 0;
    int column = 0;
    // As typed. A formula starts with "=". A text that does, starts with "'=".
    QString text;
    CellFormat format;
    // What a formula amounts to, for programs that do not work it out.
    Result result = Number;
    QString value;
};

struct Sheet
{
    QList<Cell> cells;
    bool moreSheets = false;
    bool tooBig = false;
};

// The cells must be sorted by row and then column.
QByteArray write(const QList<Cell> &cells);
// Returns false if this is not an XLSX file.
bool read(const QByteArray &bytes, int mostRows, int mostColumns, Sheet *sheet);
bool madeByAlbatross(const QByteArray &bytes);

} // namespace Xlsx
