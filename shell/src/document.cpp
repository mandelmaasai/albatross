#include "document.h"
#include "created.h"
#include "headings.h"
#include "inkobjects.h"
#include "docx.h"
#include "foldermodel.h"
#include "marks.h"
#include "spelling.h"

#include <QBuffer>
#include <QColor>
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
#include <QTextDocumentFragment>
#include <QTextFrame>
#include <QTextList>
#include <QAbstractTextDocumentLayout>
#include <QSet>

#include <algorithm>
#include <climits>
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
// Pictures that would be fetched from elsewhere taken away; those in the text stay.
void removeFetchedPictures(QTextDocument &document)
{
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
}

QString withoutExternalContent(const QString &html, const QFont &font)
{
    QTextDocument document;
    document.setDefaultFont(font);
    document.setHtml(html);
    removeFetchedPictures(document);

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
    else if (name == QLatin1String("color") && QColor::isValidColorName(value.toString()))
        format.setForeground(QColor::fromString(value.toString()));
    return format;
}

// The usual colour of the letters again: none of their own, piece by piece.
void clearColor(const QTextCursor &range)
{
    QTextDocument *document = range.document();
    const int start = range.selectionStart();
    const int end = range.selectionEnd();
    QTextCursor edit(document);
    edit.joinPreviousEditBlock();
    for (QTextBlock block = document->findBlock(start); block.isValid() && block.position() < end;
         block = block.next()) {
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const int from = qMax(start, fragment.position());
            const int to = qMin(end, fragment.position() + fragment.length());
            QTextCharFormat format = fragment.charFormat();
            if (from >= to || !format.hasProperty(QTextFormat::ForegroundBrush) || format.isAnchor())
                continue;
            format.clearForeground();
            QTextCursor piece(document);
            piece.setPosition(from);
            piece.setPosition(to, QTextCursor::KeepAnchor);
            piece.setCharFormat(format);
        }
    }
    edit.endEditBlock();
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
        // The paragraphs of tables and pictures are as high as these are.
        const auto handle = [this, doc] {
            if (QAbstractTextDocumentLayout *layout = doc->documentLayout())
                layout->registerHandler(InkObjects::type, this);
        };
        handle();
        connect(doc, &QTextDocument::documentLayoutChanged, this, handle);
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
                if (document() && document()->availableRedoSteps() == 0) {
                    keepObjectsApart(true);
                    indentHeadings(true);
                }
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
    m_heights.clear();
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
    QList<Docx::Place> places;
    if (isHtml(path)) {
        html = QString::fromUtf8(bytes);
    } else {
        QTextDocument read;
        read.setDefaultFont(document()->defaultFont());
        if (!Docx::read(bytes, &read, &places))
            return tr("Albatross cannot open this file.");
        html = read.toHtml();
    }
    m_heights.clear();
    document()->setHtml(withoutExternalContent(html, document()->defaultFont()));
    setPageHeight(m_pageHeight);
    m_tables = isHtml(path) ? QVariantList() : Docx::tables(bytes);
    m_images = isHtml(path) ? QVariantList() : Docx::images(bytes);
    // Each table and picture gets its paragraph where the file has it; one that the
    // file has nowhere comes at the end.
    QList<std::array<int, 3>> put;
    qsizetype table = 0;
    qsizetype image = 0;
    const auto anchored = [this](QVariantList &list, qsizetype at) {
        QVariantMap one = list.at(at).toMap();
        const int anchor = m_nextAnchor++;
        one.insert(QStringLiteral("anchor"), anchor);
        one.remove(QStringLiteral("y"));
        list[at] = one;
        return anchor;
    };
    for (const Docx::Place &place : std::as_const(places)) {
        if (place.kind == InkObjects::Table && table < m_tables.size())
            put.append({place.before, InkObjects::Table, anchored(m_tables, table++)});
        else if (place.kind == InkObjects::Picture && image < m_images.size())
            put.append({place.before, InkObjects::Picture, anchored(m_images, image++)});
    }
    for (; table < m_tables.size(); ++table)
        put.append({INT_MAX, InkObjects::Table, anchored(m_tables, table)});
    for (; image < m_images.size(); ++image)
        put.append({INT_MAX, InkObjects::Picture, anchored(m_images, image)});
    placeObjects(put);
    document()->clearUndoRedoStacks();
    document()->setModified(false);
    emit tablesChanged();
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
        QTextCursor range = cursor(start, end);
        if (name == QLatin1String("color") && value.toString().isEmpty()) {
            range.beginEditBlock();
            clearColor(range);
            range.endEditBlock();
        } else {
            range.mergeCharFormat(charFormat(name, value));
        }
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
    const bool usualColor = m_pending.contains(QStringLiteral("color"))
            && m_pending.value(QStringLiteral("color")).toString().isEmpty();
    const int start = m_pendingPosition;
    m_pending.clear();
    m_pendingPosition = -1;

    QTextCursor typed = cursor(start, start + length);
    typed.joinPreviousEditBlock();
    typed.mergeCharFormat(format);
    typed.endEditBlock();
    if (usualColor)
        clearColor(typed);
    emit pendingChanged();
}

