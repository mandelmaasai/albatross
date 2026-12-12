#include "spreadsheet.h"
#include "foldermodel.h"

#include <QClipboard>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStringDecoder>

#include <cmath>

namespace {

const QString suffix = QStringLiteral(".csv");
constexpr int visibleRows = 100;
constexpr int visibleColumns = 26;
// Larger files are refused rather than cut off, which would lose data.
constexpr qint64 largestFile = 2 * 1024 * 1024;
constexpr int mostRows = 20000;
constexpr int mostColumns = 200;
// How far a formula may lead through other formulas.
constexpr int deepest = 500;

// A number as typed, with a point or a comma before the decimals.
bool toNumber(const QString &text, double *number)
{
    static const QRegularExpression pattern(QStringLiteral("^\\s*[-+]?(\\d+([.,]\\d*)?|[.,]\\d+)\\s*$"));
    if (!pattern.match(text).hasMatch())
        return false;
    *number = text.trimmed().replace(QLatin1Char(','), QLatin1Char('.')).toDouble();
    return true;
}

} // namespace

// Reads one formula from left to right.
class Spreadsheet::Formula
{
public:
    Formula(const Spreadsheet &sheet, const QString &text) : m_sheet(sheet), m_text(text) {}

    Value result()
    {
        Value value;
        value.number = expression();
        skipSpaces();
        if (m_error.isEmpty() && m_at < m_text.size())
            fail();
        if (m_error.isEmpty() && !std::isfinite(value.number))
            m_error = QStringLiteral("#ERROR");
        value.error = m_error;
        value.isNumber = m_error.isEmpty();
        return value;
    }

private:
    void fail(const QString &error = QStringLiteral("#ERROR"))
    {
        if (m_error.isEmpty())
            m_error = error;
        m_at = m_text.size();
    }

    void skipSpaces()
    {
        while (m_at < m_text.size() && m_text.at(m_at).isSpace())
            ++m_at;
    }

    bool take(char wanted)
    {
        skipSpaces();
        if (m_at >= m_text.size() || m_text.at(m_at) != QLatin1Char(wanted))
            return false;
        ++m_at;
        return true;
    }

    QString match(const QRegularExpression &pattern)
    {
        skipSpaces();
        const auto found = pattern.matchView(QStringView(m_text).mid(m_at), 0,
                QRegularExpression::NormalMatch, QRegularExpression::AnchorAtOffsetMatchOption);
        if (!found.hasMatch())
            return QString();
        m_at += found.capturedLength();
        return found.captured();
    }

    double expression()
    {
        double value = term();
        for (;;) {
            if (take('+'))
                value += term();
            else if (take('-'))
                value -= term();
            else
                return value;
        }
    }

    double term()
    {
        double value = factor();
        for (;;) {
            if (take('*')) {
                value *= factor();
            } else if (take('/')) {
                const double divisor = factor();
                if (divisor == 0)
                    fail(QStringLiteral("#DIV/0"));
                else
                    value /= divisor;
            } else {
                return value;
            }
        }
    }

    double factor()
    {
        static const QRegularExpression number(QStringLiteral("\\d+(\\.\\d*)?|\\.\\d+"));
        static const QRegularExpression word(QStringLiteral("[A-Za-z]+(?=\\s*\\()"));
        if (++m_depth > 100) {
            fail();
            return 0;
        }
        double value = 0;
        if (take('-')) {
            value = -factor();
        } else if (take('+')) {
            value = factor();
        } else if (take('(')) {
            value = expression();
            if (!take(')'))
                fail();
        } else if (const QString name = match(word); !name.isEmpty()) {
            value = function(name.toUpper());
        } else if (int row = 0, column = 0; reference(&row, &column)) {
            const Value cell = m_sheet.value(row, column);
            if (!cell.error.isEmpty())
                fail(cell.error);
            else if (!cell.isNumber && !cell.isEmpty)
                fail();
            value = cell.number;
        } else if (const QString digits = match(number); !digits.isEmpty()) {
            value = digits.toDouble();
        } else {
            fail();
        }
        --m_depth;
        return value;
    }

