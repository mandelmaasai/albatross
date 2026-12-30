#include "docx.h"
#include "headings.h"
#include "inkobjects.h"
#include "office.h"

#include <QBuffer>
#include <QColor>
#include <QAbstractTextDocumentLayout>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QUrl>

namespace {

const auto wordSpace = QStringLiteral("http://schemas.openxmlformats.org/wordprocessingml/2006/main");
const auto linkSpace = QStringLiteral("http://schemas.openxmlformats.org/officeDocument/2006/relationships");
const auto drawingSpace = QStringLiteral("http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing");
const auto graphicSpace = QStringLiteral("http://schemas.openxmlformats.org/drawingml/2006/main");
const auto pictureSpace = QStringLiteral("http://schemas.openxmlformats.org/drawingml/2006/picture");
const auto typeBase = QStringLiteral("application/vnd.openxmlformats-officedocument.wordprocessingml.");

// A pixel in the units of drawings.
constexpr int emu = 9525;
constexpr int maxImageWidth = 600;
constexpr int bulletList = 1;
// What the tables of Albatross are called, so that they are not read as text.
const char ownTable[] = "AlbatrossTable";
const char tablesPart[] = "word/albatross-tables.json";
// The paragraph that holds a picture which floats, for programs that do not know of that.
const char ownPicture[] = "AlbatrossImage";
const char imagesPart[] = "word/albatross-images.json";
constexpr int mostImages = 50;
constexpr int largestPicture = 4000;
constexpr int mostTables = 50;
constexpr int mostRows = 99;
constexpr int mostColumns = 26;
constexpr int usualColumn = 110;
constexpr int narrowestColumn = 50;
constexpr int widestColumn = 400;
// Twips, the width unit of Word, in a pixel.
constexpr int twips = 15;
// Where a paragraph's place in a list is kept while reading.
constexpr int numberProperty = QTextFormat::UserProperty + 1;
constexpr int levelProperty = QTextFormat::UserProperty + 2;

double defaultSize(const QTextDocument &document)
{
    const QFont font = document.defaultFont();
    if (font.pointSizeF() > 0)
        return font.pointSizeF();
    return font.pixelSize() > 0 ? font.pixelSize() * 0.75 : 12;
}

// The size in points that the text has been given, or 0.
double sizeOf(const QTextCharFormat &format, double standard)
{
    if (format.hasProperty(QTextFormat::FontPointSize))
        return format.fontPointSize();
    if (format.hasProperty(QTextFormat::FontPixelSize))
        return format.intProperty(QTextFormat::FontPixelSize) * 0.75;
    // Headings in pasted web pages.
    if (format.hasProperty(QTextFormat::FontSizeAdjustment)) {
        static const double factors[] = {0.7, 0.8, 1, 1.2, 1.5, 2, 2.4};
        const int step = qBound(-2, format.intProperty(QTextFormat::FontSizeAdjustment), 4);
        return standard * factors[step + 2];
    }
    return 0;
}

void element(QXmlStreamWriter &writer, const char *name, const QString &value = QString())
{
    writer.writeEmptyElement(QLatin1String(name));
    if (!value.isNull())
        writer.writeAttribute(QStringLiteral("w:val"), value);
}

void writeRunProperties(QXmlStreamWriter &writer, const QTextCharFormat &format, double standard)
{
    writer.writeStartElement(QStringLiteral("w:rPr"));
    const QStringList families = format.fontFamilies().toStringList();
    if (!families.isEmpty()) {
        writer.writeEmptyElement(QStringLiteral("w:rFonts"));
        for (const char *name : {"w:ascii", "w:hAnsi", "w:cs"})
            writer.writeAttribute(QLatin1String(name), families.first());
    }
    if (format.hasProperty(QTextFormat::FontWeight) && format.fontWeight() >= QFont::DemiBold)
        element(writer, "w:b");
    if (format.fontItalic())
        element(writer, "w:i");
    if (format.fontStrikeOut())
        element(writer, "w:strike");
    if (format.hasProperty(QTextFormat::ForegroundBrush))
        element(writer, "w:color", format.foreground().color().name().mid(1).toUpper());
    const double size = sizeOf(format, standard);
    if (size > 0)
        element(writer, "w:sz", QString::number(qRound(size * 2)));
    if (format.fontUnderline())
        element(writer, "w:u", QStringLiteral("single"));
    if (format.verticalAlignment() == QTextCharFormat::AlignSuperScript)
        element(writer, "w:vertAlign", QStringLiteral("superscript"));
    else if (format.verticalAlignment() == QTextCharFormat::AlignSubScript)
        element(writer, "w:vertAlign", QStringLiteral("subscript"));
    writer.writeEndElement();
}

// The font and size are written out for every run, as not all programs read the
// defaults of a document.
void writeRun(QXmlStreamWriter &writer, const QString &text, const QTextCharFormat &format,
              const QTextCharFormat &usual, double standard)
{
    QTextCharFormat complete = format;
    if (format.fontFamilies().toStringList().isEmpty())
        complete.setFontFamilies(usual.fontFamilies().toStringList());
    if (sizeOf(format, standard) <= 0)
        complete.setFontPointSize(standard);
    writer.writeStartElement(QStringLiteral("w:r"));
    writeRunProperties(writer, complete, standard);
    QString part;
    auto flush = [&] {
        const QString kept = Office::clean(part);
        part.clear();
        if (kept.isEmpty())
            return;
        writer.writeStartElement(QStringLiteral("w:t"));
        writer.writeAttribute(QStringLiteral("xml:space"), QStringLiteral("preserve"));
        writer.writeCharacters(kept);
        writer.writeEndElement();
    };
    for (const QChar c : text) {
        if (c == QChar::LineSeparator || c == u'\n') {
            flush();
            writer.writeEmptyElement(QStringLiteral("w:br"));
        } else if (c == u'\t') {
            flush();
            writer.writeEmptyElement(QStringLiteral("w:tab"));
        } else {
            part += c;
        }
    }
    flush();
    writer.writeEndElement();
}

struct Picture
{
    QString relation;
    QString file;
    int width = 0;
    int height = 0;
};

void writePicture(QXmlStreamWriter &writer, const Picture &picture, int number)
{
    const QString across = QString::number(qint64(picture.width) * emu);
    const QString down = QString::number(qint64(picture.height) * emu);
    const QString name = QStringLiteral("Picture %1").arg(number);
    auto size = [&](const char *tag) {
        writer.writeEmptyElement(QLatin1String(tag));
        writer.writeAttribute(QStringLiteral("cx"), across);
        writer.writeAttribute(QStringLiteral("cy"), down);
    };
    auto identity = [&](const char *tag) {
        writer.writeEmptyElement(QLatin1String(tag));
        writer.writeAttribute(QStringLiteral("id"), QString::number(number));
        writer.writeAttribute(QStringLiteral("name"), name);
    };

    writer.writeStartElement(QStringLiteral("w:r"));
    writer.writeStartElement(QStringLiteral("w:drawing"));
    writer.writeStartElement(QStringLiteral("wp:inline"));
    size("wp:extent");
    identity("wp:docPr");
    writer.writeStartElement(QStringLiteral("a:graphic"));
    writer.writeStartElement(QStringLiteral("a:graphicData"));
    writer.writeAttribute(QStringLiteral("uri"), pictureSpace);
    writer.writeStartElement(QStringLiteral("pic:pic"));
    writer.writeStartElement(QStringLiteral("pic:nvPicPr"));
    identity("pic:cNvPr");
    writer.writeEmptyElement(QStringLiteral("pic:cNvPicPr"));
    writer.writeEndElement();
    writer.writeStartElement(QStringLiteral("pic:blipFill"));
    writer.writeEmptyElement(QStringLiteral("a:blip"));
    writer.writeAttribute(QStringLiteral("r:embed"), picture.relation);
    writer.writeStartElement(QStringLiteral("a:stretch"));
    writer.writeEmptyElement(QStringLiteral("a:fillRect"));
    writer.writeEndElement();
    writer.writeEndElement();
    writer.writeStartElement(QStringLiteral("pic:spPr"));
    writer.writeStartElement(QStringLiteral("a:xfrm"));
    writer.writeEmptyElement(QStringLiteral("a:off"));
    writer.writeAttribute(QStringLiteral("x"), QStringLiteral("0"));
    writer.writeAttribute(QStringLiteral("y"), QStringLiteral("0"));
    size("a:ext");
    writer.writeEndElement();
    writer.writeStartElement(QStringLiteral("a:prstGeom"));
    writer.writeAttribute(QStringLiteral("prst"), QStringLiteral("rect"));
    writer.writeEmptyElement(QStringLiteral("a:avLst"));
    writer.writeEndElement();
    // spPr, pic, graphicData, graphic, inline, drawing and r.
    for (int i = 0; i < 7; ++i)
        writer.writeEndElement();
}

// The list that numbers the headings 1, 1.1, 1.1.1 and so on.
int headingList(int numberedLists)
{
    return bulletList + numberedLists + 1;
}

QByteArray numbering(int numberedLists, bool headings)
{
    return Office::xml([numberedLists, headings](QXmlStreamWriter &writer) {
        writer.writeStartElement(QStringLiteral("w:numbering"));
        writer.writeAttribute(QStringLiteral("xmlns:w"), wordSpace);
        for (int kind = 0; kind < 2; ++kind) {
            writer.writeStartElement(QStringLiteral("w:abstractNum"));
            writer.writeAttribute(QStringLiteral("w:abstractNumId"), QString::number(kind));
            for (int level = 0; level < 9; ++level) {
                writer.writeStartElement(QStringLiteral("w:lvl"));
                writer.writeAttribute(QStringLiteral("w:ilvl"), QString::number(level));
                element(writer, "w:start", QStringLiteral("1"));
                element(writer, "w:numFmt", kind == 0 ? QStringLiteral("bullet")
                                                      : QStringLiteral("decimal"));
                element(writer, "w:lvlText", kind == 0 ? QStringLiteral("•")
                                                       : QStringLiteral("%%1.").arg(level + 1));
                writer.writeStartElement(QStringLiteral("w:pPr"));
                writer.writeEmptyElement(QStringLiteral("w:ind"));
                writer.writeAttribute(QStringLiteral("w:left"), QString::number(720 * (level + 1)));
                writer.writeAttribute(QStringLiteral("w:hanging"), QStringLiteral("360"));
                writer.writeEndElement();
                writer.writeEndElement();
            }
            writer.writeEndElement();
        }
        if (headings) {
            writer.writeStartElement(QStringLiteral("w:abstractNum"));
            writer.writeAttribute(QStringLiteral("w:abstractNumId"), QStringLiteral("2"));
            element(writer, "w:multiLevelType", QStringLiteral("multilevel"));
            QString text;
            for (int level = 0; level < Headings::highest; ++level) {
                text += (level > 0 ? QStringLiteral(".%") : QStringLiteral("%")) + QString::number(level + 1);
                writer.writeStartElement(QStringLiteral("w:lvl"));
                writer.writeAttribute(QStringLiteral("w:ilvl"), QString::number(level));
                element(writer, "w:start", QStringLiteral("1"));
                element(writer, "w:numFmt", QStringLiteral("decimal"));
                element(writer, "w:pStyle", QStringLiteral("Heading%1").arg(level + 1));
                element(writer, "w:lvlText", text);
                writer.writeStartElement(QStringLiteral("w:pPr"));
                writer.writeEmptyElement(QStringLiteral("w:ind"));
                writer.writeAttribute(QStringLiteral("w:left"), QString::number(432 + 144 * level));
                writer.writeAttribute(QStringLiteral("w:hanging"), QString::number(432 + 144 * level));
                writer.writeEndElement();
                writer.writeEndElement();
            }
            writer.writeEndElement();
        }
        // All bullets share one list. Each numbered list counts from 1.
        for (int id = bulletList; id <= bulletList + numberedLists; ++id) {
            writer.writeStartElement(QStringLiteral("w:num"));
            writer.writeAttribute(QStringLiteral("w:numId"), QString::number(id));
            element(writer, "w:abstractNumId", id == bulletList ? QStringLiteral("0")
                                                                : QStringLiteral("1"));
            if (id != bulletList) {
                writer.writeStartElement(QStringLiteral("w:lvlOverride"));
                writer.writeAttribute(QStringLiteral("w:ilvl"), QStringLiteral("0"));
                element(writer, "w:startOverride", QStringLiteral("1"));
                writer.writeEndElement();
            }
            writer.writeEndElement();
        }
        if (headings) {
            writer.writeStartElement(QStringLiteral("w:num"));
            writer.writeAttribute(QStringLiteral("w:numId"), QString::number(headingList(numberedLists)));
            element(writer, "w:abstractNumId", QStringLiteral("2"));
            writer.writeEndElement();
        }
        writer.writeEndElement();
    });
}

// What every page has at the bottom: the number of the page, at the right. It is not
// something to change, so that a document looks the same wherever it is opened.
QByteArray footer()
{
    return Office::xml([](QXmlStreamWriter &writer) {
        writer.writeStartElement(QStringLiteral("w:ftr"));
        writer.writeAttribute(QStringLiteral("xmlns:w"), wordSpace);
        writer.writeStartElement(QStringLiteral("w:p"));
        writer.writeStartElement(QStringLiteral("w:pPr"));
        element(writer, "w:jc", QStringLiteral("right"));
        writer.writeEndElement();
        writer.writeStartElement(QStringLiteral("w:fldSimple"));
        writer.writeAttribute(QStringLiteral("w:instr"), QStringLiteral(" PAGE "));
        writer.writeStartElement(QStringLiteral("w:r"));
        element(writer, "w:t", QStringLiteral("1"));
        writer.writeEndElement();
        writer.writeEndElement();
        writer.writeEndElement();
        writer.writeEndElement();
    });
}

// ---- Reading ----

bool is(const QXmlStreamReader &reader, const char *name)
{
    return reader.name() == QLatin1String(name);
}

// <w:b/> is on, <w:b w:val="0"/> is off.
bool isOn(const QXmlStreamReader &reader)
{
    const QString value = Office::attribute(reader, "val");
    return value != QLatin1String("0") && value != QLatin1String("false")
            && value != QLatin1String("none") && value != QLatin1String("off");
}

// Reads a <w:rPr> to its end. The character style it names is handed back too.
QTextCharFormat runProperties(QXmlStreamReader &reader, QString *style = nullptr)
{
    QTextCharFormat format;
    while (reader.readNextStartElement()) {
        const QString value = Office::attribute(reader, "val");
        if (is(reader, "rStyle")) {
            if (style)
                *style = value;
        } else if (is(reader, "b")) {
            format.setFontWeight(isOn(reader) ? QFont::Bold : QFont::Normal);
        } else if (is(reader, "i")) {
            format.setFontItalic(isOn(reader));
        } else if (is(reader, "u")) {
            format.setFontUnderline(isOn(reader));
        } else if (is(reader, "strike")) {
            format.setFontStrikeOut(isOn(reader));
        } else if (is(reader, "sz")) {
            const double size = value.toDouble() / 2;
            if (size >= 1 && size <= 400)
                format.setFontPointSize(size);
        } else if (is(reader, "rFonts")) {
            const QString family = Office::attribute(reader, "ascii");
            if (!family.isEmpty())
                format.setFontFamilies({family});
        } else if (is(reader, "color")) {
            const QColor color = QColor::fromString(QLatin1Char('#') + value);
            if (color.isValid())
                format.setForeground(color);
        } else if (is(reader, "vertAlign")) {
            if (value == QLatin1String("superscript"))
                format.setVerticalAlignment(QTextCharFormat::AlignSuperScript);
            else if (value == QLatin1String("subscript"))
                format.setVerticalAlignment(QTextCharFormat::AlignSubScript);
        }
        reader.skipCurrentElement();
    }
    return format;
}

// Reads a <w:pPr> to its end. The style it names and the formatting of the
// paragraph mark are handed back too.
QTextBlockFormat paragraphProperties(QXmlStreamReader &reader, QString *style = nullptr,
                                     QTextCharFormat *mark = nullptr)
{
    QTextBlockFormat format;
    while (reader.readNextStartElement()) {
        const QString value = Office::attribute(reader, "val");
        if (is(reader, "jc")) {
            if (value == QLatin1String("center"))
                format.setAlignment(Qt::AlignHCenter);
            else if (value == QLatin1String("right") || value == QLatin1String("end"))
                format.setAlignment(Qt::AlignRight);
            else if (value == QLatin1String("both") || value == QLatin1String("distribute"))
                format.setAlignment(Qt::AlignJustify);
            else
                format.setAlignment(Qt::AlignLeft);
        } else if (is(reader, "numPr")) {
            while (reader.readNextStartElement()) {
                if (is(reader, "numId"))
                    format.setProperty(numberProperty, Office::attribute(reader, "val").toInt());
                else if (is(reader, "ilvl"))
                    format.setProperty(levelProperty, Office::attribute(reader, "val").toInt());
                reader.skipCurrentElement();
            }
            continue;
        } else if (is(reader, "ind")) {
            const int left = Office::attribute(reader, "left").toInt();
            if (left > 0)
                format.setIndent(qMin(8, qRound(left / 720.0)));
        } else if (is(reader, "pStyle")) {
            if (style)
                *style = value;
        } else if (is(reader, "rPr")) {
            const QTextCharFormat found = runProperties(reader);
            if (mark)
                *mark = found;
            continue;
        }
        reader.skipCurrentElement();
    }
    return format;
}

struct Style
{
    QString basedOn;
    QTextBlockFormat block;
    QTextCharFormat text;
};

struct Styles
{
    QHash<QString, Style> named;
    QString standard;
    QTextBlockFormat block;
    QTextCharFormat text;

