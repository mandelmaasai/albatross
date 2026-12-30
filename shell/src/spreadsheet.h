#pragma once

#include "xlsx.h"

#include <QAbstractTableModel>
#include <QHash>
#include <QSet>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// The spreadsheet open in Cells. It is kept as an XLSX or a CSV file, which other
// programs read too. Only XLSX keeps the formatting of cells. A cell that starts with "=" is a formula, written as in Excel:
// numbers, "text", cells such as B2, ranges such as A1:A10, + - * / &,
// comparisons and the functions listed in functions.js.
class Spreadsheet : public QAbstractTableModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString path READ path NOTIFY pathChanged)
    Q_PROPERTY(QString name READ name NOTIFY pathChanged)
    Q_PROPERTY(bool modified READ modified NOTIFY stateChanged)
    // A new spreadsheet with nothing in it, which is not yet a file.
    Q_PROPERTY(bool blank READ blank NOTIFY stateChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY stateChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY stateChanged)
    // Changes with every edit, for bindings that ask about the content.
    Q_PROPERTY(int revision READ revision NOTIFY stateChanged)
    // "xlsx" or "csv".
    Q_PROPERTY(QString fileType READ fileType NOTIFY pathChanged)
    // Whether any cell has formatting, which a CSV file cannot keep.
    Q_PROPERTY(bool formatted READ formatted NOTIFY stateChanged)
    // What the user should know about the file, or empty.
    Q_PROPERTY(QString notice READ notice NOTIFY pathChanged)

public:
    enum Role { InputRole = Qt::UserRole + 1, NumberRole, ErrorRole, BoldRole, ItalicRole,
                UnderlineRole, AlignmentRole, SizeRole, FamilyRole, ColorRole, FillRole };

    explicit Spreadsheet(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString path() const { return m_path; }
    QString name() const;
    bool modified() const { return m_modified; }
    bool blank() const { return !m_onDisk && m_cells.isEmpty(); }
    QString fileType() const;
    bool formatted() const { return !m_formats.isEmpty(); }
    QString notice() const { return m_notice; }
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    int revision() const { return m_revision; }

    // What was typed, and what is shown.
    Q_INVOKABLE QString input(int row, int column) const;
    Q_INVOKABLE QString display(int row, int column) const;
    Q_INVOKABLE void set(int row, int column, const QString &text);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    // Copies a rectangle of cells, with tabs between them and a line for each row.
    Q_INVOKABLE void copy(int top, int left, int bottom, int right) const;
    // Pastes such text with its first cell in the given one.
    Q_INVOKABLE void paste(int row, int column);
    // "A", "B", ... "Z", "AA", ...
    Q_INVOKABLE static QString columnName(int column);
    // Adds empty rows, so that there is always one below the given row.
    Q_INVOKABLE void reach(int row);

    // The cells that have something in them, each as {row, column, text, shown}:
    // what was typed, and what it amounts to. For a table kept in a document.
    Q_INVOKABLE QVariantList contents() const;
    // Search: the cells whose shown text has the given text in it, whatever the
    // case, as {row, column}, row by row.
    Q_INVOKABLE QVariantList find(const QString &text) const;
    // Fills the cells from such a list, as if nothing had been done before.
    Q_INVOKABLE void fill(const QVariantList &cells);
    // Spell check (spelling.h), in cells of text alone, not in formulas: the next
    // misspelt word from a word in a cell on, row by row and going round to the
    // beginning, as {row, column, start, end, word}, or empty.
    Q_INVOKABLE QVariantMap nextMisspelt(int row, int column, int from) const;
    // Whether a cell is checked: what is typed in it is what it shows, and not a number.
    Q_INVOKABLE bool spellChecked(int row, int column) const;

    // The formatting of a cell, as bold, italic, underline, alignment, pointSize
    // and family.
    Q_INVOKABLE QVariantMap format(int row, int column) const;
    // Sets one of those on a rectangle of cells. Does nothing in a CSV file.
    Q_INVOKABLE void setFormat(int top, int left, int bottom, int right, const QString &name,
                               const QVariant &value);
    // Empties a rectangle of cells, keeping their formatting.
    Q_INVOKABLE void clear(int top, int left, int bottom, int right);

    // Changes the file to "xlsx" or "csv". A saved file is replaced, and the old
    // one moved to the trash. Returns a message if it cannot be done.
    Q_INVOKABLE QString setFileType(const QString &type);

    // Writes an empty spreadsheet. Returns false if the file cannot be written.
    static bool writeEmpty(const QString &path);

    // Starts an empty spreadsheet in a folder. Nothing is written until saved.
    Q_INVOKABLE void begin(const QString &folder);
    // These two return an empty string on success, otherwise a message.
    Q_INVOKABLE QString load(const QString &path);
    Q_INVOKABLE QString save(const QString &title);

signals:
    void pathChanged();
    void stateChanged();

private:
    // What a cell or a part of a formula amounts to.
    struct Value
    {
        enum Kind { Empty, Number, Text, Boolean, Error };
        Kind kind = Empty;
        // For Number and Boolean.
        double number = 0;
        // For Text, and the code for Error, such as "#DIV/0".
        QString text;
    };
    struct Change
    {
        qint64 cell;
        QString before;
        QString after;
        CellFormat formatBefore;
        CellFormat formatAfter;
    };
    class Formula;

    static qint64 key(int row, int column) { return (qint64(row) << 16) | column; }
    Value value(int row, int column) const;
    void put(qint64 cell, const QString &text, const CellFormat &format);
    // Makes changes that are undone and redone together.
    void change(const QList<Change> &changes);
    void changed();
    QByteArray toCsv() const;
    QByteArray toXlsx() const;
    bool write(const QString &path) const;
    // These fill the cells from the content of a file, or say why they cannot.
    QString readCsv(QByteArray bytes, QHash<qint64, QString> *cells);
    QString readXlsx(const QByteArray &bytes, QHash<qint64, QString> *cells,
                     QHash<qint64, CellFormat> *formats, bool *moreSheets) const;

    QHash<qint64, QString> m_cells;
    QHash<qint64, CellFormat> m_formats;
    QString m_notice;
    mutable QHash<qint64, Value> m_values;
    mutable QSet<qint64> m_working;
    QList<QList<Change>> m_undo;
    QList<QList<Change>> m_redo;
    int m_rows;
    int m_columns;
    QString m_path;
    bool m_onDisk = false;
    bool m_modified = false;
    int m_revision = 0;
    // As the file had them, so that saving does not change them.
    QChar m_separator = QLatin1Char(',');
    bool m_byteOrderMark = false;
    bool m_windowsLines = false;
};