    bool reference(int *row, int *column)
    {
        static const QRegularExpression pattern(QStringLiteral("[A-Za-z]{1,2}\\d{1,5}"));
        const QString found = match(pattern);
        if (found.isEmpty())
            return false;
        int letters = 0;
        int across = 0;
        while (found.at(letters).isLetter())
            across = across * 26 + found.at(letters++).toUpper().unicode() - 'A' + 1;
        *column = across - 1;
        *row = found.mid(letters).toInt() - 1;
        if (*row < 0)
            fail();
        return true;
    }

    // Only numbers count in a function. Text and empty cells are passed over.
    double function(const QString &name)
    {
        QList<double> numbers;
        take('(');
        do {
            const qsizetype before = m_at;
            int row = 0, column = 0, lastRow = 0, lastColumn = 0;
            if (reference(&row, &column) && take(':')) {
                if (!reference(&lastRow, &lastColumn)) {
                    fail();
                    break;
                }
                // Outside the sheet there is nothing to add.
                const int bottom = std::min(std::max(row, lastRow), m_sheet.m_rows - 1);
                const int right = std::min(std::max(column, lastColumn), m_sheet.m_columns - 1);
                for (int r = std::min(row, lastRow); r <= bottom; ++r) {
                    for (int c = std::min(column, lastColumn); c <= right; ++c) {
                        if (!m_sheet.m_cells.contains(key(r, c)))
                            continue;
                        const Value cell = m_sheet.value(r, c);
                        if (!cell.error.isEmpty())
                            fail(cell.error);
                        else if (cell.isNumber)
                            numbers << cell.number;
                    }
                }
            } else {
                m_at = before;
                numbers << expression();
            }
        } while (take(',') || take(';'));
        if (!take(')'))
            fail();

        double sum = 0;
        for (const double number : std::as_const(numbers))
            sum += number;
        if (name == QLatin1String("SUM"))
            return sum;
        if (name == QLatin1String("COUNT"))
            return numbers.size();
        if (name == QLatin1String("AVERAGE")) {
            if (numbers.isEmpty())
                fail(QStringLiteral("#DIV/0"));
            return numbers.isEmpty() ? 0 : sum / numbers.size();
        }
        if (name == QLatin1String("MIN"))
            return numbers.isEmpty() ? 0 : *std::min_element(numbers.cbegin(), numbers.cend());
        if (name == QLatin1String("MAX"))
            return numbers.isEmpty() ? 0 : *std::max_element(numbers.cbegin(), numbers.cend());
        fail(QStringLiteral("#NAME"));
        return 0;
    }

    const Spreadsheet &m_sheet;
    const QString m_text;
    qsizetype m_at = 0;
    int m_depth = 0;
    QString m_error;
};

Spreadsheet::Spreadsheet(QObject *parent)
    : QAbstractTableModel(parent)
    , m_rows(visibleRows)
    , m_columns(visibleColumns)
{
}

int Spreadsheet::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows;
}

int Spreadsheet::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_columns;
}

QHash<int, QByteArray> Spreadsheet::roleNames() const
{
    return {{Qt::DisplayRole, "display"}, {InputRole, "input"}, {NumberRole, "isNumber"}};
}

QVariant Spreadsheet::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();
    if (role == Qt::DisplayRole)
        return display(index.row(), index.column());
    if (role == InputRole)
        return input(index.row(), index.column());
    if (role == NumberRole)
        return value(index.row(), index.column()).isNumber;
    return QVariant();
}

QString Spreadsheet::input(int row, int column) const
{
    return m_cells.value(key(row, column));
}

Spreadsheet::Value Spreadsheet::value(int row, int column) const
{
    const qint64 cell = key(row, column);
    const auto known = m_values.constFind(cell);
    if (known != m_values.constEnd())
        return *known;

    const QString text = m_cells.value(cell);
    Value result;
    if (text.isEmpty()) {
        result.isEmpty = true;
    } else if (text.startsWith(QLatin1Char('='))) {
        // A formula that needs itself, directly or through others.
        if (m_working.contains(cell))
            return Value{0, QStringLiteral("#CYCLE")};
        if (m_working.size() >= deepest || text.size() > 500)
            return Value{0, QStringLiteral("#ERROR")};
        m_working.insert(cell);
        result = Formula(*this, text.mid(1)).result();
        m_working.remove(cell);
    } else {
        result.isNumber = toNumber(text, &result.number);
    }
    m_values.insert(cell, result);
    return result;
}