    // Adds what a style says, on top of the styles that it builds on.
    void apply(const QString &name, QTextBlockFormat *toBlock, QTextCharFormat *toText) const
    {
        QList<const Style *> chain;
        QString next = name;
        while (chain.size() < 10) {
            const auto found = named.constFind(next);
            if (found == named.constEnd())
                break;
            chain.prepend(&*found);
            next = found->basedOn;
        }
        for (const Style *style : std::as_const(chain)) {
            if (toBlock)
                toBlock->merge(style->block);
            toText->merge(style->text);
        }
    }
};

Styles readStyles(const QByteArray &data)
{
    Styles styles;
    QXmlStreamReader reader(data);
    while (!reader.atEnd()) {
        if (reader.readNext() != QXmlStreamReader::StartElement)
            continue;
        if (is(reader, "rPrDefault")) {
            while (reader.readNextStartElement()) {
                if (is(reader, "rPr"))
                    styles.text = runProperties(reader);
                else
                    reader.skipCurrentElement();
            }
        } else if (is(reader, "pPrDefault")) {
            while (reader.readNextStartElement()) {
                if (is(reader, "pPr"))
                    styles.block = paragraphProperties(reader);
                else
                    reader.skipCurrentElement();
            }
        } else if (is(reader, "style")) {
            const QString id = Office::attribute(reader, "styleId");
            const bool standard = Office::attribute(reader, "type") == QLatin1String("paragraph")
                    && Office::attribute(reader, "default") == QLatin1String("1");
            Style style;
            while (reader.readNextStartElement()) {
                if (is(reader, "rPr")) {
                    style.text = runProperties(reader);
                } else if (is(reader, "pPr")) {
                    style.block = paragraphProperties(reader);
                } else {
                    if (is(reader, "basedOn"))
                        style.basedOn = Office::attribute(reader, "val");
                    reader.skipCurrentElement();
                }
            }
            styles.named.insert(id, style);
            if (standard)
                styles.standard = id;
        }
    }
    return styles;
}

// Which of the lists are numbered, by numId and level.
QHash<std::pair<int, int>, bool> readNumbering(const QByteArray &data)
{
    QHash<std::pair<int, int>, bool> abstract;
    QHash<int, int> lists;
    int current = -1;
    int level = 0;
    int list = -1;
    QXmlStreamReader reader(data);
    while (!reader.atEnd()) {
        if (reader.readNext() != QXmlStreamReader::StartElement)
            continue;
        if (is(reader, "abstractNum")) {
            current = Office::attribute(reader, "abstractNumId").toInt();
        } else if (is(reader, "lvl")) {
            level = Office::attribute(reader, "ilvl").toInt();
        } else if (is(reader, "numFmt")) {
            const QString format = Office::attribute(reader, "val");
            abstract.insert({current, level}, format != QLatin1String("bullet")
                                                      && format != QLatin1String("none"));
        } else if (is(reader, "num")) {
            list = Office::attribute(reader, "numId").toInt();
        } else if (is(reader, "abstractNumId")) {
            lists.insert(list, Office::attribute(reader, "val").toInt());
        }
    }
    QHash<std::pair<int, int>, bool> result;
    for (auto it = lists.cbegin(); it != lists.cend(); ++it) {
        for (int i = 0; i < 9; ++i) {
            if (abstract.contains({it.value(), i}))
                result.insert({it.key(), i}, abstract.value({it.value(), i}));
        }
    }
    return result;
}

class Body
{
public:
    Body(const Zip::Reader &zip, const QString &part, QTextDocument *document)
        : m_zip(zip)
        , m_relations(Office::relations(zip, part))
        , m_document(document)
        , m_cursor(document)
    {
        for (const Office::Relation &relation : std::as_const(m_relations)) {
            if (relation.external)
                continue;
            if (relation.type == QLatin1String("styles"))
                m_styles = readStyles(zip.read(relation.target));
            else if (relation.type == QLatin1String("numbering"))
                m_numbering = readNumbering(zip.read(relation.target));
        }
        // What is the same as in the editor needs no formatting of its own.
        const QStringList families = m_styles.text.fontFamilies().toStringList();
        if (!families.isEmpty() && families.first() == document->defaultFont().family())
            m_styles.text.clearProperty(QTextFormat::FontFamilies);
        if (qFuzzyCompare(m_styles.text.fontPointSize(), defaultSize(*document)))
            m_styles.text.clearProperty(QTextFormat::FontPointSize);
    }

