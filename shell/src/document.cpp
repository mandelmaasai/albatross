#include "document.h"
#include "created.h"
#include "headings.h"
#include "docx.h"
#include "foldermodel.h"
#include "marks.h"
#include "spelling.h"

#include <QBuffer>
#include <QClipboard>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QImageReader>
#include <QMimeData>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStringConverter>
#include <QTextBlock>
#include <QFontMetricsF>
#include <QtMath>
#include <QTimer>
#include <QTextDocument>
#include <QTextFrame>
#include <QTextList>

#include <algorithm>
#include <QUrl>

namespace {

const QByteArray marker = R"(<meta name="generator" content="Albatross" />)";
const QString suffix = QStringLiteral(".docx");
const QString oldSuffix = QStringLiteral(".html");
const QString textSuffix = QStringLiteral(".txt");
// Larger files are refused. Pictures are stored inside, so this is generous.
constexpr qint64 largestFile = 24 * 1024 * 1024;
// No fonts here: an empty QTextDocument would write the system's small default
// into the file, and everything typed would get it.
const QString emptyHtml = QStringLiteral("<!DOCTYPE html><html><head><meta charset=\"utf-8\" />"
                                         "</head><body></body></html>");
constexpr int maxImageWidth = 600;

bool writeHtml(const QString &path, QString html)
{
    html.replace(QStringLiteral("<head>"),
                 QStringLiteral("<head>") + QString::fromLatin1(marker));
    const QDateTime made = Created::of(path);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(html.toUtf8());
    if (!file.commit())
        return false;
    Created::keep(path, made);
    return true;
}

// Returns the HTML with only embedded images left. A document or the clipboard
// must never make Albatross fetch something from the network.
QString withoutExternalContent(const QString &html, const QFont &font)
{
    QTextDocument document;
    document.setDefaultFont(font);
    document.setHtml(html);

    QList<std::pair<int, int>> remove;
    for (QTextBlock block = document.begin(); block.isValid(); block = block.next()) {
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const QTextCharFormat format = fragment.charFormat();
            if (format.isImageFormat()
                && !format.toImageFormat().name().startsWith(QLatin1String("data:image/")))
                remove.prepend({fragment.position(), fragment.length()});
        }
    }
    for (const auto &[position, length] : remove) {
        QTextCursor cursor(&document);
        cursor.setPosition(position);
        cursor.setPosition(position + length, QTextCursor::KeepAnchor);
        cursor.removeSelectedText();
    }

    QString clean = document.toHtml();
    static const QRegularExpression background(QStringLiteral("background-image\\s*:[^;\"]*;?"));
    clean.remove(background);
    return clean;
}

QTextCharFormat charFormat(const QString &name, const QVariant &value)
{
    QTextCharFormat format;
    if (name == QLatin1String("bold"))
        format.setFontWeight(value.toBool() ? QFont::Bold : QFont::Normal);
    else if (name == QLatin1String("italic"))
        format.setFontItalic(value.toBool());
    else if (name == QLatin1String("underline"))
        format.setFontUnderline(value.toBool());
    else if (name == QLatin1String("family"))
        format.setFontFamilies({value.toString()});
    else if (name == QLatin1String("pointSize"))
        format.setFontPointSize(value.toInt());
    return format;
}

bool isHtml(const QString &path)
{
    return path.endsWith(oldSuffix, Qt::CaseInsensitive);
}

bool isText(const QString &path)
{
    return path.endsWith(textSuffix, Qt::CaseInsensitive);
}

const QString &endingOf(const QString &kind)
{
    return kind == QLatin1String("txt") ? textSuffix : kind == QLatin1String("html") ? oldSuffix : suffix;
}

bool writePlain(const QString &path, const QString &text)
{
    const QDateTime made = Created::of(path);
    QSaveFile file(path);
    const QByteArray bytes = text.toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return false;
    Created::keep(path, made);
    return true;
}

// What a document holds as plain text: no pictures, one line per paragraph.
QString plainTextOf(const QTextDocument &document)
{
    QString text = document.toPlainText();
    text.remove(QChar::ObjectReplacementCharacter);
    text.replace(QChar::ParagraphSeparator, QLatin1Char('\n'));
    return text;
}

