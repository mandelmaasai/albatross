#include "docx.h"
#include "office.h"

#include <QBuffer>
#include <QImage>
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

QByteArray numbering(int numberedLists)
{
    return Office::xml([numberedLists](QXmlStreamWriter &writer) {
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
            else if (depth < 40 && (is(reader, "tbl") || is(reader, "tr") || is(reader, "tc")
                                    || is(reader, "sdt") || is(reader, "sdtContent")
                                    || is(reader, "customXml") || is(reader, "ins")))
                blocks(reader, depth + 1);
            else
                reader.skipCurrentElement();
        }
    }

private:
    void paragraph(QXmlStreamReader &reader)
    {
        m_started = false;
        m_style.clear();
        m_block = QTextBlockFormat();
        m_mark = QTextCharFormat();
        inside(reader, QString(), 0);
        start();
    }

    // Begins the paragraph in the document, once its properties are known.
    void start()
    {
        if (m_started)
            return;
        m_started = true;

        QTextBlockFormat block = m_styles.block;
        m_text = m_styles.text;
        m_styles.apply(m_style.isEmpty() ? m_styles.standard : m_style, &block, &m_text);
        block.merge(m_block);
        const int number = block.intProperty(numberProperty);
        const int level = qBound(0, block.intProperty(levelProperty), 8);
        block.clearProperty(numberProperty);
        block.clearProperty(levelProperty);
        const bool listed = number > 0 && m_numbering.contains({number, level});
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
    // The paragraph being read.
    bool m_started = false;
    QString m_style;
    QTextBlockFormat m_block;
    QTextCharFormat m_mark;
    QTextCharFormat m_text;
};

} // namespace

QByteArray Docx::write(const QTextDocument &document)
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

        for (QTextBlock block = document.begin(); block.isValid(); block = block.next()) {
            writer.writeStartElement(QStringLiteral("w:p"));
            writer.writeStartElement(QStringLiteral("w:pPr"));
            const QTextBlockFormat format = block.blockFormat();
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
                if (!text.isImageFormat()) {
                    writeRun(writer, fragment.text(), text, usual, standard);
                    continue;
                }
                const QTextImageFormat image = text.toImageFormat();
                const QString name = image.name();
                if (!pictures.contains(name)) {
                    // Only pictures stored in the document itself.
                    if (!name.startsWith(QLatin1String("data:image/")))
                        continue;
                    const QByteArray data = QByteArray::fromBase64(
                            name.mid(name.indexOf(QLatin1Char(',')) + 1).toLatin1());
                    const QImage loaded = QImage::fromData(data);
                    if (loaded.isNull())
                        continue;
                    const QString ending = data.startsWith("\x89PNG") ? QStringLiteral("png")
                            : data.startsWith("GIF8") ? QStringLiteral("gif")
                            : data.startsWith("BM") ? QStringLiteral("bmp") : QStringLiteral("jpeg");
                    const QString file = QStringLiteral("media/image%1.%2")
                            .arg(media.size() + 1).arg(ending);
                    media << Zip::File{QStringLiteral("word/") + file, data};
                    pictures.insert(name, {link(QStringLiteral("image"), file, false),
                                           loaded.width(), loaded.height()});
                }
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
        writer.writeEndElement();
    });

    QList<Zip::File> files = {
        {QStringLiteral("word/document.xml"), body},
        {QStringLiteral("word/_rels/document.xml.rels"), relations},
        {QStringLiteral("word/styles.xml"), styles},
        {QStringLiteral("word/numbering.xml"), numbering(int(numbered.size()))},
    };
    files += media;

    return Office::package(files, QStringLiteral("word/document.xml"),
            {{QStringLiteral("/word/document.xml"), typeBase + QStringLiteral("document.main+xml")},
             {QStringLiteral("/word/styles.xml"), typeBase + QStringLiteral("styles+xml")},
             {QStringLiteral("/word/numbering.xml"), typeBase + QStringLiteral("numbering+xml")}},
            {{QStringLiteral("png"), QStringLiteral("image/png")},
             {QStringLiteral("jpeg"), QStringLiteral("image/jpeg")},
             {QStringLiteral("gif"), QStringLiteral("image/gif")},
             {QStringLiteral("bmp"), QStringLiteral("image/bmp")}});
}

bool Docx::read(const QByteArray &bytes, QTextDocument *document)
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
    while (reader.readNextStartElement()) {
        if (is(reader, "body"))
            body.blocks(reader);
        else
            reader.skipCurrentElement();
    }
    return !reader.hasError();
}

bool Docx::madeByAlbatross(const QByteArray &bytes)
{
    return Office::madeByAlbatross(Zip::Reader(bytes));
}