QString Document::colorAt(int position) const
{
    if (!document())
        return QString();
    QTextCursor at = cursor(position, position);
    const QTextCharFormat format = at.charFormat();
    return format.hasProperty(QTextFormat::ForegroundBrush) && !format.isAnchor()
            ? format.foreground().color().name() : QString();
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

int Document::putAnswer(int start, int end)
{
    const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
    if (!document() || !mime || start < 0 || end < start)
        return -1;
    // The look of the first letter of the text asked about: its font and size.
    const QTextCharFormat look = cursor(start, start + 1).charFormat();

    QTextDocument answer;
    answer.setDefaultFont(document()->defaultFont());
    if (mime->hasHtml())
        answer.setHtml(withoutExternalContent(mime->html(), document()->defaultFont()));
    else if (mime->hasText())
        answer.setMarkdown(mime->text().trimmed(), QTextDocument::MarkdownDialectGitHub);
    else
        return -1;
    removeFetchedPictures(answer);
    // As the app shows what it quotes.
    static const QColor quoted(0x66, 0x66, 0x66);

    QTextCursor edit(&answer);
    for (QTextBlock block = answer.begin(); block.isValid(); block = block.next()) {
        QTextBlockFormat paragraph = block.blockFormat();
        const bool quote = paragraph.intProperty(QTextFormat::BlockQuoteLevel) > 0;
        const bool heading = paragraph.headingLevel() > 0;
        // No marks, indents or code boxes of their own.
        for (const int property : {int(QTextFormat::BlockQuoteLevel), int(QTextFormat::HeadingLevel),
                                   int(QTextFormat::BlockCodeFence), int(QTextFormat::BlockCodeLanguage),
                                   int(QTextFormat::BlockLeftMargin), int(QTextFormat::BlockIndent),
                                   int(QTextFormat::BackgroundBrush), int(QTextFormat::BlockTopMargin),
                                   int(QTextFormat::BlockBottomMargin)})
            paragraph.clearProperty(property);
        edit.setPosition(block.position());
        edit.setBlockFormat(paragraph);

        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const QTextCharFormat was = fragment.charFormat();
            if (was.isImageFormat())
                continue;
            QTextCharFormat now = look;
            now.setFontWeight(heading ? QFont::Bold : was.fontWeight());
            now.setFontItalic(was.fontItalic());
            now.setFontUnderline(was.fontUnderline());
            now.setFontStrikeOut(was.fontStrikeOut());
            now.clearBackground();
            if (was.hasProperty(QTextFormat::ForegroundBrush))
                now.setForeground(was.foreground());
            else if (quote)
                now.setForeground(quoted);
            else
                now.clearForeground();
            if (was.isAnchor()) {
                now.setAnchor(true);
                now.setAnchorHref(was.anchorHref());
                now.setFontUnderline(true);
            } else {
                now.setAnchor(false);
                now.clearProperty(QTextFormat::AnchorHref);
            }
            edit.setPosition(fragment.position());
            edit.setPosition(fragment.position() + fragment.length(), QTextCursor::KeepAnchor);
            edit.setCharFormat(now);
        }
    }

    // An empty line between paragraphs, as the app shows them, but not between the
    // points of a list. From the end, so that the places still hold.
    QList<int> ends;
    for (QTextBlock block = answer.begin(); block.isValid() && block.next().isValid();
         block = block.next()) {
        const QTextList *list = block.textList();
        if (!list || list != block.next().textList())
            ends.prepend(block.position() + block.length() - 1);
    }
    for (const int at : ends) {
        edit.setPosition(at);
        edit.insertBlock(QTextBlockFormat(), look);
    }

    QTextCursor place = cursor(start, end);
    place.beginEditBlock();
    place.insertFragment(QTextDocumentFragment(&answer));
    place.endEditBlock();
    return place.position() - start;
}