    // Paragraphs, also those inside tables and other containers.
    void blocks(QXmlStreamReader &reader, int depth = 0)
    {
        while (reader.readNextStartElement()) {
            if (is(reader, "p"))
                paragraph(reader);
            else if (is(reader, "tbl") && depth < 40)
                table(reader, depth + 1);
            else if (depth < 40 && (is(reader, "tr") || is(reader, "tc")
                                    || is(reader, "sdt") || is(reader, "sdtContent")
                                    || is(reader, "customXml") || is(reader, "ins")))
                blocks(reader, depth + 1);
            else
                reader.skipCurrentElement();
        }
    }

private:
    // The text in a table is read as paragraphs, but not in those that Albatross
    // made, which are read from where it kept them exactly.
    void table(QXmlStreamReader &reader, int depth)
    {
        bool ours = false;
        while (reader.readNextStartElement()) {
            if (is(reader, "tblPr")) {
                while (reader.readNextStartElement()) {
                    if (is(reader, "tblStyle")
                            && Office::attribute(reader, "val") == QLatin1String(ownTable))
                        ours = true;
                    reader.skipCurrentElement();
                }
            } else if (!ours && is(reader, "tr")) {
                blocks(reader, depth + 1);
            } else {
                reader.skipCurrentElement();
            }
        }
        if (ours && depth == 1 && m_places)
            m_places->append({InkObjects::Table, m_count});
    }

