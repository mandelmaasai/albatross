#include "xlsx.h"
#include "office.h"

#include <QColor>
#include <QDate>
#include <QHash>
#include <QRegularExpression>

#include <cmath>
#include <functional>

namespace {

const auto sheetSpace = QStringLiteral("http://schemas.openxmlformats.org/spreadsheetml/2006/main");
const auto linkSpace = QStringLiteral("http://schemas.openxmlformats.org/officeDocument/2006/relationships");
const auto typeBase = QStringLiteral("application/vnd.openxmlformats-officedocument.spreadsheetml.");
const auto standardFamily = QStringLiteral("Arial");
constexpr int standardSize = 12;

QString letters(int column)
{
    QString name;
    for (int rest = column; rest >= 0; rest = rest / 26 - 1)
        name.prepend(QChar(u'A' + rest % 26));
    return name;
}

// Changes the parts of a formula that are not inside quotes.
QString outsideQuotes(const QString &formula, const std::function<QString(const QString &)> &change)
{
    QString result;
    qsizetype start = 0;
    bool quoted = false;
    for (qsizetype i = 0; i <= formula.size(); ++i) {
        if (i < formula.size() && formula.at(i) != u'"')
            continue;
        const QString part = formula.mid(start, i - start);
        result += quoted ? part : change(part);
        if (i < formula.size())
            result += u'"';
        quoted = !quoted;
        start = i + 1;
    }
    return result;
}

// As it is written in the file: Excel wants commas, capitals and a prefix on
// newer functions.
QString toFile(const QString &formula)
{
    return outsideQuotes(formula, [](const QString &part) {
        static const QRegularExpression concat(QStringLiteral("\\bCONCAT(?=\\s*\\()"));
        QString result = part.toUpper().replace(u';', u',');
        return result.replace(concat, QStringLiteral("_xlfn.CONCAT"));
    });
}

// Moves the cells that a shared formula points at, except those fixed with $.
QString moved(const QString &formula, int down, int across)
{
    return outsideQuotes(formula, [down, across](const QString &part) {
        static const QRegularExpression reference(QStringLiteral(
                "(?<![A-Za-z0-9_!.])(\\$?)([A-Za-z]{1,3})(\\$?)([0-9]+)(?![A-Za-z0-9_(!])"));
        QString result;
        qsizetype copied = 0;
        auto matches = reference.globalMatch(part);
        while (matches.hasNext()) {
            const auto match = matches.next();
            int column = 0;
            for (const QChar c : match.captured(2))
                column = column * 26 + c.toUpper().unicode() - 'A' + 1;
            column += match.captured(1).isEmpty() ? across : 0;
            const int row = match.captured(4).toInt() + (match.captured(3).isEmpty() ? down : 0);
            result += part.mid(copied, match.capturedStart() - copied);
            if (column < 1 || row < 1)
                result += QStringLiteral("#REF!");
            else
                result += match.captured(1) + letters(column - 1) + match.captured(3)
                        + QString::number(row);
            copied = match.capturedEnd();
        }
        return result + part.mid(copied);
    });
}

// Whether the text can be kept as a number without changing: not so for numbers
// that start with 0 or +, such as telephone numbers, or that are very long.
bool isNumber(const QString &text, double *number)
{
    static const QRegularExpression pattern(
            QStringLiteral("^\\s*-?((0|[1-9]\\d*)([.,]\\d*)?|[.,]\\d+)\\s*$"));
    if (!pattern.match(text).hasMatch())
        return false;
    int digits = 0;
    for (const QChar c : text)
        digits += c.isDigit();
    if (digits > 15)
        return false;
    *number = text.trimmed().replace(u',', u'.').toDouble();
    return true;
}

QString errorInFile(const QString &code)
{
    if (code == QLatin1String("#DIV/0"))
        return QStringLiteral("#DIV/0!");
    if (code == QLatin1String("#REF"))
        return QStringLiteral("#REF!");
    if (code == QLatin1String("#NAME"))
        return QStringLiteral("#NAME?");
    if (code == QLatin1String("#N/A"))
        return code;
    return QStringLiteral("#VALUE!");
}

QString keyOf(const CellFormat &format)
{
    return QStringLiteral("%1%2%3 %4 %5 %6 %7 %8").arg(int(format.bold)).arg(int(format.italic))
            .arg(int(format.underline)).arg(format.alignment).arg(format.size).arg(format.family,
                                                                                   format.color, format.fill);
}

QByteArray styleSheet(const QList<CellFormat> &formats)
{
    return Office::xml([&formats](QXmlStreamWriter &writer) {
        auto value = [&writer](const char *name, const QString &text) {
            writer.writeEmptyElement(QLatin1String(name));
            writer.writeAttribute(QStringLiteral("val"), text);
        };
        auto counted = [&writer](const char *name, qsizetype count) {
            writer.writeStartElement(QLatin1String(name));
            writer.writeAttribute(QStringLiteral("count"), QString::number(count));
        };
        auto xf = [&writer](int font, bool base, int fill = 0) {
            writer.writeStartElement(QStringLiteral("xf"));
            writer.writeAttribute(QStringLiteral("numFmtId"), QStringLiteral("0"));
            writer.writeAttribute(QStringLiteral("fontId"), QString::number(font));
            writer.writeAttribute(QStringLiteral("fillId"), QString::number(fill));
            writer.writeAttribute(QStringLiteral("borderId"), QStringLiteral("0"));
            if (!base)
                writer.writeAttribute(QStringLiteral("xfId"), QStringLiteral("0"));
        };

        writer.writeStartElement(QStringLiteral("styleSheet"));
        writer.writeDefaultNamespace(sheetSpace);

        // Font and style 0 are the usual ones, then one for each format.
        counted("fonts", formats.size() + 1);
        QList<CellFormat> all = formats;
        all.prepend(CellFormat());
        for (const CellFormat &format : std::as_const(all)) {
            writer.writeStartElement(QStringLiteral("font"));
            if (format.bold)
                writer.writeEmptyElement(QStringLiteral("b"));
            if (format.italic)
                writer.writeEmptyElement(QStringLiteral("i"));
            if (format.underline)
                writer.writeEmptyElement(QStringLiteral("u"));
            value("sz", QString::number(format.size > 0 ? format.size : standardSize));
            if (!format.color.isEmpty()) {
                writer.writeEmptyElement(QStringLiteral("color"));
                writer.writeAttribute(QStringLiteral("rgb"), QStringLiteral("FF") + format.color.mid(1).toUpper());
            }
            value("name", format.family.isEmpty() ? standardFamily : Office::clean(format.family));
            writer.writeEndElement();
        }
        writer.writeEndElement();

        // The two that every file has, then each colour behind cells once.
        QStringList fills;
        for (const CellFormat &format : formats) {
            if (!format.fill.isEmpty() && !fills.contains(format.fill))
                fills << format.fill;
        }
        counted("fills", fills.size() + 2);
        for (const char *pattern : {"none", "gray125"}) {
            writer.writeStartElement(QStringLiteral("fill"));
            writer.writeEmptyElement(QStringLiteral("patternFill"));
            writer.writeAttribute(QStringLiteral("patternType"), QLatin1String(pattern));
            writer.writeEndElement();
        }
        for (const QString &fill : std::as_const(fills)) {
            writer.writeStartElement(QStringLiteral("fill"));
            writer.writeStartElement(QStringLiteral("patternFill"));
            writer.writeAttribute(QStringLiteral("patternType"), QStringLiteral("solid"));
            writer.writeEmptyElement(QStringLiteral("fgColor"));
            writer.writeAttribute(QStringLiteral("rgb"), QStringLiteral("FF") + fill.mid(1).toUpper());
            writer.writeEmptyElement(QStringLiteral("bgColor"));
            writer.writeAttribute(QStringLiteral("indexed"), QStringLiteral("64"));
            writer.writeEndElement();
            writer.writeEndElement();
        }
        writer.writeEndElement();
        counted("borders", 1);
        writer.writeEmptyElement(QStringLiteral("border"));
        writer.writeEndElement();
        counted("cellStyleXfs", 1);
        xf(0, true);
        writer.writeEndElement();
        writer.writeEndElement();

        counted("cellXfs", formats.size() + 1);
        xf(0, false);
        writer.writeEndElement();
        for (int i = 0; i < formats.size(); ++i) {
            const CellFormat &format = formats.at(i);
            const int fill = format.fill.isEmpty() ? 0 : int(fills.indexOf(format.fill)) + 2;
            xf(i + 1, false, fill);
            writer.writeAttribute(QStringLiteral("applyFont"), QStringLiteral("1"));
            if (fill != 0)
                writer.writeAttribute(QStringLiteral("applyFill"), QStringLiteral("1"));
            if (format.alignment != 0) {
                writer.writeAttribute(QStringLiteral("applyAlignment"), QStringLiteral("1"));
                writer.writeEmptyElement(QStringLiteral("alignment"));
                writer.writeAttribute(QStringLiteral("horizontal"),
                        format.alignment == Qt::AlignRight ? QStringLiteral("right")
                        : format.alignment == Qt::AlignHCenter ? QStringLiteral("center")
                                                               : QStringLiteral("left"));
            }
            writer.writeEndElement();
        }
        writer.writeEndElement();
        writer.writeEndElement();
    });
}

// ---- Reading ----

bool is(const QXmlStreamReader &reader, const char *name)
{
    return reader.name() == QLatin1String(name);
}

// The text of an element with <t> parts in it, without the phonetic guides.
QString textIn(QXmlStreamReader &reader)
{
    QString text;
    for (int open = 1; open > 0 && !reader.atEnd();) {
        const auto token = reader.readNext();
        if (token == QXmlStreamReader::EndElement) {
            --open;
        } else if (token == QXmlStreamReader::StartElement) {
            if (is(reader, "t"))
                text += reader.readElementText();
            else if (is(reader, "rPh"))
                reader.skipCurrentElement();
            else
                ++open;
        }
    }
    return text;
}

enum class Shows { Number, Date, Time, Both };

Shows showsAs(int format, const QString &code)
{
    if (format >= 14 && format <= 17)
        return Shows::Date;
    if (format == 22)
        return Shows::Both;
    if ((format >= 18 && format <= 21) || (format >= 45 && format <= 47))
        return Shows::Time;
    static const QRegularExpression literal(QStringLiteral("\"[^\"]*\"|\\[[^\\]]*\\]|\\\\."));
    QString bare = code.toLower();
    bare.remove(literal);
    const bool date = bare.contains(u'y') || bare.contains(u'd');
    const bool time = bare.contains(u'h') || bare.contains(u's');
    return date ? (time ? Shows::Both : Shows::Date) : time ? Shows::Time : Shows::Number;
}

// A colour written as rgb="FFRRGGBB", as #rrggbb; colours of a theme or an
// index are left out, as is black, the usual colour of letters.
QString colorOf(const QXmlStreamReader &reader)
{
    const QString rgb = Office::attribute(reader, "rgb");
    if (rgb.size() != 8 && rgb.size() != 6)
        return QString();
    const QColor color = QColor::fromString(QLatin1Char('#') + rgb.right(6));
    if (!color.isValid() || color == Qt::black)
        return QString();
    return color.name();
}

struct Style
{
    CellFormat format;
    Shows shows = Shows::Number;
};

QList<Style> readStyles(const QByteArray &data)
{
    QHash<int, QString> codes;
    QList<CellFormat> fonts;
    QStringList fills;
    QList<Style> styles;
    QString usualFamily;
    int usualSize = 0;
    QXmlStreamReader reader(data);
    while (!reader.atEnd()) {
        if (reader.readNext() != QXmlStreamReader::StartElement)
            continue;
        if (is(reader, "numFmt")) {
            codes.insert(Office::attribute(reader, "numFmtId").toInt(),
                         Office::attribute(reader, "formatCode"));
        } else if (is(reader, "fonts")) {
            while (reader.readNextStartElement()) {
                CellFormat font;
                while (reader.readNextStartElement()) {
                    const QString value = Office::attribute(reader, "val");
                    const bool on = value != QLatin1String("0") && value != QLatin1String("none")
                            && value != QLatin1String("false");
                    if (is(reader, "b"))
                        font.bold = on;
                    else if (is(reader, "i"))
                        font.italic = on;
                    else if (is(reader, "u"))
                        font.underline = on;
                    else if (is(reader, "sz"))
                        font.size = qBound(0, qRound(value.toDouble()), 400);
                    else if (is(reader, "name"))
                        font.family = value;
                    else if (is(reader, "color"))
                        font.color = colorOf(reader);
                    reader.skipCurrentElement();
                }
                // The first font is the usual one, which needs no formatting.
                if (fonts.isEmpty()) {
                    usualFamily = font.family;
                    usualSize = font.size;
                }
                if (font.family == usualFamily)
                    font.family.clear();
                if (font.size == usualSize)
                    font.size = 0;
                fonts << font;
            }
        } else if (is(reader, "fills")) {
            // Only plain colours: patterns and gradients are left out.
            while (reader.readNextStartElement()) {
                QString color;
                while (reader.readNextStartElement()) {
                    const bool solid = is(reader, "patternFill")
                            && Office::attribute(reader, "patternType") == QLatin1String("solid");
                    while (reader.readNextStartElement()) {
                        if (solid && is(reader, "fgColor"))
                            color = colorOf(reader);
                        reader.skipCurrentElement();
                    }
                }
                fills << color;
            }
        } else if (is(reader, "cellXfs")) {
            while (reader.readNextStartElement()) {
                Style style;
                style.format = fonts.value(Office::attribute(reader, "fontId").toInt());
                style.format.fill = fills.value(Office::attribute(reader, "fillId").toInt());
                const int number = Office::attribute(reader, "numFmtId").toInt();
                style.shows = showsAs(number, codes.value(number));
                while (reader.readNextStartElement()) {
                    if (is(reader, "alignment")) {
                        const QString across = Office::attribute(reader, "horizontal");
                        style.format.alignment = across == QLatin1String("left") ? int(Qt::AlignLeft)
                                : across == QLatin1String("right") ? int(Qt::AlignRight)
                                : across == QLatin1String("center") ? int(Qt::AlignHCenter) : 0;
                    }
                    reader.skipCurrentElement();
                }
                styles << style;
            }
        }
    }
    return styles;
}

QString numberText(double number)
{
    // Excel writes all the digits, also those that are only rounding.
    const double rounded = QString::number(number, 'g', 15).toDouble();
    return QString::number(rounded, 'f', QLocale::FloatingPointShortest);
}

QString shownAs(Shows shows, double number)
{
    if (shows == Shows::Number || number < 0 || number > 2958465)
        return numberText(number);
    const QDate date = QDate(1899, 12, 30).addDays(qint64(std::floor(number)));
    const int minutes = qRound((number - std::floor(number)) * 24 * 60) % (24 * 60);
    const QString time = QStringLiteral("%1:%2").arg(minutes / 60, 2, 10, QLatin1Char('0'))
            .arg(minutes % 60, 2, 10, QLatin1Char('0'));
    if (shows == Shows::Time)
        return time;
    const QString day = date.toString(Qt::ISODate);
    return shows == Shows::Both ? day + u' ' + time : day;
}

// "B12" as row 11 and column 1.
bool position(const QString &name, int *row, int *column)
{
    int at = 0;
    int across = 0;
    while (at < name.size() && at < 3 && name.at(at).isLetter())
        across = across * 26 + name.at(at++).toUpper().unicode() - 'A' + 1;
    bool number = false;
    const int down = name.mid(at).toInt(&number);
    if (at == 0 || !number || down < 1)
        return false;
    *row = down - 1;
    *column = across - 1;
    return true;
}

} // namespace