QString Spreadsheet::display(int row, int column) const
{
    const QString text = input(row, column);
    if (!text.startsWith(QLatin1Char('=')))
        return text;
    const Value result = value(row, column);
    return result.error.isEmpty() ? QString::number(result.number, 'g', 12) : result.error;
}

void Spreadsheet::put(qint64 cell, const QString &text)
{
    if (text.isEmpty())
        m_cells.remove(cell);
    else
        m_cells.insert(cell, text);
}

void Spreadsheet::changed()
{
    // Any formula may depend on what changed.
    m_values.clear();
    m_modified = true;
    ++m_revision;
    emit dataChanged(index(0, 0), index(m_rows - 1, m_columns - 1));
    emit stateChanged();
}

void Spreadsheet::set(int row, int column, const QString &text)
{
    if (row < 0 || row >= m_rows || column < 0 || column >= m_columns)
        return;
    const qint64 cell = key(row, column);
    const QString before = m_cells.value(cell);
    if (text == before)
        return;
    m_undo << Change{cell, before, text};
    if (m_undo.size() > 200)
        m_undo.removeFirst();
    m_redo.clear();
    put(cell, text);
    changed();
}

void Spreadsheet::undo()
{
    if (m_undo.isEmpty())
        return;
    const Change change = m_undo.takeLast();
    put(change.cell, change.before);
    m_redo << change;
    changed();
}

void Spreadsheet::redo()
{
    if (m_redo.isEmpty())
        return;
    const Change change = m_redo.takeLast();
    put(change.cell, change.after);
    m_undo << change;
    changed();
}

void Spreadsheet::copy(int row, int column) const
{
    QGuiApplication::clipboard()->setText(input(row, column));
}

void Spreadsheet::paste(int row, int column)
{
    // One cell at a time, so only the first line.
    const QString text = QGuiApplication::clipboard()->text().section(QLatin1Char('\n'), 0, 0);
    if (!text.isEmpty())
        set(row, column, text);
}

QString Spreadsheet::columnName(int column)
{
    QString name;
    for (int rest = column; rest >= 0; rest = rest / 26 - 1)
        name.prepend(QChar(u'A' + rest % 26));
    return name;
}

void Spreadsheet::reach(int row)
{
    if (row < m_rows - 1 || m_rows >= mostRows)
        return;
    beginInsertRows(QModelIndex(), m_rows, m_rows + 19);
    m_rows += 20;
    endInsertRows();
}

QString Spreadsheet::name() const
{
    return QFileInfo(m_path).completeBaseName();
}

void Spreadsheet::begin(const QString &folder)
{
    const QString base = folder + QStringLiteral("/Untitled spreadsheet");
    m_path = base + suffix;
    for (int number = 2; QFile::exists(m_path); ++number)
        m_path = base + QStringLiteral(" %1").arg(number) + suffix;
    m_onDisk = false;
    emit pathChanged();
}