// ---- Tables and pictures, each in a paragraph of its own ----

namespace {

// The room above what is shown over the paragraph, as Editor.qml puts it there: more
// for a table, which has the letters of its columns above it; and below it.
constexpr qreal tableAbove = 32;
constexpr qreal pictureAbove = 12;
constexpr qreal objectBelow = 12;

QTextCharFormat objectFormat(int anchor, int kind)
{
    QTextCharFormat format;
    format.setObjectType(InkObjects::type);
    format.setProperty(InkObjects::idProperty, anchor);
    format.setProperty(InkObjects::kindProperty, kind);
    return format;
}

// Where the first table or picture in a paragraph is, or -1.
int objectIn(const QTextBlock &block, QTextCharFormat *format = nullptr)
{
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        if (fragment.charFormat().objectType() == InkObjects::type) {
            if (format)
                *format = fragment.charFormat();
            return fragment.position();
        }
    }
    return -1;
}

bool isObjectBlock(const QTextBlock &block)
{
    return block.isValid() && block.length() == 2 && objectIn(block) == block.position();
}

int anchorOf(const QTextBlock &block)
{
    QTextCharFormat format;
    return isObjectBlock(block) && objectIn(block, &format) >= 0
            ? format.intProperty(InkObjects::idProperty) : -1;
}

// Takes a paragraph away whole, keeping the look of those around it.
void removeBlock(const QTextBlock &block)
{
    QTextCursor cut(const_cast<QTextDocument *>(block.document()));
    const QTextBlock before = block.previous();
    const QTextBlock after = block.next();
    if (before.isValid()) {
        // Into the one before, which keeps its look.
        cut.setPosition(before.position() + before.length() - 1);
        cut.setPosition(block.position() + block.length() - 1, QTextCursor::KeepAnchor);
        cut.removeSelectedText();
    } else if (after.isValid()) {
        const QTextBlockFormat look = after.blockFormat();
        const QTextCharFormat letters = after.charFormat();
        cut.setPosition(block.position());
        cut.setPosition(after.position(), QTextCursor::KeepAnchor);
        cut.removeSelectedText();
        cut.setBlockFormat(look);
        cut.setBlockCharFormat(letters);
    } else {
        cut.setPosition(block.position());
        cut.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        cut.removeSelectedText();
        cut.setBlockFormat(QTextBlockFormat());
    }
}

} // namespace

QSizeF Document::intrinsicSize(QTextDocument *, int, const QTextFormat &format)
{
    // As narrow as can be: only the height makes room, and what is shown is over it.
    const int anchor = format.intProperty(InkObjects::idProperty);
    const qreal above = format.intProperty(InkObjects::kindProperty) == InkObjects::Table
            ? tableAbove : pictureAbove;
    return QSizeF(1, m_heights.value(anchor, 0) + above + objectBelow);
}

void Document::drawObject(QPainter *, const QRectF &, QTextDocument *, int, const QTextFormat &)
{
}

QTextBlock Document::blockOf(int anchor) const
{
    const int at = objectAt(anchor);
    return at >= 0 ? document()->findBlock(at) : QTextBlock();
}