bool writeDocx(const QString &path, const QTextDocument &document, const QVariantList &tables = {},
                const QVariantList &images = {}, bool numbered = false)
{
    const QByteArray bytes = Docx::write(document, tables, images, numbered);
    const QDateTime made = Created::of(path);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return false;
    Created::keep(path, made);
    return true;
}

} // namespace

bool Document::writeEmpty(const QString &path)
{
    QTextDocument empty;
    empty.setDefaultFont(QFont(QStringLiteral("Arial"), 14));
    return writeDocx(path, empty);
}

void Document::setTextDocument(QQuickTextDocument *textDocument)
{
    if (textDocument == m_textDocument)
        return;
    m_textDocument = textDocument;
    delete m_marks;
    m_marks = nullptr;
    if (QTextDocument *doc = document()) {
        m_marks = new Marks(doc);
        connect(doc, &QTextDocument::contentsChanged, this, [this] {
            ++m_revision;
            emit contentChanged();
        });
        connect(doc, &QTextDocument::modificationChanged, this, &Document::modifiedChanged);
        connect(doc, &QTextDocument::contentsChange, this, &Document::applyPending);
        // Only what changes the text: a change of its look removes and adds as much.
        connect(doc, &QTextDocument::contentsChange, this, [this](int position, int removed, int added) {
            if (removed != added) {
                m_editedFrom = position;
                m_editedTo = position + added;
            }
        });
        // A title made, unmade or numbered gets its room, after the change is done.
        connect(doc, &QTextDocument::contentsChanged, this, [this] {
            if (m_indenting)
                return;
            m_indenting = true;
            QTimer::singleShot(0, this, [this] {
                m_indenting = false;
                // Not right after an undo, which a new step would keep from being redone;
                // the next change puts it right.
                if (document() && document()->availableRedoSteps() == 0)
                    indentHeadings(true);
            });
        });
    }
    emit textDocumentChanged();
}

QTextDocument *Document::document() const
{
    return m_textDocument ? m_textDocument->textDocument() : nullptr;
}

QString Document::name() const
{
    return QFileInfo(m_path).completeBaseName();
}

bool Document::blank() const
{
    return !m_onDisk && m_tables.isEmpty() && m_images.isEmpty() && (!document() || document()->isEmpty());
}

namespace {
// What a table holds, without what its cells show, which follows from the rest.
QVariantList typedOnly(const QVariantList &tables)
{
    QVariantList result;
    for (const QVariant &found : tables) {
        QVariantMap table = found.toMap();
        QVariantList cells;
        for (const QVariant &cell : table.value(QStringLiteral("cells")).toList()) {
            QVariantMap one = cell.toMap();
            one.remove(QStringLiteral("shown"));
            cells.append(one);
        }
        table.insert(QStringLiteral("cells"), cells);
        result.append(table);
    }
    return result;
}
} // namespace

void Document::setTables(const QVariantList &tables)
{
    if (tables == m_tables || !tablesAllowed())
        return;
    // A change of only what the cells show is no change of the document.
    if (typedOnly(tables) == typedOnly(m_tables)) {
        m_tables = tables;
        return;
    }
    m_tables = tables;
    if (document())
        document()->setModified(true);
    ++m_revision;
    emit contentChanged();
    emit tablesChanged();
}

void Document::setImages(const QVariantList &images)
{
    if (images == m_images || !tablesAllowed())
        return;
    m_images = images;
    if (document())
        document()->setModified(true);
    ++m_revision;
    emit contentChanged();
    emit imagesChanged();
}

void Document::setNumbered(bool numbered)
{
    if (numbered == m_numbered || (numbered && !tablesAllowed()))
        return;
    m_numbered = numbered;
    indentHeadings(false);
    if (document())
        document()->setModified(true);
    ++m_revision;
    emit contentChanged();
    emit numberedChanged();
}