    void paragraph(QXmlStreamReader &reader)
    {
        m_started = false;
        m_style.clear();
        m_block = QTextBlockFormat();
        m_mark = QTextCharFormat();
        inside(reader, QString(), 0);
        if (m_style != QLatin1String(ownPicture))
            start();
        else if (m_places)
            m_places->append({InkObjects::Picture, m_count});
    }

    // Begins the paragraph in the document, once its properties are known.
    void start()
    {
        if (m_started)
            return;
        m_started = true;
        ++m_count;

        QTextBlockFormat block = m_styles.block;
        m_text = m_styles.text;
        m_styles.apply(m_style.isEmpty() ? m_styles.standard : m_style, &block, &m_text);
        block.merge(m_block);
        // Word names them Heading1 and so on. Only the first four are headings here.
        static const QRegularExpression heading(QStringLiteral("^heading ?([1-4])$"),
                                                QRegularExpression::CaseInsensitiveOption);
        const QRegularExpressionMatch named = heading.match(m_style);
        if (named.hasMatch())
            block.setHeadingLevel(named.captured(1).toInt());
        const int number = block.intProperty(numberProperty);
        const int level = qBound(0, block.intProperty(levelProperty), 8);
        block.clearProperty(numberProperty);
        block.clearProperty(levelProperty);
        // A heading is numbered by the document, not as a list.
        const bool listed = number > 0 && !named.hasMatch() && m_numbering.contains({number, level});
        if (listed)
            block.clearProperty(QTextFormat::BlockIndent);
        QTextCharFormat mark = m_text;
        mark.merge(m_mark);

        if (m_first) {
            m_cursor.setBlockFormat(block);
            m_cursor.setBlockCharFormat(mark);
            m_first = false;
        } else {
            m_cursor.insertBlock(block, mark);
        }
        if (!listed)
            return;
        QTextList *&list = m_lists[{number, level}];
        if (list) {
            list->add(m_cursor.block());
        } else {
            QTextListFormat format;
            format.setStyle(m_numbering.value({number, level}) ? QTextListFormat::ListDecimal
                                                               : QTextListFormat::ListDisc);
            format.setIndent(level + 1);
            list = m_cursor.createList(format);
        }
    }

    void inside(QXmlStreamReader &reader, const QString &link, int depth)
    {
        while (reader.readNextStartElement()) {
            if (is(reader, "pPr")) {
                m_block = paragraphProperties(reader, &m_style, &m_mark);
            } else if (is(reader, "r") && m_style == QLatin1String(ownPicture)) {
                // Albatross keeps this picture elsewhere.
                reader.skipCurrentElement();
            } else if (is(reader, "r")) {
                run(reader, link);
            } else if (is(reader, "hyperlink") && depth < 20) {
                const Office::Relation relation = m_relations.value(Office::attribute(reader, "id"));
                const QUrl address(relation.target);
                const QString scheme = address.scheme().toLower();
                const bool allowed = relation.external
                        && (scheme == QLatin1String("http") || scheme == QLatin1String("https")
                            || scheme == QLatin1String("mailto"));
                inside(reader, allowed ? relation.target : link, depth + 1);
            } else if (depth < 20 && (is(reader, "ins") || is(reader, "smartTag")
                                      || is(reader, "sdt") || is(reader, "sdtContent")
                                      || is(reader, "fldSimple") || is(reader, "customXml"))) {
                inside(reader, link, depth + 1);
            } else {
                reader.skipCurrentElement();
            }
        }
    }

    void run(QXmlStreamReader &reader, const QString &link)
    {
        start();
        QTextCharFormat own;
        QString style;
        auto format = [&] {
            QTextCharFormat result = m_text;
            if (!style.isEmpty())
                m_styles.apply(style, nullptr, &result);
            result.merge(own);
            if (!link.isEmpty()) {
                result.setAnchor(true);
                result.setAnchorHref(link);
                result.setFontUnderline(true);
                result.setForeground(QColor(0x1a, 0x5f, 0xd6));
            }
            return result;
        };
        while (reader.readNextStartElement()) {
            if (is(reader, "rPr")) {
                own = runProperties(reader, &style);
            } else if (is(reader, "t")) {
                QString text = reader.readElementText();
                text.replace(u'\n', u' ');
                m_cursor.insertText(text, format());
            } else if (is(reader, "tab")) {
                m_cursor.insertText(QStringLiteral("\t"), format());
                reader.skipCurrentElement();
            } else if (is(reader, "br") || is(reader, "cr")) {
                m_cursor.insertText(QString(QChar::LineSeparator), format());
                reader.skipCurrentElement();
            } else if (is(reader, "noBreakHyphen")) {
                m_cursor.insertText(QString(QChar(0x2011)), format());
                reader.skipCurrentElement();
            } else if (is(reader, "drawing") || is(reader, "pict") || is(reader, "object")
                       || is(reader, "AlternateContent")) {
                picture(reader, format());
            } else {
                reader.skipCurrentElement();
            }
        }
    }

    // Reads a drawing to its end and inserts the picture in it, if there is one
    // in the file. Pictures that are only linked to are never fetched.
    void picture(QXmlStreamReader &reader, const QTextCharFormat &around)
    {
        QString id;
        qint64 across = 0;
        qint64 down = 0;
        for (int open = 1; open > 0 && !reader.atEnd();) {
            const auto token = reader.readNext();
            if (token == QXmlStreamReader::EndElement) {
                --open;
            } else if (token == QXmlStreamReader::StartElement) {
                ++open;
                if (is(reader, "extent") && across == 0) {
                    across = Office::attribute(reader, "cx").toLongLong();
                    down = Office::attribute(reader, "cy").toLongLong();
                } else if (is(reader, "blip") && id.isEmpty()) {
                    id = Office::attribute(reader, "embed");
                } else if (is(reader, "imagedata") && id.isEmpty()) {
                    id = Office::attribute(reader, "id");
                }
            }
        }
        const Office::Relation relation = m_relations.value(id);
        if (relation.target.isEmpty() || relation.external)
            return;
        const QByteArray data = m_zip.read(relation.target);
        const char *type = data.startsWith("\x89PNG") ? "png"
                : data.startsWith("\xff\xd8") ? "jpeg"
                : data.startsWith("GIF8") ? "gif"
                : data.startsWith("BM") ? "bmp" : nullptr;
        const QImage image = type ? QImage::fromData(data) : QImage();
        if (image.isNull())
            return;

        double width = across > 0 ? double(across) / emu : image.width();
        double height = down > 0 ? double(down) / emu : image.height();
        if (width > maxImageWidth) {
            height *= maxImageWidth / width;
            width = maxImageWidth;
        }
        QTextImageFormat format;
        format.merge(around);
        format.setObjectType(QTextFormat::ImageObject);
        format.setName(QStringLiteral("data:image/%1;base64,").arg(QLatin1String(type))
                       + QString::fromLatin1(data.toBase64()));
        format.setWidth(qRound(width));
        format.setHeight(qRound(height));
        m_document->addResource(QTextDocument::ImageResource, QUrl(format.name()), image);
        m_cursor.insertImage(format);
    }

    const Zip::Reader &m_zip;
    const QHash<QString, Office::Relation> m_relations;
    QTextDocument *m_document;
    QTextCursor m_cursor;
    Styles m_styles;
    QHash<std::pair<int, int>, bool> m_numbering;
    QHash<std::pair<int, int>, QTextList *> m_lists;
    bool m_first = true;
public:
    // Where the tables and pictures of Albatross come, and how many paragraphs
    // have been begun.
    QList<Docx::Place> *m_places = nullptr;
    int m_count = 0;
private:
    // The paragraph being read.
    bool m_started = false;
    QString m_style;
    QTextBlockFormat m_block;
    QTextCharFormat m_mark;
    QTextCharFormat m_text;
};

} // namespace

