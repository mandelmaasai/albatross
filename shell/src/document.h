#pragma once

#include <array>

#include <QObject>
#include <QPointer>
#include <QHash>
#include <QTextBlock>
#include <QQuickTextDocument>
#include <QTextCursor>
#include <QTextObjectInterface>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class Marks;

// The document open in Inks. Documents are DOCX files. Those made by another
// program are never written over: changes are saved in a copy. HTML documents
// from earlier versions of Albatross are still opened and kept as HTML. A TXT
// file is plain text with no formatting, tables or pictures.
class Document : public QObject, public QTextObjectInterface
{
    Q_OBJECT
    Q_INTERFACES(QTextObjectInterface)
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *textDocument READ textDocument WRITE setTextDocument NOTIFY textDocumentChanged)
    Q_PROPERTY(QString path READ path NOTIFY pathChanged)
    Q_PROPERTY(QString name READ name NOTIFY pathChanged)
    Q_PROPERTY(bool modified READ modified NOTIFY modifiedChanged)
    // What the user should know about the file, or empty.
    Q_PROPERTY(QString notice READ notice NOTIFY pathChanged)
    // The tables, each as {anchor, x, rows, columns, cells}, and the pictures, each as
    // {anchor, x, width, height, source}. Each has a paragraph of its own in the text
    // (inkobjects.h), found by its anchor, and is shown over it; x is from the left
    // edge of the page. Changing them counts as a change of the document, so that it
    // is saved. One whose paragraph has been taken away is not shown or saved.
    Q_PROPERTY(QVariantList tables READ tables WRITE setTables NOTIFY tablesChanged)
    Q_PROPERTY(QVariantList images READ images WRITE setImages NOTIFY imagesChanged)
    // Changes when the paragraphs of tables and pictures get another height.
    Q_PROPERTY(int layoutRevision READ layoutRevision NOTIFY layoutChanged)
    // Old HTML documents and TXT files cannot keep tables or floating pictures.
    Q_PROPERTY(bool tablesAllowed READ tablesAllowed NOTIFY pathChanged)
    // "docx", "txt" or "html": what the file is kept as.
    Q_PROPERTY(QString kind READ kind NOTIFY pathChanged)
    // A TXT file has no formatting at all.
    Q_PROPERTY(bool plain READ plain NOTIFY pathChanged)
    // A new document with nothing in it, which is not yet a file.
    Q_PROPERTY(bool blank READ blank NOTIFY contentChanged)
    Q_PROPERTY(int words READ words NOTIFY contentChanged)
    Q_PROPERTY(int characters READ characters NOTIFY contentChanged)
    // Changes with every edit, for bindings that ask about the content.
    Q_PROPERTY(int revision READ revision NOTIFY contentChanged)
    // The titles are numbered 1, 1.1, 1.1.1 and so on. Only DOCX keeps that.
    Q_PROPERTY(bool numbered READ numbered WRITE setNumbered NOTIFY numberedChanged)
    // Formatting chosen without a selection, for what is typed next.
    Q_PROPERTY(QVariantMap pending READ pending NOTIFY pendingChanged)
    Q_PROPERTY(int pendingPosition READ pendingPosition NOTIFY pendingChanged)