QByteArray Xlsx::write(const QList<Cell> &cells)
{
    QList<CellFormat> formats;
    QHash<QString, int> numbers;
    int columns = 0;
    for (const Cell &cell : cells) {
        columns = std::max(columns, cell.column + 1);
        if (cell.format.isPlain() || numbers.contains(keyOf(cell.format)))
            continue;
        formats << cell.format;
        numbers.insert(keyOf(cell.format), int(formats.size()));
    }

    const QByteArray sheet = Office::xml([&](QXmlStreamWriter &writer) {
        writer.writeStartElement(QStringLiteral("worksheet"));
        writer.writeDefaultNamespace(sheetSpace);
        writer.writeEmptyElement(QStringLiteral("sheetFormatPr"));
        writer.writeAttribute(QStringLiteral("defaultRowHeight"), QStringLiteral("16"));
        if (columns > 0) {
            writer.writeStartElement(QStringLiteral("cols"));
            writer.writeEmptyElement(QStringLiteral("col"));
            writer.writeAttribute(QStringLiteral("min"), QStringLiteral("1"));
            writer.writeAttribute(QStringLiteral("max"), QString::number(columns));
            // As wide as in Cells.
            writer.writeAttribute(QStringLiteral("width"), QStringLiteral("16"));
            writer.writeAttribute(QStringLiteral("customWidth"), QStringLiteral("1"));
            writer.writeEndElement();
        }
        writer.writeStartElement(QStringLiteral("sheetData"));
        int row = -1;
        for (const Cell &cell : cells) {
            if (cell.row != row) {
                if (row >= 0)
                    writer.writeEndElement();
                row = cell.row;
                writer.writeStartElement(QStringLiteral("row"));
                writer.writeAttribute(QStringLiteral("r"), QString::number(row + 1));
            }
            writer.writeStartElement(QStringLiteral("c"));
            writer.writeAttribute(QStringLiteral("r"),
                                  letters(cell.column) + QString::number(cell.row + 1));
            if (!cell.format.isPlain())
                writer.writeAttribute(QStringLiteral("s"),
                                      QString::number(numbers.value(keyOf(cell.format))));
            double number = 0;
            auto type = [&writer](const char *name) {
                writer.writeAttribute(QStringLiteral("t"), QLatin1String(name));
            };
            auto value = [&writer](const QString &text) {
                writer.writeTextElement(QStringLiteral("v"), Office::clean(text));
            };
            const bool isTrue = cell.text.compare(QLatin1String("TRUE"), Qt::CaseInsensitive) == 0;
            if (cell.text.isEmpty()) {
                // Only formatted.
            } else if (cell.text.startsWith(u'=')) {
                if (cell.result == Cell::Text)
                    type("str");
                else if (cell.result == Cell::Boolean)
                    type("b");
                else if (cell.result == Cell::Error)
                    type("e");
                writer.writeTextElement(QStringLiteral("f"),
                                        Office::clean(toFile(cell.text.mid(1))));
                if (cell.result == Cell::Error)
                    value(errorInFile(cell.value));
                else if (cell.result == Cell::Boolean)
                    value(cell.value == QLatin1String("TRUE") ? QStringLiteral("1")
                                                              : QStringLiteral("0"));
                else
                    value(cell.value);
            } else if (isNumber(cell.text, &number)) {
                value(QString::number(number, 'g', 17));
            } else if (isTrue
                       || cell.text.compare(QLatin1String("FALSE"), Qt::CaseInsensitive) == 0) {
                type("b");
                value(isTrue ? QStringLiteral("1") : QStringLiteral("0"));
            } else {
                type("inlineStr");
                writer.writeStartElement(QStringLiteral("is"));
                writer.writeStartElement(QStringLiteral("t"));
                writer.writeAttribute(QStringLiteral("xml:space"), QStringLiteral("preserve"));
                writer.writeCharacters(Office::clean(
                        cell.text.startsWith(QLatin1String("'=")) ? cell.text.mid(1) : cell.text));
                writer.writeEndElement();
                writer.writeEndElement();
            }
            writer.writeEndElement();
        }
        if (row >= 0)
            writer.writeEndElement();
        writer.writeEndElement();
        writer.writeEndElement();
    });

    const QByteArray workbook = Office::xml([](QXmlStreamWriter &writer) {
        writer.writeStartElement(QStringLiteral("workbook"));
        writer.writeDefaultNamespace(sheetSpace);
        writer.writeNamespace(linkSpace, QStringLiteral("r"));
        writer.writeStartElement(QStringLiteral("sheets"));
        writer.writeEmptyElement(QStringLiteral("sheet"));
        writer.writeAttribute(QStringLiteral("name"), QStringLiteral("Sheet1"));
        writer.writeAttribute(QStringLiteral("sheetId"), QStringLiteral("1"));
        writer.writeAttribute(linkSpace, QStringLiteral("id"), QStringLiteral("rId1"));
        writer.writeEndElement();
        writer.writeEmptyElement(QStringLiteral("calcPr"));
        writer.writeAttribute(QStringLiteral("fullCalcOnLoad"), QStringLiteral("1"));
        writer.writeEndElement();
    });

    const QByteArray relations = Office::xml([](QXmlStreamWriter &writer) {
        writer.writeStartElement(QStringLiteral("Relationships"));
        writer.writeDefaultNamespace(
                QStringLiteral("http://schemas.openxmlformats.org/package/2006/relationships"));
        const std::pair<const char *, const char *> targets[] = {
            {"worksheet", "worksheets/sheet1.xml"}, {"styles", "styles.xml"}};
        int id = 0;
        for (const auto &[type, target] : targets) {
            writer.writeEmptyElement(QStringLiteral("Relationship"));
            writer.writeAttribute(QStringLiteral("Id"), QStringLiteral("rId%1").arg(++id));
            writer.writeAttribute(QStringLiteral("Type"), linkSpace + u'/' + QLatin1String(type));
            writer.writeAttribute(QStringLiteral("Target"), QLatin1String(target));
        }
        writer.writeEndElement();
    });

    return Office::package(
            {{QStringLiteral("xl/workbook.xml"), workbook},
             {QStringLiteral("xl/_rels/workbook.xml.rels"), relations},
             {QStringLiteral("xl/styles.xml"), styleSheet(formats)},
             {QStringLiteral("xl/worksheets/sheet1.xml"), sheet}},
            QStringLiteral("xl/workbook.xml"),
            {{QStringLiteral("/xl/workbook.xml"), typeBase + QStringLiteral("sheet.main+xml")},
             {QStringLiteral("/xl/styles.xml"), typeBase + QStringLiteral("styles+xml")},
             {QStringLiteral("/xl/worksheets/sheet1.xml"), typeBase + QStringLiteral("worksheet+xml")}});
}