int Document::objectAt(int anchor) const
{
    QTextDocument *doc = document();
    if (!doc)
        return -1;
    if (m_placesRevision != m_revision) {
        m_places.clear();
        for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
            QTextCharFormat format;
            const int at = objectIn(block, &format);
            if (at >= 0 && !m_places.contains(format.intProperty(InkObjects::idProperty)))
                m_places.insert(format.intProperty(InkObjects::idProperty), at);
        }
        m_placesRevision = m_revision;
    }
    return m_places.value(anchor, -1);
}

void Document::insertObject(QTextCursor &at, bool before, int anchor, int kind)
{
    QTextDocument *doc = document();
    const QTextBlock block = at.block();
    int where;
    if (before) {
        // The text moves into a new paragraph after the one that is left empty.
        where = block.position();
        at.setPosition(where);
        at.insertBlock(block.blockFormat(), block.charFormat());
    } else {
        at.setPosition(block.position() + block.length() - 1);
        at.insertBlock(QTextBlockFormat(), QTextCharFormat());
        where = at.position();
    }
    QTextCursor put(doc);
    put.setPosition(where);
    if (QTextList *list = put.block().textList())
        list->remove(put.block());
    put.setBlockFormat(QTextBlockFormat());
    put.setBlockCharFormat(QTextCharFormat());
    put.insertText(QString(QChar::ObjectReplacementCharacter), objectFormat(anchor, kind));
}

void Document::placeObjects(const QList<std::array<int, 3>> &places)
{
    QTextDocument *doc = document();
    if (!doc || places.isEmpty())
        return;
    const int count = doc->blockCount();
    QTextCursor edit(doc);
    edit.beginEditBlock();
    // Those after the last paragraph first, in order; then the rest from the last,
    // so that the numbers of the paragraphs before them stay right.
    for (const auto &[before, kind, anchor] : places) {
        if (before >= count) {
            QTextCursor at(doc);
            at.movePosition(QTextCursor::End);
            insertObject(at, false, anchor, kind);
        }
    }
    for (auto place = places.crbegin(); place != places.crend(); ++place) {
        const auto &[before, kind, anchor] = *place;
        if (before < count) {
            QTextCursor at(doc->findBlockByNumber(before));
            insertObject(at, true, anchor, kind);
        }
    }
    edit.endEditBlock();
    keepObjectsApart(false);
}

int Document::addObject(int position, int kind)
{
    QTextDocument *doc = document();
    if (!doc || !tablesAllowed() || (kind != InkObjects::Table && kind != InkObjects::Picture))
        return -1;
    const QTextBlock block = doc->findBlock(qBound(0, position, doc->characterCount() - 1));
    // In place of an empty line, which then comes after it, and otherwise after the
    // paragraph, also after a table or a picture.
    const bool before = block.length() == 1;
    const int anchor = m_nextAnchor++;
    QTextCursor at(block);
    at.beginEditBlock();
    insertObject(at, before, anchor, kind);
    at.endEditBlock();
    return anchor;
}

void Document::setObjectHeight(int anchor, qreal height)
{
    height = qMax<qreal>(0, height);
    if (m_heights.contains(anchor) && qFuzzyCompare(m_heights.value(anchor) + 1, height + 1))
        return;
    m_heights.insert(anchor, height);
    const int at = objectAt(anchor);
    if (at >= 0)
        document()->markContentsDirty(at, 1);
    ++m_layoutRevision;
    emit layoutChanged();
}

void Document::moveObject(int anchor, int position, bool before)
{
    QTextDocument *doc = document();
    const QTextBlock own = blockOf(anchor);
    if (!own.isValid())
        return;
    const QTextBlock target = doc->findBlock(qBound(0, position, doc->characterCount() - 1));
    if (!target.isValid() || target == own || (before && target.previous() == own)
            || (!before && target.next() == own))
        return;
    QTextCharFormat format;
    objectIn(own, &format);
    const int kind = format.intProperty(InkObjects::kindProperty);

    QTextCursor edit(doc);
    edit.beginEditBlock();
    QTextCursor place(doc);
    place.setPosition(before ? target.position() : target.position() + target.length() - 1);
    removeBlock(own);
    insertObject(place, before, anchor, kind);
    edit.endEditBlock();
}