QString Spreadsheet::load(const QString &path)
{
    const QString refusal = tr("Albatross cannot open this file.");
    const QFileInfo info(path);
    const QString area = FolderModel::documentArea();
    if (!path.endsWith(suffix, Qt::CaseInsensitive)
            || !info.canonicalFilePath().startsWith(area + QLatin1Char('/')))
        return refusal;
    if (info.size() > largestFile)
        return tr("This file is too big for Cells.");
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return tr("The file could not be read.");

    QByteArray bytes = file.readAll();
    const bool byteOrderMark = bytes.startsWith("\xEF\xBB\xBF");
    if (byteOrderMark)
        bytes.remove(0, 3);
    QStringDecoder decoder(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    const QString text = decoder(bytes);
    // Saving would spoil letters that could not be read.
    if (decoder.hasError() || bytes.contains('\0'))
        return refusal;

    // Some countries separate with semicolons. Keep what the first line uses.
    int commas = 0;
    int semicolons = 0;
    bool quoted = false;
    for (const QChar c : text) {
        if (c == QLatin1Char('"'))
            quoted = !quoted;
        else if (!quoted && c == QLatin1Char('\n'))
            break;
        else if (!quoted && c == QLatin1Char(','))
            ++commas;
        else if (!quoted && c == QLatin1Char(';'))
            ++semicolons;
    }
    const QChar separator = QLatin1Char(semicolons > commas ? ';' : ',');

    QHash<qint64, QString> cells;
    int row = 0;
    int column = 0;
    int width = 0;
    int height = 0;
    QString field;
    quoted = false;
    auto endField = [&] {
        if (!field.isEmpty()) {
            cells.insert(key(row, column), field);
            width = std::max(width, column + 1);
            height = row + 1;
        }
        field.clear();
    };
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (quoted) {
            if (c != QLatin1Char('"'))
                field += c;
            else if (i + 1 < text.size() && text.at(i + 1) == c)
                field += text.at(++i);
            else
                quoted = false;
        } else if (c == QLatin1Char('"') && field.isEmpty()) {
            quoted = true;
        } else if (c == separator) {
            endField();
            if (++column >= mostColumns)
                return tr("This file is too big for Cells.");
        } else if (c == QLatin1Char('\n')) {
            endField();
            column = 0;
            if (++row >= mostRows && i + 1 < text.size())
                return tr("This file is too big for Cells.");
        } else if (c != QLatin1Char('\r')) {
            field += c;
        }
    }
    endField();

    beginResetModel();
    m_cells = cells;
    m_values.clear();
    m_rows = std::max(visibleRows, height + 20);
    m_columns = std::max(visibleColumns, width);
    endResetModel();
    m_undo.clear();
    m_redo.clear();
    m_separator = separator;
    m_byteOrderMark = byteOrderMark;
    m_windowsLines = text.contains(QLatin1String("\r\n"));
    m_path = path;
    m_onDisk = true;
    m_modified = false;
    ++m_revision;
    emit pathChanged();
    emit stateChanged();
    return QString();
}

QByteArray Spreadsheet::toCsv() const
{
    int height = 0;
    int width = 0;
    for (auto cell = m_cells.keyBegin(); cell != m_cells.keyEnd(); ++cell) {
        height = std::max(height, int(*cell >> 16) + 1);
        width = std::max(width, int(*cell & 0xffff) + 1);
    }
    QString text;
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            QString field = input(row, column);
            if (field.contains(m_separator) || field.contains(QLatin1Char('"'))
                    || field.contains(QLatin1Char('\n'))) {
                field.replace(QLatin1Char('"'), QLatin1String("\"\""));
                field = QLatin1Char('"') + field + QLatin1Char('"');
            }
            if (column > 0)
                text += m_separator;
            text += field;
        }
        text += m_windowsLines ? QLatin1String("\r\n") : QLatin1String("\n");
    }
    return (m_byteOrderMark ? QByteArray("\xEF\xBB\xBF") : QByteArray()) + text.toUtf8();
}

QString Spreadsheet::save(const QString &title)
{
    if (m_path.isEmpty())
        return tr("There is no spreadsheet to save.");

    const QString name = title.trimmed();
    if (name.isEmpty())
        return tr("Give the spreadsheet a name.");
    if (name.contains(QLatin1Char('/')) || name.startsWith(QLatin1Char('.')))
        return tr("The name cannot contain / or start with a dot.");

    const QString target = QFileInfo(m_path).path() + QLatin1Char('/') + name + suffix;
    if (name != this->name()) {
        // A change of upper and lower case only is the same file on a Mac.
        const bool sameFile = target.compare(m_path, Qt::CaseInsensitive) == 0;
        if (!sameFile && QFile::exists(target))
            return tr("Another file already has that name.");
        if (m_onDisk && QFile::exists(m_path) && !QFile::rename(m_path, target))
            return tr("The spreadsheet could not be renamed.");
        m_path = target;
        emit pathChanged();
    }
    // Another file may have taken the name since this one was started.
    if (!m_onDisk && QFile::exists(m_path))
        return tr("Another file already has that name.");
    QSaveFile file(m_path);
    const QByteArray bytes = toCsv();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return tr("The spreadsheet could not be saved.");
    m_onDisk = true;
    m_modified = false;
    emit stateChanged();
    return QString();
}