void Document::setPageHeight(qreal height)
{
    height = height > 0 ? height : -1;
    m_pageHeight = height;
    if (document() && document()->pageSize().height() != height)
        document()->setPageSize(QSizeF(document()->pageSize().width(), height));
}

bool Document::tablesAllowed() const
{
    return !isHtml(m_path) && !isText(m_path);
}

QString Document::kind() const
{
    return isHtml(m_path) ? QStringLiteral("html") : isText(m_path) ? QStringLiteral("txt")
                                                                    : QStringLiteral("docx");
}

bool Document::plain() const
{
    return isText(m_path);
}

bool Document::modified() const
{
    return document() && document()->isModified();
}

int Document::words() const
{
    if (!document())
        return 0;
    static const QRegularExpression space(QStringLiteral("[\\s\\x{FFFC}]+"),
                                          QRegularExpression::UseUnicodePropertiesOption);
    return document()->toPlainText().split(space, Qt::SkipEmptyParts).size();
}

int Document::characters() const
{
    if (!document())
        return 0;
    QString text = document()->toPlainText();
    text.remove(QLatin1Char('\n'));
    text.remove(QChar::ObjectReplacementCharacter);
    return text.size();
}

bool Document::isDocument(const QString &path) const
{
    QFile file(path);
    if (path.endsWith(suffix, Qt::CaseInsensitive))
        return file.open(QIODevice::ReadOnly) && file.read(4) == QByteArray("PK\x03\x04");
    // Any text file, but not something else that was given the ending.
    if (isText(path))
        return file.open(QIODevice::ReadOnly) && !file.read(4096).contains('\0');
    return isHtml(path) && file.open(QIODevice::ReadOnly) && file.read(1024).contains(marker);
}

QVariantList Document::recent(int max, const QStringList &endings) const
{
    QStringList patterns;
    for (const QString &ending : endings)
        patterns << QLatin1Char('*') + ending;
    QFileInfoList found;
    QDirIterator files(FolderModel::documentArea(), patterns,
                       QDir::Files | QDir::NoSymLinks, QDirIterator::Subdirectories);
    const QString area = FolderModel::documentArea();
    while (files.hasNext()) {
        const QFileInfo file = files.nextFileInfo();
        // Nothing hidden, so nothing in the trash.
        if (!file.filePath().mid(area.size()).contains(QLatin1String("/.")))
            found << file;
    }
    std::sort(found.begin(), found.end(), [](const QFileInfo &a, const QFileInfo &b) {
        return a.lastModified() > b.lastModified();
    });

    QVariantList result;
    for (const QFileInfo &file : std::as_const(found)) {
        if (result.size() >= max)
            break;
        if (!isHtml(file.filePath()) || isDocument(file.filePath())) {
            result << QVariantMap{{QStringLiteral("path"), file.filePath()},
                                  {QStringLiteral("name"), file.completeBaseName()}};
        }
    }
    return result;
}

void Document::begin(const QString &folder)
{
    if (!document())
        return;
    const QString base = folder + QStringLiteral("/Untitled document");
    m_path = base + suffix;
    for (int number = 2; QFile::exists(m_path); ++number)
        m_path = base + QStringLiteral(" %1").arg(number) + suffix;
    m_onDisk = false;
    m_notice.clear();
    if (!m_tables.isEmpty()) {
        m_tables.clear();
        emit tablesChanged();
    }
    if (!m_images.isEmpty()) {
        m_images.clear();
        emit imagesChanged();
    }
    if (m_numbered) {
        m_numbered = false;
        emit numberedChanged();
    }
    document()->setHtml(withoutExternalContent(emptyHtml, document()->defaultFont()));
    setPageHeight(m_pageHeight);
    document()->clearUndoRedoStacks();
    document()->setModified(false);
    // Opened, not written.
    m_editedFrom = m_editedTo = -1;
    emit pathChanged();
}