bool Xlsx::read(const QByteArray &bytes, int mostRows, int mostColumns, Sheet *sheet)
{
    const Zip::Reader zip(bytes);
    const QString main = Office::mainPart(zip, QStringLiteral("xl/workbook.xml"));
    const auto relations = Office::relations(zip, main);

    QString chosen;
    int sheets = 0;
    QXmlStreamReader workbook(zip.read(main));
    while (!workbook.atEnd()) {
        if (workbook.readNext() != QXmlStreamReader::StartElement || !is(workbook, "sheet"))
            continue;
        ++sheets;
        // The first sheet that is not hidden.
        if (chosen.isEmpty() && Office::attribute(workbook, "state").isEmpty()) {
            for (const QXmlStreamAttribute &attribute : workbook.attributes()) {
                if (attribute.name() == QLatin1String("id"))
                    chosen = relations.value(attribute.value().toString()).target;
            }
        }
    }

    QStringList strings;
    QList<Style> styles;
    for (const Office::Relation &relation : relations) {
        if (relation.external)
            continue;
        if (relation.type == QLatin1String("styles")) {
            styles = readStyles(zip.read(relation.target));
        } else if (relation.type == QLatin1String("sharedStrings")) {
            const QByteArray data = zip.read(relation.target);
            if (data.isNull())
                return false;
            QXmlStreamReader reader(data);
            while (!reader.atEnd()) {
                if (reader.readNext() == QXmlStreamReader::StartElement && is(reader, "si"))
                    strings << textIn(reader);
            }
        }
    }

    const QByteArray data = zip.read(chosen);
    if (data.isNull())
        return false;
    sheet->moreSheets = sheets > 1;

    struct Shared
    {
        QString formula;
        int row;
        int column;
    };
    QHash<QString, Shared> shared;
    QXmlStreamReader reader(data);
    int row = -1;
    int column = -1;
    while (!reader.atEnd()) {
        if (reader.readNext() != QXmlStreamReader::StartElement)
            continue;
        if (is(reader, "row")) {
            const int number = Office::attribute(reader, "r").toInt();
            row = number > 0 ? number - 1 : row + 1;
            column = -1;
            continue;
        }
        if (!is(reader, "c"))
            continue;
        if (!position(Office::attribute(reader, "r"), &row, &column))
            ++column;
        const QString type = Office::attribute(reader, "t");
        const Style style = styles.value(Office::attribute(reader, "s").toInt());
        QString formula;
        QString value;
        bool hasValue = false;
        while (reader.readNextStartElement()) {
            if (is(reader, "v")) {
                value = reader.readElementText();
                hasValue = true;
            } else if (is(reader, "is")) {
                value = textIn(reader);
                hasValue = true;
            } else if (is(reader, "f")) {
                const QString kind = Office::attribute(reader, "t");
                const QString group = Office::attribute(reader, "si");
                const QString written = reader.readElementText();
                if (kind == QLatin1String("shared") && !written.isEmpty()) {
                    shared.insert(group, {written, row, column});
                    formula = written;
                } else if (kind == QLatin1String("shared") && shared.contains(group)) {
                    const Shared &first = shared[group];
                    formula = moved(first.formula, row - first.row, column - first.column);
                } else if (kind != QLatin1String("dataTable")) {
                    formula = written;
                }
            } else {
                reader.skipCurrentElement();
            }
        }

        Cell cell;
        cell.row = row;
        cell.column = column;
        cell.format = style.format;
        if (!formula.isEmpty()) {
            formula.remove(QLatin1String("_xlfn."));
            cell.text = u'=' + formula;
        } else if (!hasValue) {
            cell.text.clear();
        } else if (type == QLatin1String("s")) {
            cell.text = strings.value(value.toInt());
        } else if (type == QLatin1String("b")) {
            cell.text = value == QLatin1String("1") ? QStringLiteral("TRUE") : QStringLiteral("FALSE");
        } else if (type == QLatin1String("str") || type == QLatin1String("inlineStr")
                   || type == QLatin1String("e") || type == QLatin1String("d")) {
            cell.text = value;
        } else {
            bool number = false;
            const double n = value.toDouble(&number);
            cell.text = number ? shownAs(style.shows, n) : value;
        }
        // A text must not turn into a formula.
        if (formula.isEmpty() && cell.text.startsWith(u'='))
            cell.text.prepend(u'\'');

        if (cell.text.isEmpty() && cell.format.isPlain())
            continue;
        if (row >= mostRows || column >= mostColumns) {
            // Formatting far out is left behind, but never what is in a cell.
            if (cell.text.isEmpty())
                continue;
            sheet->tooBig = true;
            return true;
        }
        sheet->cells << cell;
    }
    return !reader.hasError();
}

bool Xlsx::madeByAlbatross(const QByteArray &bytes)
{
    return Office::madeByAlbatross(Zip::Reader(bytes));
}
