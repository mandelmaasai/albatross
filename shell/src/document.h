#pragma once

#include <QObject>
#include <QQuickTextDocument>
#include <QTextCursor>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// The document open in Inks. Documents are DOCX files. Those made by another
// program are never written over: changes are saved in a copy. HTML documents
// from earlier versions of Albatross are still opened and kept as HTML.
class Document : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *textDocument READ textDocument WRITE setTextDocument NOTIFY textDocumentChanged)
    Q_PROPERTY(QString path READ path NOTIFY pathChanged)
    Q_PROPERTY(QString name READ name NOTIFY pathChanged)
    Q_PROPERTY(bool modified READ modified NOTIFY modifiedChanged)
    // What the user should know about the file, or empty.
    Q_PROPERTY(QString notice READ notice NOTIFY pathChanged)
    // A new document with nothing in it, which is not yet a file.
    Q_PROPERTY(bool blank READ blank NOTIFY contentChanged)
    Q_PROPERTY(int words READ words NOTIFY contentChanged)
    Q_PROPERTY(int characters READ characters NOTIFY contentChanged)
    // Changes with every edit, for bindings that ask about the content.
    Q_PROPERTY(int revision READ revision NOTIFY contentChanged)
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
    bool blank() const;
    int words() const;
    int characters() const;
    int revision() const { return m_revision; }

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

    QVariantMap pending() const { return m_pending; }
    int pendingPosition() const { return m_pendingPosition; }

    // Sets "bold", "italic", "underline", "family" or "pointSize" on the text
    // between start and end, or on what is typed next if they are the same.
    Q_INVOKABLE void format(int start, int end, const QString &name, const QVariant &value);
    Q_INVOKABLE void setAlignment(int start, int end, int alignment);
    Q_INVOKABLE void toggleList(int start, int end, bool numbered);
    Q_INVOKABLE bool inList(int position, bool numbered) const;

    Q_INVOKABLE QString insertLink(int start, int end, const QString &address);
    Q_INVOKABLE QString insertImage(int position, const QString &imagePath);

    // Pastes without anything that would be fetched from the network.
    Q_INVOKABLE void paste(int start, int end);

signals:
    void textDocumentChanged();
    void pathChanged();
    void modifiedChanged();
    void contentChanged();
    void pendingChanged();

private:
    QTextDocument *document() const;
    QTextCursor cursor(int start, int end) const;
    void applyPending(int position, int removed, int added);

    QQuickTextDocument *m_textDocument = nullptr;
    QString m_path;
    QString m_notice;
    bool m_onDisk = false;
    int m_revision = 0;
    QVariantMap m_pending;
    int m_pendingPosition = -1;
};