QString Document::load(const QString &path)
{
    if (!document() || !isDocument(path))
        return tr("Albatross cannot open this file.");
    QFile file(path);
    if (file.size() > largestFile)
        return tr("This file is too big for Inks.");
    if (!file.open(QIODevice::ReadOnly))
        return tr("The file could not be read.");
    const QByteArray bytes = file.readAll();

    if (isText(path)) {
        QStringDecoder decode(QStringConverter::Utf8, QStringConverter::Flag::Stateless);
        QString text = decode(bytes);
        // Not UTF-8: older files are most often Latin-1.
        if (decode.hasError())
            text = QString::fromLatin1(bytes);
        if (text.startsWith(QChar::ByteOrderMark))
            text.remove(0, 1);
        text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
        document()->setPlainText(text);
        document()->clearUndoRedoStacks();
        document()->setModified(false);
        m_tables.clear();
        emit tablesChanged();
        m_images.clear();
        emit imagesChanged();
        m_numbered = false;
        emit numberedChanged();
        m_path = path;
        m_onDisk = true;
        m_notice.clear();
        // Opened, not written.
    m_editedFrom = m_editedTo = -1;
    emit pathChanged();
        return QString();
    }

    QString html;
    if (isHtml(path)) {
        html = QString::fromUtf8(bytes);
    } else {
        QTextDocument read;
        read.setDefaultFont(document()->defaultFont());
        if (!Docx::read(bytes, &read))
            return tr("Albatross cannot open this file.");
        html = read.toHtml();
    }
    document()->setHtml(withoutExternalContent(html, document()->defaultFont()));
    setPageHeight(m_pageHeight);
    document()->clearUndoRedoStacks();
    document()->setModified(false);
    m_tables = isHtml(path) ? QVariantList() : Docx::tables(bytes);
    emit tablesChanged();
    m_images = isHtml(path) ? QVariantList() : Docx::images(bytes);
    emit imagesChanged();
    m_numbered = !isHtml(path) && Docx::numberedHeadings(bytes);
    indentHeadings(false);
    document()->clearUndoRedoStacks();
    document()->setModified(false);
    emit numberedChanged();
    m_path = path;
    m_onDisk = true;
    m_notice.clear();
    // A file from another program may hold more than Inks can keep, so it is
    // left as it is, and changes are saved in a copy.
    if (!isHtml(path) && !Docx::madeByAlbatross(bytes)) {
        const QFileInfo info(path);
        const QString base = info.path() + QLatin1Char('/') + info.completeBaseName()
                + QStringLiteral(" copy");
        m_path = base + suffix;
        for (int number = 2; QFile::exists(m_path); ++number)
            m_path = base + QStringLiteral(" %1").arg(number) + suffix;
        m_onDisk = false;
        m_notice = tr("From another program: changes are saved in a copy");
    }
    // Opened, not written.
    m_editedFrom = m_editedTo = -1;
    emit pathChanged();
    return QString();
}

QString Document::save(const QString &title)
{
    return saveAs(title, kind());
}