public:
    using QObject::QObject;

    // Writes an empty document. Returns false if the file cannot be written.
    static bool writeEmpty(const QString &path);

    QQuickTextDocument *textDocument() const { return m_textDocument; }
    void setTextDocument(QQuickTextDocument *textDocument);

    QString path() const { return m_path; }
    QString name() const;
    bool modified() const;
    QString notice() const { return m_notice; }
    QVariantList tables() const { return m_tables; }
    void setTables(const QVariantList &tables);
    bool tablesAllowed() const;
    QString kind() const;
    bool plain() const;
    QVariantList images() const { return m_images; }
    void setImages(const QVariantList &images);
    // A picture from a file, ready to float: {source, width, height}, or {error}.
    // It is made smaller if it is large, and kept inside the document.
    Q_INVOKABLE QVariantMap pictureFrom(const QString &path) const;
    bool blank() const;
    int words() const;
    int characters() const;
    int revision() const { return m_revision; }
    bool numbered() const { return m_numbered; }
    void setNumbered(bool numbered);

    Q_INVOKABLE bool isDocument(const QString &path) const;

    // The files with these endings changed last, newest first, as {path, name}.
    // Looks through the whole document area, but does not follow links.
    // Of the HTML files only Albatross's own documents count.
    Q_INVOKABLE QVariantList recent(int max, const QStringList &endings) const;

    // Starts an empty document in a folder. Nothing is written until it is saved.
    Q_INVOKABLE void begin(const QString &folder);

    // These two return an empty string on success, otherwise a message.
    Q_INVOKABLE QString load(const QString &path);
    Q_INVOKABLE QString save(const QString &title);
    // Saves under a name and as "docx" or "txt". Changing the kind writes the new
    // file and moves the old one to the trash. Going to TXT removes the
    // formatting, tables and pictures for good.
    Q_INVOKABLE QString saveAs(const QString &title, const QString &kind);

    QVariantMap pending() const { return m_pending; }
    int pendingPosition() const { return m_pendingPosition; }

    // Sets "bold", "italic", "underline", "family", "pointSize" or "color" (#rrggbb,
    // or empty for the usual) on the text between start and end, or on what is
    // typed next if they are the same.
    Q_INVOKABLE void format(int start, int end, const QString &name, const QVariant &value);
    // The colour of the letters at a place, as #rrggbb, or empty for the usual.
    Q_INVOKABLE QString colorAt(int position) const;
    Q_INVOKABLE void setAlignment(int start, int end, int alignment);
    Q_INVOKABLE void toggleList(int start, int end, bool numbered);
    Q_INVOKABLE bool inList(int position, bool numbered) const;

    // Normal text is 0, Title 1 to Title 4 are 1 to 4.
    Q_INVOKABLE int headingLevel(int position) const;
    // Gives the paragraphs between start and end a level, with the look of it.
    Q_INVOKABLE void setHeading(int start, int end, int level);
    // The headings in order, each as {level, text, position, number}, for the table of
    // content. The number is "1.2" and so on, or empty if the titles are not numbered.
    Q_INVOKABLE QVariantList headings() const;

    Q_INVOKABLE QString insertLink(int start, int end, const QString &address);
    Q_INVOKABLE QString insertImage(int position, const QString &imagePath);

    // The height in pixels that a page has in the layout, or 0 for text that is not in
    // pages. Lines are never cut by the end of a page: what does not fit moves to the
    // next, after the bottom and top margins.
    Q_INVOKABLE void setPageHeight(qreal height);

    // Pastes without anything that would be fetched from the network.
    Q_INVOKABLE void paste(int start, int end);

    // Search: every place the text is found, as {start, end}, in order, each
    // marked in the document; an empty text takes the marks away. And the one at
    // hand, marked more strongly.
    Q_INVOKABLE QVariantList search(const QString &text);
    Q_INVOKABLE void markCurrent(int start, int end);

    // Spell check (spelling.h): the next misspelt word from a place, going round
    // to the beginning, and the one at a place, each {start, end, word}, or empty.
    Q_INVOKABLE QVariantMap nextMisspelt(int from) const;
    Q_INVOKABLE QVariantMap misspeltAt(int position) const;
    // Every misspelt word from one place to another, each {start, end}, at most 400:
    // what is seen of the page, where Editor.qml draws the wavy lines. The word at
    // "writing", where somebody is writing, is left out until the cursor has left it.
    Q_INVOKABLE QVariantList misspeltBetween(int from, int to, int writing = -1) const;
    // Whether a place is in what the last change of the text put there, or where it
    // took something away: where the cursor is while somebody writes. Not after opening.
    Q_INVOKABLE bool editedAround(int position) const;
    // The room before a numbered title, where Editor.qml draws its number, in pixels.
    Q_INVOKABLE qreal numberRoom(int level) const;
    // Puts a word in place of what is there, in the same look, as one step to undo.
    Q_INVOKABLE void replaceText(int start, int end, const QString &text);
    // The answer of an AI assistant, as copied in its app (HTML, or else Markdown), in
    // place of the text asked about, as one step to undo: lists, bold, italic, links
    // and colours kept, in the look of the text it replaces; what was quoted without
    // its marks, grey as in the app. How long it is in the document, or -1.
    Q_INVOKABLE int putAnswer(int start, int end);

    // Tables and pictures (inkobjects.h). A paragraph for one, after the paragraph
    // at a place, as one step to undo; its anchor, or -1.
    Q_INVOKABLE int addObject(int position, int kind);
    // Where the paragraph of one is in the text, or -1 if it is not there.
    Q_INVOKABLE int objectAt(int anchor) const;
    // The height of what is shown over it, which its paragraph makes room for.
    Q_INVOKABLE void setObjectHeight(int anchor, qreal height);
    // Moves one before or after the paragraph at a place, as one step to undo.
    Q_INVOKABLE void moveObject(int anchor, int position, bool before);
    // Moves one past the paragraph above it (-1) or below it (1).
    Q_INVOKABLE void stepObject(int anchor, int by);
    // Takes the paragraph of one away, as one step to undo.
    Q_INVOKABLE void removeObject(int anchor);
    // The one right before a place at the start of a paragraph (before), or right
    // after a place at its end, as Backspace and Delete would join them; or -1.
    Q_INVOKABLE int objectBeside(int position, bool before) const;
    // The cursor does not stay in the paragraph of one: where it goes instead, coming
    // from a place, or -1 if a place is not in such a paragraph.
    Q_INVOKABLE int outsideObject(int position, int from) const;
    int layoutRevision() const { return m_layoutRevision; }

    QSizeF intrinsicSize(QTextDocument *doc, int position, const QTextFormat &format) override;
    void drawObject(QPainter *painter, const QRectF &rect, QTextDocument *doc, int position,
                    const QTextFormat &format) override;