namespace {

// A table of Albatross as an ordinary one, with what the cells show.
void writeTable(QXmlStreamWriter &writer, const QVariantMap &table)
{
    const int rows = qBound(1, table.value(QStringLiteral("rows")).toInt(), mostRows);
    const int columns = qBound(1, table.value(QStringLiteral("columns")).toInt(), mostColumns);
    const QVariantList widths = table.value(QStringLiteral("widths")).toList();
    const auto width = [&widths](int column) {
        const int pixels = column < widths.size() ? widths.at(column).toInt() : usualColumn;
        return qBound(narrowestColumn, pixels, widestColumn) * twips;
    };
    QHash<std::pair<int, int>, QString> shown;
    // How the text of a cell looks, where it is not as usual.
    QHash<std::pair<int, int>, QVariantMap> looks;
    const QVariantList cells = table.value(QStringLiteral("cells")).toList();
    for (const QVariant &found : cells) {
        const QVariantMap cell = found.toMap();
        const std::pair<int, int> place{cell.value(QStringLiteral("row")).toInt(),
                                        cell.value(QStringLiteral("column")).toInt()};
        shown.insert(place, cell.value(QStringLiteral("shown")).toString());
        looks.insert(place, cell);
    }
    writer.writeStartElement(QStringLiteral("w:tbl"));
    writer.writeStartElement(QStringLiteral("w:tblPr"));
    element(writer, "w:tblStyle", QLatin1String(ownTable));
    writer.writeEmptyElement(QStringLiteral("w:tblW"));
    writer.writeAttribute(QStringLiteral("w:w"), QStringLiteral("0"));
    writer.writeAttribute(QStringLiteral("w:type"), QStringLiteral("auto"));
    writer.writeStartElement(QStringLiteral("w:tblBorders"));
    for (const char *side : {"w:top", "w:left", "w:bottom", "w:right", "w:insideH", "w:insideV"}) {
        writer.writeEmptyElement(QLatin1String(side));
        writer.writeAttribute(QStringLiteral("w:val"), QStringLiteral("single"));
        writer.writeAttribute(QStringLiteral("w:sz"), QStringLiteral("4"));
        writer.writeAttribute(QStringLiteral("w:space"), QStringLiteral("0"));
        writer.writeAttribute(QStringLiteral("w:color"), QStringLiteral("888888"));
    }
    writer.writeEndElement();
    writer.writeEndElement();
    writer.writeStartElement(QStringLiteral("w:tblGrid"));
    for (int c = 0; c < columns; ++c) {
        writer.writeEmptyElement(QStringLiteral("w:gridCol"));
        writer.writeAttribute(QStringLiteral("w:w"), QString::number(width(c)));
    }
    writer.writeEndElement();
    for (int r = 0; r < rows; ++r) {
        writer.writeStartElement(QStringLiteral("w:tr"));
        for (int c = 0; c < columns; ++c) {
            writer.writeStartElement(QStringLiteral("w:tc"));
            writer.writeStartElement(QStringLiteral("w:tcPr"));
            writer.writeEmptyElement(QStringLiteral("w:tcW"));
            writer.writeAttribute(QStringLiteral("w:w"), QString::number(width(c)));
            writer.writeAttribute(QStringLiteral("w:type"), QStringLiteral("dxa"));
            const QVariantMap look = looks.value({r, c});
            const QColor fill = QColor::fromString(look.value(QStringLiteral("fill")).toString());
            if (fill.isValid()) {
                writer.writeEmptyElement(QStringLiteral("w:shd"));
                writer.writeAttribute(QStringLiteral("w:val"), QStringLiteral("clear"));
                writer.writeAttribute(QStringLiteral("w:color"), QStringLiteral("auto"));
                writer.writeAttribute(QStringLiteral("w:fill"), fill.name().mid(1).toUpper());
            }
            writer.writeEndElement();
            writer.writeStartElement(QStringLiteral("w:p"));
            const QString text = Office::clean(shown.value({r, c}));
            const int alignment = look.value(QStringLiteral("alignment")).toInt();
            if (alignment == Qt::AlignHCenter || alignment == Qt::AlignRight
                    || alignment == Qt::AlignJustify) {
                writer.writeStartElement(QStringLiteral("w:pPr"));
                element(writer, "w:jc", alignment == Qt::AlignHCenter ? QStringLiteral("center")
                                        : alignment == Qt::AlignRight ? QStringLiteral("right")
                                                                      : QStringLiteral("both"));
                writer.writeEndElement();
            }
            if (!text.isEmpty()) {
                writer.writeStartElement(QStringLiteral("w:r"));
                QTextCharFormat format;
                const QString family = look.value(QStringLiteral("family")).toString().left(60);
                if (!family.isEmpty())
                    format.setFontFamilies({family});
                if (look.value(QStringLiteral("bold")).toBool())
                    format.setFontWeight(QFont::Bold);
                format.setFontItalic(look.value(QStringLiteral("italic")).toBool());
                format.setFontUnderline(look.value(QStringLiteral("underline")).toBool());
                const int size = look.value(QStringLiteral("pointSize")).toInt();
                if (size >= 6 && size <= 96)
                    format.setFontPointSize(size);
                const QColor color = QColor::fromString(look.value(QStringLiteral("color")).toString());
                if (color.isValid())
                    format.setForeground(color);
                writeRunProperties(writer, format, 12);
                writer.writeStartElement(QStringLiteral("w:t"));
                writer.writeAttribute(QStringLiteral("xml:space"), QStringLiteral("preserve"));
                writer.writeCharacters(text);
                writer.writeEndElement();
                writer.writeEndElement();
            }
            writer.writeEndElement();
            writer.writeEndElement();
        }
        writer.writeEndElement();
    }
    writer.writeEndElement();
}

// The number of the paragraph that a table is put before: the first that does
// not lie wholly above it, or else the last, as a table must have one after it.
int paragraphAfter(const QTextDocument &document, double y)
{
    QAbstractTextDocumentLayout *layout = document.documentLayout();
    int number = 0;
    for (QTextBlock block = document.begin(); block.isValid(); block = block.next(), ++number) {
        const QRectF area = layout ? layout->blockBoundingRect(block) : QRectF();
        // The places of the tables are measured from the top of the text.
        if (!block.next().isValid() || area.bottom() - document.documentMargin() > y)
            return number;
    }
    return 0;
}

} // namespace