QString Document::saveAs(const QString &title, const QString &wanted)
{
    if (!document() || m_path.isEmpty())
        return tr("There is no document to save.");

    const QString name = title.trimmed();
    if (name.isEmpty())
        return tr("Give the document a name.");
    if (name.contains(QLatin1Char('/')) || name.startsWith(QLatin1Char('.')))
        return tr("The name cannot contain / or start with a dot.");
    const QString was = kind();
    const QString becomes = wanted.isEmpty() ? was : wanted;
    if (becomes != was && becomes != QLatin1String("docx") && becomes != QLatin1String("txt"))
        return tr("Inks cannot keep a document as that.");

    const QString target = QFileInfo(m_path).path() + QLatin1Char('/') + name + endingOf(becomes);
    const QString old = m_path;
    const bool wasOnDisk = m_onDisk;
    if (becomes != was) {
        if (QFile::exists(target))
            return tr("Another file already has that name.");
        // Written from what is open, which is only changed once the file is there.
        const bool written = becomes == QLatin1String("txt")
                ? writePlain(target, plainTextOf(*document()))
                : writeDocx(target, *document(), m_tables, m_images, m_numbered);
        if (!written)
            return tr("The document could not be saved.");
        if (becomes == QLatin1String("txt")) {
            const QString text = plainTextOf(*document());
            document()->setPlainText(text);
            document()->clearUndoRedoStacks();
            if (!m_tables.isEmpty()) {
                m_tables.clear();
                emit tablesChanged();
            }
            if (!m_images.isEmpty()) {
                m_images.clear();
                emit imagesChanged();
            }
            if (m_numbered) {
                m_numbered = false;
                emit numberedChanged();
            }
        }
        m_path = target;
        m_onDisk = true;
        m_notice.clear();
        emit pathChanged();
        document()->setModified(false);
        if (wasOnDisk && QFile::exists(old))
            return FolderModel::moveToTrash(old);
        return QString();
    }

    if (name != this->name()) {
        // A change of upper and lower case only is the same file on a Mac.
        const bool sameFile = target.compare(m_path, Qt::CaseInsensitive) == 0;
        if (!sameFile && QFile::exists(target))
            return tr("Another file already has that name.");
        if (m_onDisk && QFile::exists(m_path) && !QFile::rename(m_path, target))
            return tr("The document could not be renamed.");
        m_path = target;
        emit pathChanged();
    }
    // Another document may have taken the name since this one was started.
    if (!m_onDisk && QFile::exists(m_path))
        return tr("Another file already has that name.");
    const bool written = isText(m_path) ? writePlain(m_path, plainTextOf(*document()))
            : isHtml(m_path) ? writeHtml(m_path, document()->toHtml())
                             : writeDocx(m_path, *document(), m_tables, m_images, m_numbered);
    if (!written)
        return tr("The document could not be saved.");
    m_onDisk = true;
    document()->setModified(false);
    return QString();
}

QTextCursor Document::cursor(int start, int end) const
{
    QTextCursor cursor(document());
    const int last = document()->characterCount() - 1;
    cursor.setPosition(qBound(0, start, last));
    cursor.setPosition(qBound(0, end, last), QTextCursor::KeepAnchor);
    return cursor;
}

int Document::headingLevel(int position) const
{
    if (!document())
        return 0;
    const int level = document()->findBlock(qBound(0, position, document()->characterCount() - 1))
                              .blockFormat().headingLevel();
    return level >= 1 && level <= Headings::highest ? level : 0;
}

void Document::setHeading(int start, int end, int level)
{
    if (!document())
        return;
    level = qBound(0, level, Headings::highest);
    const QFont font = document()->defaultFont();
    const double normal = font.pointSizeF() > 0 ? font.pointSizeF() : 14;
    const int last = document()->characterCount() - 1;
    const QTextBlock first = document()->findBlock(qBound(0, qMin(start, end), last));
    const QTextBlock lastBlock = document()->findBlock(qBound(0, qMax(start, end), last));

    QTextBlockFormat paragraph;
    paragraph.setHeadingLevel(level);
    QTextCharFormat look;
    look.setFontPointSize(Headings::size(level, normal));
    look.setFontWeight(level > 0 ? QFont::Bold : QFont::Normal);

    // One step for undo.
    QTextCursor edit(document());
    edit.beginEditBlock();
    for (QTextBlock block = first; block.isValid() && block.position() <= lastBlock.position();
         block = block.next()) {
        QTextCursor at(block);
        at.mergeBlockFormat(paragraph);
        // What is already written, and what is written next.
        at.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        at.mergeCharFormat(look);
        at.mergeBlockCharFormat(look);
    }
    edit.endEditBlock();
    m_pending.clear();
    emit pendingChanged();
}

QVariantList Document::headings() const
{
    QVariantList list;
    if (!document())
        return list;
    // How far each level has counted. A level that has not been used yet counts as 1, so
    // that a Title 3 straight after a Title 1 is 1.1.1.
    int counted[Headings::highest + 1] = {};
    for (QTextBlock block = document()->begin(); block.isValid(); block = block.next()) {
        const int level = block.blockFormat().headingLevel();
        if (level < 1 || level > Headings::highest)
            continue;
        QString text = block.text();
        text.remove(QChar::ObjectReplacementCharacter);
        text = text.simplified();
        if (text.isEmpty())
            continue;
        QString number;
        if (m_numbered) {
            ++counted[level];
            for (int deeper = level + 1; deeper <= Headings::highest; ++deeper)
                counted[deeper] = 0;
            for (int up = 1; up <= level; ++up) {
                counted[up] = qMax(counted[up], 1);
                number += (up > 1 ? QStringLiteral(".") : QString()) + QString::number(counted[up]);
            }
        }
        list.append(QVariantMap{{QStringLiteral("level"), level},
                                {QStringLiteral("text"), text.left(120)},
                                {QStringLiteral("position"), block.position()},
                                {QStringLiteral("number"), number}});
    }
    return list;
}

