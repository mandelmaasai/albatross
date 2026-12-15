#include "document.h"
#include "created.h"
#include "docx.h"
#include "foldermodel.h"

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
#include <QTextBlock>
#include <QTextDocument>
#include <QTextFrame>
#include <QTextList>

#include <algorithm>
#include <QUrl>

namespace {

const QByteArray marker = R"(<meta name="generator" content="Albatross" />)";
const QString suffix = QStringLiteral(".docx");
const QString oldSuffix = QStringLiteral(".html");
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

bool writeDocx(const QString &path, const QTextDocument &document)
{
    const QByteArray bytes = Docx::write(document);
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
    if (QTextDocument *doc = document()) {
        connect(doc, &QTextDocument::contentsChanged, this, [this] {
            ++m_revision;
            emit contentChanged();
        });
        connect(doc, &QTextDocument::modificationChanged, this, &Document::modifiedChanged);
        connect(doc, &QTextDocument::contentsChange, this, &Document::applyPending);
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
    return !m_onDisk && (!document() || document()->isEmpty());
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
    document()->setHtml(withoutExternalContent(emptyHtml, document()->defaultFont()));
    document()->clearUndoRedoStacks();
    document()->setModified(false);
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
    document()->clearUndoRedoStacks();
    document()->setModified(false);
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
    emit pathChanged();
    return QString();
}

QString Document::save(const QString &title)
{
    if (!document() || m_path.isEmpty())
        return tr("There is no document to save.");

    const QString name = title.trimmed();
    if (name.isEmpty())
        return tr("Give the document a name.");
    if (name.contains(QLatin1Char('/')) || name.startsWith(QLatin1Char('.')))
        return tr("The name cannot contain / or start with a dot.");

    const QString target = QFileInfo(m_path).path() + QLatin1Char('/') + name
            + (isHtml(m_path) ? oldSuffix : suffix);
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
    if (!(isHtml(m_path) ? writeHtml(m_path, document()->toHtml())
                         : writeDocx(m_path, *document())))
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