signals:
    void textDocumentChanged();
    void pathChanged();
    void modifiedChanged();
    void contentChanged();
    void pendingChanged();
    void tablesChanged();
    void imagesChanged();
    void numberedChanged();
    void layoutChanged();

private:
    QTextDocument *document() const;
    QTextCursor cursor(int start, int end) const;
    void applyPending(int position, int removed, int added);

    QQuickTextDocument *m_textDocument = nullptr;
    // Made on the text document, and gone with it.
    QPointer<Marks> m_marks;
    QString m_path;
    QString m_notice;
    bool m_onDisk = false;
    int m_revision = 0;
    int m_editedFrom = -1;
    int m_editedTo = -1;
    bool m_numbered = false;
    // Numbered titles start after their number, as in Word, and the rest at the margin.
    // Kept in step whenever the text changes, joined to the step that changed it.
    void indentHeadings(bool joined);
    bool m_indenting = false;
    QVariantMap m_pending;
    QVariantList m_tables;
    QVariantList m_images;
    // Text is never beside a table or a picture, and there is a paragraph after the
    // last; joined to the step that changed it.
    void keepObjectsApart(bool joined);
    // Puts a paragraph for a table or a picture at the start of a paragraph (before)
    // or at its end.
    void insertObject(QTextCursor &at, bool before, int anchor, int kind);
    // The paragraphs of the tables and pictures from a file, each {before, kind,
    // anchor}: before the paragraph with that number.
    void placeObjects(const QList<std::array<int, 3>> &places);
    QTextBlock blockOf(int anchor) const;
    QHash<int, qreal> m_heights;
    // Where each one is, as found at m_placesRevision.
    mutable QHash<int, int> m_places;
    mutable int m_placesRevision = -1;
    int m_nextAnchor = 1;
    int m_layoutRevision = 0;
    int m_pendingPosition = -1;
    qreal m_pageHeight = 0;
};