void Document::format(int start, int end, const QString &name, const QVariant &value)
{
    if (!document())
        return;
    if (start != end) {
        cursor(start, end).mergeCharFormat(charFormat(name, value));
        return;
    }
    if (start != m_pendingPosition)
        m_pending.clear();
    m_pendingPosition = start;
    m_pending.insert(name, value);
    emit pendingChanged();
}

// Gives newly typed text the formatting that was chosen before typing it. The
// text that follows inherits it.
void Document::applyPending(int position, int removed, int added)
{
    const int length = added - removed;
    if (m_pending.isEmpty() || length <= 0 || position > m_pendingPosition
        || position + added <= m_pendingPosition)
        return;

    QTextCharFormat format;
    for (auto it = m_pending.cbegin(); it != m_pending.cend(); ++it)
        format.merge(charFormat(it.key(), it.value()));
    const int start = m_pendingPosition;
    m_pending.clear();
    m_pendingPosition = -1;

    QTextCursor typed = cursor(start, start + length);
    typed.joinPreviousEditBlock();
    typed.mergeCharFormat(format);
    typed.endEditBlock();
    emit pendingChanged();
}

void Document::setAlignment(int start, int end, int alignment)
{
    if (!document())
        return;
    QTextBlockFormat format;
    format.setAlignment(Qt::Alignment(alignment));
    cursor(start, end).mergeBlockFormat(format);
}

bool Document::inList(int position, bool numbered) const
{
    if (!document())
        return false;
    const QTextList *list = cursor(position, position).currentList();
    const auto style = numbered ? QTextListFormat::ListDecimal : QTextListFormat::ListDisc;
    return list && list->format().style() == style;
}

void Document::toggleList(int start, int end, bool numbered)
{
    if (!document())
        return;
    QTextCursor selection = cursor(start, end);
    if (!inList(start, numbered)) {
        selection.createList(numbered ? QTextListFormat::ListDecimal : QTextListFormat::ListDisc);
        return;
    }
    selection.beginEditBlock();
    const QTextBlock last = document()->findBlock(selection.selectionEnd());
    for (QTextBlock block = document()->findBlock(selection.selectionStart()); block.isValid();
         block = block.next()) {
        if (QTextList *list = block.textList()) {
            list->remove(block);
            QTextCursor inBlock(block);
            QTextBlockFormat format = inBlock.blockFormat();
            format.setIndent(0);
            inBlock.setBlockFormat(format);
        }
        if (block == last)
            break;
    }
    selection.endEditBlock();
}

QString Document::insertLink(int start, int end, const QString &address)
{
    QString text = address.trimmed();
    if (text.isEmpty() || text.contains(QLatin1Char(' ')))
        return tr("Type a web or e-mail address.");
    static const QRegularExpression scheme(QStringLiteral("^(https?://|mailto:)"),
                                           QRegularExpression::CaseInsensitiveOption);
    if (!scheme.match(text).hasMatch()) {
        if (text.contains(QLatin1Char(':')))
            return tr("Only web and e-mail links can be added.");
        text.prepend(text.contains(QLatin1Char('@')) ? QStringLiteral("mailto:")
                                                     : QStringLiteral("https://"));
    }
    if (!document())
        return QString();

    QTextCursor selection = cursor(start, end);
    const QTextCharFormat before = selection.charFormat();
    QTextCharFormat link;
    link.setAnchor(true);
    link.setAnchorHref(text);
    link.setFontUnderline(true);
    link.setForeground(QColor(0x1a, 0x5f, 0xd6));

    if (selection.hasSelection()) {
        selection.mergeCharFormat(link);
    } else {
        QTextCharFormat combined = before;
        combined.merge(link);
        selection.insertText(address.trimmed(), combined);
        selection.insertText(QStringLiteral(" "), before);
    }
    return QString();
}