QByteArray Docx::write(const QTextDocument &document, const QVariantList &tables,
                       const QVariantList &images, bool numberedHeadings)
{
    const double standard = defaultSize(document);
    QTextCharFormat usual;
    usual.setFontFamilies({document.defaultFont().family()});
    usual.setFontPointSize(standard);
    QList<Zip::File> media;
    // Relations of the document: styles, numbering, then pictures and links.
    struct Link
    {
        QString type;
        QString target;
        bool external;
    };
    QList<Link> links = {{QStringLiteral("styles"), QStringLiteral("styles.xml"), false},
                         {QStringLiteral("numbering"), QStringLiteral("numbering.xml"), false}};
    auto link = [&links](const QString &type, const QString &target, bool external) {
        links << Link{type, target, external};
        return QStringLiteral("rId%1").arg(links.size());
    };
    QHash<QString, Picture> pictures;
    // Puts a picture that is stored in the document in the file, once.
    const auto keepPicture = [&](const QString &name) {
        if (pictures.contains(name))
            return true;
        // Only pictures stored in the document itself.
        if (!name.startsWith(QLatin1String("data:image/")))
            return false;
        const QByteArray data = QByteArray::fromBase64(
                name.mid(name.indexOf(QLatin1Char(',')) + 1).toLatin1());
        const QImage loaded = QImage::fromData(data);
        if (loaded.isNull())
            return false;
        const QString ending = data.startsWith("\x89PNG") ? QStringLiteral("png")
                : data.startsWith("GIF8") ? QStringLiteral("gif")
                : data.startsWith("BM") ? QStringLiteral("bmp") : QStringLiteral("jpeg");
        const QString file = QStringLiteral("media/image%1.%2").arg(media.size() + 1).arg(ending);
        media << Zip::File{QStringLiteral("word/") + file, data};
        pictures.insert(name, {link(QStringLiteral("image"), file, false), file,
                               loaded.width(), loaded.height()});
        return true;
    };
    QJsonArray floating;
    // The tables as they are written, in the order of the text.
    QVariantList written;
    QHash<QString, QString> addresses;
    QHash<const QTextList *, int> numbered;
    int drawn = 0;

    const QByteArray body = Office::xml([&](QXmlStreamWriter &writer) {
        writer.writeStartElement(QStringLiteral("w:document"));
        writer.writeAttribute(QStringLiteral("xmlns:w"), wordSpace);
        writer.writeAttribute(QStringLiteral("xmlns:r"), linkSpace);
        writer.writeAttribute(QStringLiteral("xmlns:wp"), drawingSpace);
        writer.writeAttribute(QStringLiteral("xmlns:a"), graphicSpace);
        writer.writeAttribute(QStringLiteral("xmlns:pic"), pictureSpace);
        writer.writeStartElement(QStringLiteral("w:body"));

        // The tables and pictures with a paragraph of their own in the text, by their anchor.
        QHash<int, QVariantMap> tableOf;
        for (const QVariant &found : tables) {
            const QVariantMap table = found.toMap();
            if (table.contains(QStringLiteral("anchor")))
                tableOf.insert(table.value(QStringLiteral("anchor")).toInt(), table);
        }
        QHash<int, QVariantMap> imageOf;
        for (const QVariant &found : images) {
            const QVariantMap image = found.toMap();
            if (image.contains(QStringLiteral("anchor")))
                imageOf.insert(image.value(QStringLiteral("anchor")).toInt(), image);
        }
        // Those without, before the paragraph at their place.
        QList<std::pair<int, QVariantMap>> placed;
        for (const QVariant &found : tables) {
            const QVariantMap table = found.toMap();
            if (!table.contains(QStringLiteral("anchor")))
                placed.append({paragraphAfter(document, table.value(QStringLiteral("y")).toDouble()),
                               table});
        }
        std::stable_sort(placed.begin(), placed.end(),
                         [](const auto &a, const auto &b) { return a.first < b.first; });
        QList<std::pair<int, QVariantMap>> afloat;
        for (const QVariant &found : images) {
            const QVariantMap image = found.toMap();
            if (!image.contains(QStringLiteral("anchor")))
                afloat.append({paragraphAfter(document, image.value(QStringLiteral("y")).toDouble()),
                               image});
        }
        std::stable_sort(afloat.begin(), afloat.end(),
                         [](const auto &a, const auto &b) { return a.first < b.first; });

        const auto putTable = [&](const QVariantMap &table) {
            if (written.size() >= mostTables)
                return;
            writeTable(writer, table);
            written.append(table);
        };
        const auto putPicture = [&](const QVariantMap &image) {
            const QString source = image.value(QStringLiteral("source")).toString();
            if (floating.size() >= mostImages || !keepPicture(source))
                return;
            Picture picture = pictures.value(source);
            picture.width = qBound(16, image.value(QStringLiteral("width")).toInt(), largestPicture);
            picture.height = qBound(16, image.value(QStringLiteral("height")).toInt(), largestPicture);
            writer.writeStartElement(QStringLiteral("w:p"));
            writer.writeStartElement(QStringLiteral("w:pPr"));
            element(writer, "w:pStyle", QLatin1String(ownPicture));
            writer.writeEndElement();
            writePicture(writer, picture, ++drawn);
            writer.writeEndElement();
            // In the order of the text, which y now tells.
            floating.append(QJsonObject{{QStringLiteral("x"), image.value(QStringLiteral("x")).toDouble()},
                                        {QStringLiteral("y"), double(floating.size())},
                                        {QStringLiteral("width"), picture.width},
                                        {QStringLiteral("height"), picture.height},
                                        {QStringLiteral("media"), picture.file}});
        };

        int number = 0;
        for (QTextBlock block = document.begin(); block.isValid(); block = block.next(), ++number) {
            for (const auto &[before, table] : std::as_const(placed)) {
                if (before == number)
                    putTable(table);
            }
            for (const auto &[before, image] : std::as_const(afloat)) {
                if (before == number)
                    putPicture(image);
            }
            // A paragraph that holds a table or a picture is that, and nothing more.
            const QTextCharFormat first = block.begin().atEnd() ? QTextCharFormat()
                                                                : block.begin().fragment().charFormat();
            if (first.objectType() == InkObjects::type) {
                const int anchor = first.intProperty(InkObjects::idProperty);
                if (first.intProperty(InkObjects::kindProperty) == InkObjects::Table
                        && tableOf.contains(anchor))
                    putTable(tableOf.value(anchor));
                else if (first.intProperty(InkObjects::kindProperty) == InkObjects::Picture
                         && imageOf.contains(anchor))
                    putPicture(imageOf.value(anchor));
                continue;
            }
            writer.writeStartElement(QStringLiteral("w:p"));
            writer.writeStartElement(QStringLiteral("w:pPr"));
            const QTextBlockFormat format = block.blockFormat();
            if (format.headingLevel() >= 1 && format.headingLevel() <= Headings::highest)
                element(writer, "w:pStyle", QStringLiteral("Heading%1").arg(format.headingLevel()));
            if (const QTextList *list = block.textList()) {
                int id = bulletList;
                if (list->format().style() <= QTextListFormat::ListDecimal) {
                    if (!numbered.contains(list))
                        numbered.insert(list, bulletList + 1 + int(numbered.size()));
                    id = numbered.value(list);
                }
                writer.writeStartElement(QStringLiteral("w:numPr"));
                element(writer, "w:ilvl",
                        QString::number(qBound(0, list->format().indent() - 1, 8)));
                element(writer, "w:numId", QString::number(id));
                writer.writeEndElement();
            } else if (format.indent() > 0) {
                writer.writeEmptyElement(QStringLiteral("w:ind"));
                writer.writeAttribute(QStringLiteral("w:left"), QString::number(720 * format.indent()));
            }
            const Qt::Alignment alignment = format.alignment();
            if (alignment & Qt::AlignHCenter)
                element(writer, "w:jc", QStringLiteral("center"));
            else if (alignment & Qt::AlignRight)
                element(writer, "w:jc", QStringLiteral("right"));
            else if (alignment & Qt::AlignJustify)
                element(writer, "w:jc", QStringLiteral("both"));
            // The size of an empty line.
            if (block.length() == 1)
                writeRunProperties(writer, block.charFormat(), standard);
            writer.writeEndElement();

            QString open;
            for (auto it = block.begin(); !it.atEnd(); ++it) {
                const QTextFragment fragment = it.fragment();
                const QTextCharFormat text = fragment.charFormat();
                const QString address = text.isAnchor() ? text.anchorHref() : QString();
                if (address != open) {
                    if (!open.isEmpty())
                        writer.writeEndElement();
                    open = address;
                    if (!open.isEmpty()) {
                        if (!addresses.contains(open))
                            addresses.insert(open, link(QStringLiteral("hyperlink"), open, true));
                        writer.writeStartElement(QStringLiteral("w:hyperlink"));
                        writer.writeAttribute(QStringLiteral("r:id"), addresses.value(open));
                    }
                }
                if (text.objectType() == InkObjects::type)
                    continue;
                if (!text.isImageFormat()) {
                    writeRun(writer, fragment.text(), text, usual, standard);
                    continue;
                }
                const QTextImageFormat image = text.toImageFormat();
                const QString name = image.name();
                if (!keepPicture(name))
                    continue;
                Picture picture = pictures.value(name);
                if (image.width() > 0)
                    picture.width = qRound(image.width());
                if (image.height() > 0)
                    picture.height = qRound(image.height());
                // Equal pictures side by side are one fragment.
                for (int i = 0; i < fragment.length(); ++i)
                    writePicture(writer, picture, ++drawn);
            }
            if (!open.isEmpty())
                writer.writeEndElement();
            writer.writeEndElement();
        }

        writer.writeStartElement(QStringLiteral("w:sectPr"));
        writer.writeEmptyElement(QStringLiteral("w:footerReference"));
        writer.writeAttribute(QStringLiteral("w:type"), QStringLiteral("default"));
        writer.writeAttribute(QStringLiteral("r:id"),
                              link(QStringLiteral("footer"), QStringLiteral("footer1.xml"), false));
        writer.writeEmptyElement(QStringLiteral("w:pgSz"));
        writer.writeAttribute(QStringLiteral("w:w"), QStringLiteral("11906"));
        writer.writeAttribute(QStringLiteral("w:h"), QStringLiteral("16838"));
        writer.writeEmptyElement(QStringLiteral("w:pgMar"));
        for (const char *side : {"w:top", "w:right", "w:bottom", "w:left"})
            writer.writeAttribute(QLatin1String(side), QStringLiteral("1134"));
        for (int i = 0; i < 3; ++i)
            writer.writeEndElement();
    });

    const QByteArray relations = Office::xml([&](QXmlStreamWriter &writer) {
        writer.writeStartElement(QStringLiteral("Relationships"));
        writer.writeDefaultNamespace(
                QStringLiteral("http://schemas.openxmlformats.org/package/2006/relationships"));
        for (int i = 0; i < links.size(); ++i) {
            writer.writeEmptyElement(QStringLiteral("Relationship"));
            writer.writeAttribute(QStringLiteral("Id"), QStringLiteral("rId%1").arg(i + 1));
            writer.writeAttribute(QStringLiteral("Type"),
                                  linkSpace + QLatin1Char('/') + links.at(i).type);
            writer.writeAttribute(QStringLiteral("Target"), Office::clean(links.at(i).target));
            if (links.at(i).external)
                writer.writeAttribute(QStringLiteral("TargetMode"), QStringLiteral("External"));
        }
        writer.writeEndElement();
    });

    const QByteArray styles = Office::xml([&](QXmlStreamWriter &writer) {
        writer.writeStartElement(QStringLiteral("w:styles"));
        writer.writeAttribute(QStringLiteral("xmlns:w"), wordSpace);
        writer.writeStartElement(QStringLiteral("w:docDefaults"));
        writer.writeStartElement(QStringLiteral("w:rPrDefault"));
        writeRunProperties(writer, usual, standard);
        writer.writeEndElement();
        writer.writeStartElement(QStringLiteral("w:pPrDefault"));
        writer.writeStartElement(QStringLiteral("w:pPr"));
        writer.writeEmptyElement(QStringLiteral("w:spacing"));
        writer.writeAttribute(QStringLiteral("w:after"), QStringLiteral("0"));
        writer.writeAttribute(QStringLiteral("w:line"), QStringLiteral("240"));
        writer.writeAttribute(QStringLiteral("w:lineRule"), QStringLiteral("auto"));
        for (int i = 0; i < 3; ++i)
            writer.writeEndElement();
        writer.writeStartElement(QStringLiteral("w:style"));
        writer.writeAttribute(QStringLiteral("w:type"), QStringLiteral("paragraph"));
        writer.writeAttribute(QStringLiteral("w:default"), QStringLiteral("1"));
        writer.writeAttribute(QStringLiteral("w:styleId"), QStringLiteral("Normal"));
        element(writer, "w:name", QStringLiteral("Normal"));
        writer.writeEndElement();
        for (int level = 1; level <= Headings::highest; ++level) {
            writer.writeStartElement(QStringLiteral("w:style"));
            writer.writeAttribute(QStringLiteral("w:type"), QStringLiteral("paragraph"));
            writer.writeAttribute(QStringLiteral("w:styleId"), QStringLiteral("Heading%1").arg(level));
            element(writer, "w:name", QStringLiteral("heading %1").arg(level));
            element(writer, "w:basedOn", QStringLiteral("Normal"));
            writer.writeStartElement(QStringLiteral("w:pPr"));
            element(writer, "w:keepNext");
            if (numberedHeadings) {
                writer.writeStartElement(QStringLiteral("w:numPr"));
                element(writer, "w:ilvl", QString::number(level - 1));
                element(writer, "w:numId", QString::number(headingList(int(numbered.size()))));
                writer.writeEndElement();
            }
            element(writer, "w:outlineLvl", QString::number(level - 1));
            writer.writeEndElement();
            writer.writeStartElement(QStringLiteral("w:rPr"));
            element(writer, "w:b");
            element(writer, "w:sz", QString::number(qRound(Headings::size(level, standard) * 2)));
            writer.writeEndElement();
            writer.writeEndElement();
        }
        writer.writeEndElement();
    });

    QList<Zip::File> files = {
        {QStringLiteral("word/document.xml"), body},
        {QStringLiteral("word/_rels/document.xml.rels"), relations},
        {QStringLiteral("word/styles.xml"), styles},
        {QStringLiteral("word/numbering.xml"), numbering(int(numbered.size()), numberedHeadings)},
        {QStringLiteral("word/footer1.xml"), footer()},
    };
    files += media;
    if (!floating.isEmpty())
        files.append({QString::fromLatin1(imagesPart), QJsonDocument(floating).toJson(QJsonDocument::Compact)});
    // Exactly as they are, for Albatross to read again.
    if (!written.isEmpty()) {
        QJsonArray all;
        for (const QVariant &found : std::as_const(written)) {
            const QVariantMap table = found.toMap();
            QJsonArray cells;
            const QVariantList list = table.value(QStringLiteral("cells")).toList();
            for (const QVariant &one : list) {
                const QVariantMap cell = one.toMap();
                QJsonObject kept{{QStringLiteral("row"), cell.value(QStringLiteral("row")).toInt()},
                                 {QStringLiteral("column"), cell.value(QStringLiteral("column")).toInt()},
                                 {QStringLiteral("text"), cell.value(QStringLiteral("text")).toString()}};
                // How it looks, where that is not as usual.
                for (const char *flag : {"bold", "italic", "underline"}) {
                    if (cell.value(QLatin1String(flag)).toBool())
                        kept.insert(QLatin1String(flag), true);
                }
                for (const char *number : {"alignment", "pointSize"}) {
                    if (cell.value(QLatin1String(number)).toInt() != 0)
                        kept.insert(QLatin1String(number), cell.value(QLatin1String(number)).toInt());
                }
                if (!cell.value(QStringLiteral("family")).toString().isEmpty())
                    kept.insert(QStringLiteral("family"), cell.value(QStringLiteral("family")).toString());
                for (const char *color : {"color", "fill"}) {
                    if (!cell.value(QLatin1String(color)).toString().isEmpty())
                        kept.insert(QLatin1String(color), cell.value(QLatin1String(color)).toString());
                }
                cells.append(kept);
            }
            QJsonArray widths;
            for (const QVariant &width : table.value(QStringLiteral("widths")).toList())
                widths.append(width.toInt());
            // In the order of the text, which y now tells.
            all.append(QJsonObject{{QStringLiteral("x"), table.value(QStringLiteral("x")).toDouble()},
                                   {QStringLiteral("widths"), widths},
                                   {QStringLiteral("y"), double(all.size())},
                                   {QStringLiteral("rows"), table.value(QStringLiteral("rows")).toInt()},
                                   {QStringLiteral("columns"), table.value(QStringLiteral("columns")).toInt()},
                                   {QStringLiteral("cells"), cells}});
        }
        files.append({QString::fromLatin1(tablesPart), QJsonDocument(all).toJson(QJsonDocument::Compact)});
    }

    return Office::package(files, QStringLiteral("word/document.xml"),
            {{QStringLiteral("/word/document.xml"), typeBase + QStringLiteral("document.main+xml")},
             {QStringLiteral("/word/styles.xml"), typeBase + QStringLiteral("styles+xml")},
             {QStringLiteral("/word/numbering.xml"), typeBase + QStringLiteral("numbering+xml")},
             {QStringLiteral("/word/footer1.xml"), typeBase + QStringLiteral("footer+xml")}},
            {{QStringLiteral("png"), QStringLiteral("image/png")},
             {QStringLiteral("jpeg"), QStringLiteral("image/jpeg")},
             {QStringLiteral("gif"), QStringLiteral("image/gif")},
             {QStringLiteral("bmp"), QStringLiteral("image/bmp")},
             {QStringLiteral("json"), QStringLiteral("application/json")}});
}

