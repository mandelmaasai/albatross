#pragma once

#include <QAbstractTableModel>
#include <QHash>
#include <QSet>
#include <QtQml/qqmlregistration.h>

// The spreadsheet open in Cells. It is kept as a CSV file, which other programs
// read too. A cell that starts with "=" is a formula, written as in Excel:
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

public:
    enum Role { InputRole = Qt::UserRole + 1, NumberRole, ErrorRole };

    explicit Spreadsheet(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString path() const { return m_path; }
    QString name() const;
    bool modified() const { return m_modified; }
    bool blank() const { return !m_onDisk && m_cells.isEmpty(); }
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    int revision() const { return m_revision; }

    // What was typed, and what is shown.
    Q_INVOKABLE QString input(int row, int column) const;
    Q_INVOKABLE QString display(int row, int column) const;
    Q_INVOKABLE void set(int row, int column, const QString &text);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void copy(int row, int column) const;
    Q_INVOKABLE void paste(int row, int column);
    // "A", "B", ... "Z", "AA", ...
    Q_INVOKABLE static QString columnName(int column);
    // Adds empty rows, so that there is always one below the given row.
    Q_INVOKABLE void reach(int row);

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
    };
    class Formula;

    static qint64 key(int row, int column) { return (qint64(row) << 16) | column; }
    Value value(int row, int column) const;
    void put(qint64 cell, const QString &text);
    void changed();
    QByteArray toCsv() const;

    QHash<qint64, QString> m_cells;
    mutable QHash<qint64, Value> m_values;
    mutable QSet<qint64> m_working;
    QList<Change> m_undo;
    QList<Change> m_redo;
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