QVariantMap Document::pictureFrom(const QString &path) const
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    QImage image = reader.read();
    if (image.isNull())
        return {{QStringLiteral("error"), tr("The picture could not be read.")}};
    if (image.width() > maxImageWidth)
        image = image.scaledToWidth(maxImageWidth, Qt::SmoothTransformation);
    const bool alpha = image.hasAlphaChannel();
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, alpha ? "PNG" : "JPG", alpha ? -1 : 85);
    // On the page it starts out no wider than half of it.
    const double scale = image.width() > 360 ? 360.0 / image.width() : 1.0;
    return {{QStringLiteral("source"),
             QLatin1String(alpha ? "data:image/png;base64," : "data:image/jpeg;base64,")
                     + QString::fromLatin1(bytes.toBase64())},
            {QStringLiteral("width"), qRound(image.width() * scale)},
            {QStringLiteral("height"), qRound(image.height() * scale)}};
}

QString Document::insertImage(int position, const QString &imagePath)
{
    QImageReader reader(imagePath);
    reader.setAutoTransform(true);
    QImage image = reader.read();
    if (image.isNull())
        return tr("The picture could not be read.");
    if (image.width() > maxImageWidth)
        image = image.scaledToWidth(maxImageWidth, Qt::SmoothTransformation);

    // The picture is stored inside the document, so that it survives when the
    // original is moved.
    const bool alpha = image.hasAlphaChannel();
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, alpha ? "PNG" : "JPG", alpha ? -1 : 85);
    const QString data = QLatin1String(alpha ? "data:image/png;base64," : "data:image/jpeg;base64,")
            + QString::fromLatin1(bytes.toBase64());

    if (!document())
        return QString();
    document()->addResource(QTextDocument::ImageResource, QUrl(data), image);
    QTextImageFormat format;
    format.setName(data);
    format.setWidth(image.width());
    format.setHeight(image.height());
    cursor(position, position).insertImage(format);
    return QString();
}

void Document::paste(int start, int end)
{
    const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
    if (!document() || !mime)
        return;
    if (mime->hasHtml())
        cursor(start, end).insertHtml(withoutExternalContent(mime->html(), document()->defaultFont()));
    else if (mime->hasText())
        cursor(start, end).insertText(mime->text());
}

QVariantList Document::search(const QString &text)
{
    QVariantList found;
    if (m_marks)
        m_marks->setSearch(text);
    QTextDocument *doc = document();
    if (!doc || text.isEmpty())
        return found;
    for (QTextCursor at = doc->find(text, 0); !at.isNull(); at = doc->find(text, at))
        found.append(QVariantMap{{QStringLiteral("start"), at.selectionStart()},
                                 {QStringLiteral("end"), at.selectionEnd()}});
    return found;
}

void Document::markCurrent(int start, int end)
{
    if (m_marks)
        m_marks->setCurrent(start, end);
}

namespace {

QVariantMap misspelt(const QTextBlock &block, int start, int length)
{
    return {{QStringLiteral("start"), block.position() + start},
            {QStringLiteral("end"), block.position() + start + length},
            {QStringLiteral("word"), block.text().mid(start, length)}};
}

}

QVariantMap Document::nextMisspelt(int from) const
{
    const Spelling *spelling = Spelling::instance();
    QTextDocument *doc = document();
    if (!doc || !spelling || !spelling->active())
        return {};
    // From the place to the end, then from the beginning to the place.
    for (int round = 0; round < 2; ++round) {
        for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
            const QString text = block.text();
            for (const auto &[start, length] : Marks::words(text)) {
                const int at = block.position() + start;
                if ((round == 0 && at < from) || (round == 1 && at >= from))
                    continue;
                if (!spelling->correct(text.mid(start, length)))
                    return misspelt(block, start, length);
            }
        }
    }
    return {};
}