QVariantList Docx::tables(const QByteArray &bytes)
{
    const Zip::Reader zip(bytes);
    // What another program has put in the file is never trusted.
    if (!Office::madeByAlbatross(zip))
        return {};
    const QByteArray data = zip.read(QString::fromLatin1(tablesPart));
    if (data.isEmpty() || data.size() > 4'000'000)
        return {};
    const QJsonDocument found = QJsonDocument::fromJson(data);
    if (!found.isArray())
        return {};

    const auto position = [](double value) { return qIsFinite(value) ? qBound(0.0, value, 100000.0) : 0.0; };
    QVariantList result;
    const QJsonArray all = found.array();
    for (int found = 0; found < all.size() && found < mostTables; ++found) {
        const QJsonObject table = all.at(found).toObject();
        const int rows = qBound(1, table.value(QLatin1String("rows")).toInt(1), mostRows);
        const int columns = qBound(1, table.value(QLatin1String("columns")).toInt(1), mostColumns);
        QVariantList cells;
        const QJsonArray list = table.value(QLatin1String("cells")).toArray();
        for (int at = 0; at < list.size() && at < rows * columns; ++at) {
            const QJsonObject cell = list.at(at).toObject();
            const int row = cell.value(QLatin1String("row")).toInt(-1);
            const int column = cell.value(QLatin1String("column")).toInt(-1);
            const QString text = cell.value(QLatin1String("text")).toString().left(4000);
            if (row < 0 || row >= rows || column < 0 || column >= columns)
                continue;
            QVariantMap one{{QStringLiteral("row"), row},
                            {QStringLiteral("column"), column},
                            {QStringLiteral("text"), text}};
            // How it looks. The table checks the values again when it takes them.
            bool looks = false;
            for (const char *flag : {"bold", "italic", "underline"}) {
                if (cell.value(QLatin1String(flag)).toBool()) {
                    one.insert(QLatin1String(flag), true);
                    looks = true;
                }
            }
            for (const char *number : {"alignment", "pointSize"}) {
                const int value = cell.value(QLatin1String(number)).toInt();
                if (value != 0) {
                    one.insert(QLatin1String(number), value);
                    looks = true;
                }
            }
            const QString family = cell.value(QLatin1String("family")).toString().left(60);
            if (!family.isEmpty()) {
                one.insert(QStringLiteral("family"), family);
                looks = true;
            }
            for (const char *name : {"color", "fill"}) {
                const QColor color = QColor::fromString(cell.value(QLatin1String(name)).toString());
                if (color.isValid()) {
                    one.insert(QLatin1String(name), color.name());
                    looks = true;
                }
            }
            if (!text.isEmpty() || looks)
                cells.append(one);
        }
        QVariantList widths;
        const QJsonArray sizes = table.value(QLatin1String("widths")).toArray();
        for (int at = 0; at < sizes.size() && at < columns; ++at)
            widths.append(qBound(narrowestColumn, sizes.at(at).toInt(usualColumn), widestColumn));
        result.append(QVariantMap{{QStringLiteral("x"), position(table.value(QLatin1String("x")).toDouble())},
                                  {QStringLiteral("widths"), widths},
                                  {QStringLiteral("y"), position(table.value(QLatin1String("y")).toDouble())},
                                  {QStringLiteral("rows"), rows},
                                  {QStringLiteral("columns"), columns},
                                  {QStringLiteral("cells"), cells}});
    }
    // In the order of the text: older files have them in another order, with y
    // in pixels from the top.
    std::stable_sort(result.begin(), result.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("y")).toDouble() < b.toMap().value(QStringLiteral("y")).toDouble();
    });
    return result;
}