void Document::stepObject(int anchor, int by)
{
    const QTextBlock own = blockOf(anchor);
    if (!own.isValid() || by == 0)
        return;
    const QTextBlock target = by < 0 ? own.previous() : own.next();
    // Not past the empty line at the end, which is there to write after it.
    if (!target.isValid() || (by > 0 && !target.next().isValid() && target.length() == 1))
        return;
    moveObject(anchor, target.position(), by < 0);
}

void Document::removeObject(int anchor)
{
    const QTextBlock own = blockOf(anchor);
    if (!own.isValid())
        return;
    QTextCursor edit(document());
    edit.beginEditBlock();
    removeBlock(own);
    edit.endEditBlock();
}

int Document::objectBeside(int position, bool before) const
{
    QTextDocument *doc = document();
    if (!doc)
        return -1;
    const QTextBlock block = doc->findBlock(qBound(0, position, doc->characterCount() - 1));
    if (before)
        return position == block.position() ? anchorOf(block.previous()) : -1;
    return position == block.position() + block.length() - 1 ? anchorOf(block.next()) : -1;
}

int Document::outsideObject(int position, int from) const
{
    QTextDocument *doc = document();
    if (!doc)
        return -1;
    const QTextBlock block = doc->findBlock(qBound(0, position, doc->characterCount() - 1));
    if (!isObjectBlock(block))
        return -1;
    const QTextBlock above = block.previous();
    const QTextBlock below = block.next();
    const int end = above.isValid() ? above.position() + above.length() - 1 : -1;
    // On in the way it was going.
    if (from < block.position())
        return below.isValid() ? below.position() : end;
    return above.isValid() ? end : below.isValid() ? below.position() : -1;
}

void Document::keepObjectsApart(bool joined)
{
    QTextDocument *doc = document();
    if (!doc || !tablesAllowed())
        return;
    QTextCursor edit(doc);
    bool begun = false;
    const auto begin = [&] {
        if (begun)
            return;
        // One step for undo with what made it so.
        if (joined)
            edit.joinPreviousEditBlock();
        else
            edit.beginEditBlock();
        begun = true;
    };
    // One thing at a time, then from the top again, as the paragraphs change.
    for (int round = 0; round < 10000; ++round) {
        bool changed = false;
        QSet<int> seen;
        for (QTextBlock block = doc->begin(); block.isValid() && !changed; block = block.next()) {
            QTextCharFormat format;
            const int at = objectIn(block, &format);
            if (at < 0)
                continue;
            const int anchor = format.intProperty(InkObjects::idProperty);
            QTextCursor fix(doc);
            if (seen.contains(anchor)) {
                // The same one twice, as from pasting: only the first is kept.
                begin();
                fix.setPosition(at);
                fix.setPosition(at + 1, QTextCursor::KeepAnchor);
                fix.removeSelectedText();
                changed = true;
            } else if (at > block.position()) {
                // Text before it: that stays a paragraph above.
                begin();
                fix.setPosition(at);
                fix.insertBlock(QTextBlockFormat(), QTextCharFormat());
                changed = true;
            } else if (block.length() > 2) {
                // Text after it: a paragraph below.
                begin();
                QTextCursor next(doc);
                next.setPosition(at + 2);
                fix.setPosition(at + 1);
                fix.insertBlock(block.blockFormat(), next.charFormat());
                fix.setPosition(at);
                fix.setBlockFormat(QTextBlockFormat());
                changed = true;
            } else if (block.blockFormat().headingLevel() != 0 || block.textList()) {
                // Not a title, nor in a list.
                begin();
                fix.setPosition(at);
                if (QTextList *list = block.textList())
                    list->remove(block);
                fix.setBlockFormat(QTextBlockFormat());
                changed = true;
            }
            seen.insert(anchor);
        }
        if (!changed)
            break;
    }
    // A paragraph after the last one, to write after it.
    if (isObjectBlock(doc->lastBlock())) {
        begin();
        QTextCursor end(doc);
        end.movePosition(QTextCursor::End);
        end.insertBlock(QTextBlockFormat(), QTextCharFormat());
    }
    if (begun)
        edit.endEditBlock();
}