bool Document::editedAround(int position) const
{
    return m_editedFrom >= 0 && position >= m_editedFrom && position <= m_editedTo;
}

QVariantList Document::misspeltBetween(int from, int to, int writing) const
{
    const Spelling *spelling = Spelling::instance();
    QTextDocument *doc = document();
    QVariantList found;
    if (!doc || !spelling || !spelling->active())
        return found;
    for (QTextBlock block = doc->findBlock(std::max(0, from)); block.isValid() && block.position() <= to;
         block = block.next()) {
        const QString text = block.text();
        for (const auto &[start, length] : Marks::words(text)) {
            const int at = block.position() + start;
            if (at + length < from || at > to || (writing >= at && writing <= at + length)
                || spelling->correct(text.mid(start, length)))
                continue;
            found.append(QVariantMap{{QStringLiteral("start"), at}, {QStringLiteral("end"), at + length}});
            if (found.size() >= 400)
                return found;
        }
    }
    return found;
}

namespace {
// Marks the left margin of a title as the room for its number, so that only that is taken away.
constexpr int numberRoomProperty = QTextFormat::UserProperty + 10;
}

qreal Document::numberRoom(int level) const
{
    if (!document() || level < 1 || level > Headings::highest)
        return 0;
    QFont font = document()->defaultFont();
    const double normal = font.pointSizeF() > 0 ? font.pointSizeF() : 14;
    font.setPointSizeF(Headings::size(level, normal));
    font.setBold(true);
    const QFontMetricsF metrics(font);
    // As wide as "88.8.8", and a space after; at least as in the DOCX file
    // (docx.cpp: 432 twips and 144 more a level, at 96 to the inch).
    QString widest = QStringLiteral("88");
    for (int more = 1; more < level; ++more)
        widest += QStringLiteral(".8");
    const qreal word = (432 + 144 * (level - 1)) / 15.0;
    return qCeil(qMax(word, metrics.horizontalAdvance(widest) + metrics.height() * 0.5));
}

void Document::indentHeadings(bool joined)
{
    QTextDocument *doc = document();
    if (!doc)
        return;
    QTextCursor edit(doc);
    bool begun = false;
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        QTextBlockFormat format = block.blockFormat();
        const int level = format.headingLevel();
        const qreal wanted = m_numbered ? numberRoom(level) : 0;
        const bool marked = format.boolProperty(numberRoomProperty);
        if (wanted > 0 && marked && qFuzzyCompare(format.leftMargin(), wanted))
            continue;
        if (wanted <= 0 && !marked)
            continue;
        if (!begun) {
            // One step for undo with what made it so.
            if (joined)
                edit.joinPreviousEditBlock();
            else
                edit.beginEditBlock();
            begun = true;
        }
        if (wanted > 0) {
            format.setLeftMargin(wanted);
            format.setProperty(numberRoomProperty, true);
        } else {
            format.setLeftMargin(0);
            format.clearProperty(numberRoomProperty);
        }
        QTextCursor(block).setBlockFormat(format);
    }
    if (begun)
        edit.endEditBlock();
}

QVariantMap Document::misspeltAt(int position) const
{
    const Spelling *spelling = Spelling::instance();
    QTextDocument *doc = document();
    if (!doc || !spelling || !spelling->active())
        return {};
    const QTextBlock block = doc->findBlock(position);
    const QString text = block.text();
    for (const auto &[start, length] : Marks::words(text)) {
        const int at = block.position() + start;
        if (position >= at && position <= at + length && !spelling->correct(text.mid(start, length)))
            return misspelt(block, start, length);
    }
    return {};
}

void Document::replaceText(int start, int end, const QString &text)
{
    if (!document() || start < 0 || end < start)
        return;
    QTextCursor place = cursor(start, end);
    // The look of the word's first letter.
    QTextCursor first = cursor(start, start + 1);
    const QTextCharFormat look = first.charFormat();
    place.beginEditBlock();
    place.insertText(text, look);
    place.endEditBlock();
}