bool Docx::read(const QByteArray &bytes, QTextDocument *document, QList<Place> *places)
{
    const Zip::Reader zip(bytes);
    const QString part = Office::mainPart(zip, QStringLiteral("word/document.xml"));
    const QByteArray data = zip.read(part);
    if (data.isNull())
        return false;
    QXmlStreamReader reader(data);
    if (!reader.readNextStartElement() || !is(reader, "document"))
        return false;
    Body body(zip, part, document);
    body.m_places = places;
    while (reader.readNextStartElement()) {
        if (is(reader, "body"))
            body.blocks(reader);
        else
            reader.skipCurrentElement();
    }
    return !reader.hasError();
}

bool Docx::numberedHeadings(const QByteArray &bytes)
{
    const Zip::Reader zip(bytes);
    const QString part = Office::mainPart(zip, QStringLiteral("word/document.xml"));
    for (const Office::Relation &relation : Office::relations(zip, part)) {
        if (relation.external || relation.type != QLatin1String("styles"))
            continue;
        // Word numbers headings through their styles.
        static const QRegularExpression heading(QStringLiteral("^heading ?[1-4]$"),
                                                QRegularExpression::CaseInsensitiveOption);
        QXmlStreamReader reader(zip.read(relation.target));
        bool inHeading = false;
        while (!reader.atEnd()) {
            const auto token = reader.readNext();
            if (token == QXmlStreamReader::EndElement && is(reader, "style")) {
                inHeading = false;
            } else if (token != QXmlStreamReader::StartElement) {
                continue;
            } else if (is(reader, "style")) {
                inHeading = heading.match(Office::attribute(reader, "styleId")).hasMatch();
            } else if (inHeading && is(reader, "numPr")) {
                return true;
            }
        }
    }
    return false;
}

bool Docx::madeByAlbatross(const QByteArray &bytes)
{
    return Office::madeByAlbatross(Zip::Reader(bytes));
}

QVariantList Docx::images(const QByteArray &bytes)
{
    const Zip::Reader zip(bytes);
    if (!Office::madeByAlbatross(zip))
        return {};
    const QByteArray data = zip.read(QString::fromLatin1(imagesPart));
    if (data.isEmpty() || data.size() > 1'000'000)
        return {};
    const QJsonDocument found = QJsonDocument::fromJson(data);
    if (!found.isArray())
        return {};

    const auto position = [](double value) { return qIsFinite(value) ? qBound(0.0, value, 100000.0) : 0.0; };
    static const QRegularExpression name(QStringLiteral("^media/[A-Za-z0-9_.-]+$"));
    QVariantList result;
    const QJsonArray all = found.array();
    for (int at = 0; at < all.size() && at < mostImages; ++at) {
        const QJsonObject one = all.at(at).toObject();
        const QString media = one.value(QLatin1String("media")).toString();
        if (!name.match(media).hasMatch())
            continue;
        const QByteArray picture = zip.read(QStringLiteral("word/") + media);
        const char *type = picture.startsWith("\x89PNG") ? "png"
                : picture.startsWith("\xff\xd8") ? "jpeg"
                : picture.startsWith("GIF8") ? "gif"
                : picture.startsWith("BM") ? "bmp" : nullptr;
        if (!type || QImage::fromData(picture).isNull())
            continue;
        result.append(QVariantMap{
            {QStringLiteral("x"), position(one.value(QLatin1String("x")).toDouble())},
            {QStringLiteral("y"), position(one.value(QLatin1String("y")).toDouble())},
            {QStringLiteral("width"), qBound(16, one.value(QLatin1String("width")).toInt(100), largestPicture)},
            {QStringLiteral("height"), qBound(16, one.value(QLatin1String("height")).toInt(100), largestPicture)},
            {QStringLiteral("source"), QStringLiteral("data:image/%1;base64,").arg(QLatin1String(type))
                    + QString::fromLatin1(picture.toBase64())}});
    }
    std::stable_sort(result.begin(), result.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("y")).toDouble() < b.toMap().value(QStringLiteral("y")).toDouble();
    });
    return result;
}
