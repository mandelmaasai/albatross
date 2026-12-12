#include "spreadsheet.h"
#include "foldermodel.h"

#include <QClipboard>
#include <QDate>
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

// Reads one formula from left to right and works it out on the way. Mistakes in
// a value, such as dividing by zero, travel along as values, so that IF and
// IFERROR can pass them by. A formula that cannot be read is "#ERROR".
class Spreadsheet::Formula
{
public:
    Formula(const Spreadsheet &sheet, const QString &text) : m_sheet(sheet), m_text(text) {}

    Value result()
    {
        const Value value = expression();
        skipSpaces();
        if (m_broken || m_at < m_text.size())
            return error("#ERROR");
        // A formula that only points at an empty cell shows 0.
        return value.kind == Value::Empty ? number(0) : value;
    }

private:
    // An argument of a function: a range of cells, or a value.
    struct Argument
    {
        bool isRange = false;
        int top = 0, left = 0, bottom = 0, right = 0;
        Value value;
    };

    static Value number(double n)
    {
        if (!std::isfinite(n))
            return error("#ERROR");
        return Value{Value::Number, n, QString()};
    }
    static Value boolean(bool b) { return Value{Value::Boolean, b ? 1.0 : 0.0, QString()}; }
    static Value string(const QString &s) { return Value{Value::Text, 0, s}; }
    static Value error(const char *code) { return Value{Value::Error, 0, QLatin1String(code)}; }

    // As a number, for arithmetic.
    static Value asNumber(const Value &value)
    {
        double n = 0;
        switch (value.kind) {
        case Value::Empty: return number(0);
        case Value::Number:
        case Value::Boolean: return number(value.number);
        case Value::Text: return toNumber(value.text, &n) ? number(n) : error("#VALUE");
        case Value::Error: break;
        }
        return value;
    }

    static QString asText(const Value &value)
    {
        switch (value.kind) {
        case Value::Number: return QString::number(value.number, 'g', 12);
        case Value::Boolean: return value.number != 0 ? QStringLiteral("TRUE") : QStringLiteral("FALSE");
        case Value::Text:
        case Value::Error: return value.text;
        case Value::Empty: break;
        }
        return QString();
    }

    // Numbers come before text, as in Excel. Text ignores upper and lower case.
    static int compare(Value a, Value b)
    {
        if (a.kind == Value::Empty)
            a = b.kind == Value::Text ? string(QString()) : number(0);
        if (b.kind == Value::Empty)
            b = a.kind == Value::Text ? string(QString()) : number(0);
        const bool textA = a.kind == Value::Text;
        const bool textB = b.kind == Value::Text;
        if (textA != textB)
            return textA ? 1 : -1;
        if (textA)
            return QString::compare(a.text, b.text, Qt::CaseInsensitive);
        return a.number < b.number ? -1 : a.number > b.number ? 1 : 0;
    }

    static bool holds(const QString &op, int order)
    {
        if (op == QLatin1String("="))
            return order == 0;
        if (op == QLatin1String("<>"))
            return order != 0;
        if (op == QLatin1String("<"))
            return order < 0;
        if (op == QLatin1String(">"))
            return order > 0;
        if (op == QLatin1String("<="))
            return order <= 0;
        return order >= 0;
    }

    void broken()
    {
        m_broken = true;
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

    // Lowest first: comparisons, &, + and -, * and /.
    Value expression()
    {
        static const QRegularExpression comparison(QStringLiteral("<>|<=|>=|=|<|>"));
        Value value = joined();
        for (;;) {
            const QString op = match(comparison);
            if (op.isEmpty())
                return value;
            const Value other = joined();
            if (value.kind != Value::Error)
                value = other.kind == Value::Error ? other : boolean(holds(op, compare(value, other)));
        }
    }

    Value joined()
    {
        Value value = sum();
        while (take('&')) {
            const Value other = sum();
            if (value.kind != Value::Error) {
                const QString both = asText(value) + asText(other);
                value = other.kind == Value::Error ? other
                        : both.size() > 10000 ? error("#VALUE") : string(both);
            }
        }
        return value;
    }

    static Value calculate(const Value &a, const Value &b, char op)
    {
        const Value x = asNumber(a);
        if (x.kind == Value::Error)
            return x;
        const Value y = asNumber(b);
        if (y.kind == Value::Error)
            return y;
        switch (op) {
        case '+': return number(x.number + y.number);
        case '-': return number(x.number - y.number);
        case '*': return number(x.number * y.number);
        }
        return y.number == 0 ? error("#DIV/0") : number(x.number / y.number);
    }

    Value sum()
    {
        Value value = product();
        for (;;) {
            if (take('+'))
                value = calculate(value, product(), '+');
            else if (take('-'))
                value = calculate(value, product(), '-');
            else
                return value;
        }
    }

    Value product()
    {
        Value value = factor();
        for (;;) {
            if (take('*'))
                value = calculate(value, factor(), '*');
            else if (take('/'))
                value = calculate(value, factor(), '/');
            else
                return value;
        }
    }

    Value factor()
    {
        static const QRegularExpression digits(QStringLiteral("\\d+(\\.\\d*)?|\\.\\d+"));
        static const QRegularExpression call(QStringLiteral("[A-Za-z]+(?=\\s*\\()"));
        static const QRegularExpression truth(QStringLiteral("(TRUE|FALSE)(?![A-Za-z0-9])"),
                                              QRegularExpression::CaseInsensitiveOption);
        if (++m_depth > 100) {
            broken();
            return error("#ERROR");
        }
        Value value;
        int row = 0, column = 0;
        QString found;
        if (take('-')) {
            value = calculate(number(0), factor(), '-');
        } else if (take('+')) {
            value = factor();
        } else if (take('(')) {
            value = expression();
            if (!take(')'))
                broken();
        } else if (take('"')) {
            value = quoted();
        } else if (!(found = match(call)).isEmpty()) {
            value = function(found.toUpper());
        } else if (!(found = match(truth)).isEmpty()) {
            value = boolean(found.compare(QLatin1String("TRUE"), Qt::CaseInsensitive) == 0);
        } else if (reference(&row, &column)) {
            value = m_sheet.value(row, column);
        } else if (!(found = match(digits)).isEmpty()) {
            value = number(found.toDouble());
        } else {
            broken();
        }
        --m_depth;
        return value;
    }

    // After the opening quote. Two quotes make one.
    Value quoted()
    {
        QString result;
        while (m_at < m_text.size()) {
            const QChar c = m_text.at(m_at++);
            if (c != QLatin1Char('"')) {
                result += c;
            } else if (m_at < m_text.size() && m_text.at(m_at) == c) {
                result += c;
                ++m_at;
            } else {
                return string(result);
            }
        }
        broken();
        return error("#ERROR");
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
            broken();
        return true;
    }

    Argument argument()
    {
        Argument result;
        const qsizetype before = m_at;
        int row = 0, column = 0, lastRow = 0, lastColumn = 0;
        if (reference(&row, &column)) {
            const bool range = take(':');
            if (range && !reference(&lastRow, &lastColumn))
                broken();
            if (!range) {
                lastRow = row;
                lastColumn = column;
            }
            skipSpaces();
            const bool alone = m_at >= m_text.size() || QStringLiteral(",;)").contains(m_text.at(m_at));
            if (range || alone) {
                result.isRange = true;
                result.top = std::min(row, lastRow);
                result.left = std::min(column, lastColumn);
                result.bottom = std::max(row, lastRow);
                result.right = std::max(column, lastColumn);
                return result;
            }
        }
        // Part of something longer, such as A1+1.
        m_at = before;
        result.value = expression();
        return result;
    }

    // An argument where one value is wanted.
    Value single(const Argument &argument) const
    {
        if (!argument.isRange)
            return argument.value;
        if (argument.top != argument.bottom || argument.left != argument.right)
            return error("#VALUE");
        return m_sheet.value(argument.top, argument.left);
    }

    // Calls back with the value of every filled cell in a range.
    template<typename Visit>
    void eachCell(const Argument &range, Visit visit) const
    {
        // Outside the sheet there is nothing.
        const int bottom = std::min(range.bottom, m_sheet.m_rows - 1);
        const int right = std::min(range.right, m_sheet.m_columns - 1);
        for (int row = range.top; row <= bottom; ++row) {
            for (int column = range.left; column <= right; ++column) {
                if (m_sheet.m_cells.contains(key(row, column)))
                    visit(m_sheet.value(row, column));
            }
        }
    }

    // What counts for SUM and its like: numbers in cells, and values written in
    // the formula. Text in cells is passed over.
    Value numbers(const QList<Argument> &arguments, QList<double> *result) const
    {
        Value problem;
        for (const Argument &argument : arguments) {
            if (argument.isRange) {
                eachCell(argument, [&](const Value &cell) {
                    if (cell.kind == Value::Number)
                        *result << cell.number;
                    else if (cell.kind == Value::Error)
                        problem = cell;
                });
            } else {
                const Value value = asNumber(argument.value);
                if (value.kind == Value::Error)
                    problem = value;
                else
                    *result << value.number;
            }
        }
        return problem;
    }

    // Whether a cell meets the condition of SUMIF and COUNTIF, such as ">5",
    // "<>0" or "apple*".
    static bool meets(const Value &cell, const Value &condition)
    {
        if (condition.kind != Value::Text)
            return cell.kind != Value::Empty && cell.kind != Value::Text && compare(cell, condition) == 0;

        static const QRegularExpression parts(QStringLiteral("^(<>|<=|>=|=|<|>)?(.*)$"),
                                              QRegularExpression::DotMatchesEverythingOption);
        const auto found = parts.match(condition.text);
        const QString op = found.captured(1).isEmpty() ? QStringLiteral("=") : found.captured(1);
        const QString wanted = found.captured(2);
        double n = 0;
        if (toNumber(wanted, &n)) {
            const Value value = asNumber(cell);
            if (cell.kind == Value::Empty || value.kind != Value::Number)
                return op == QLatin1String("<>");
            return holds(op, compare(value, number(n)));
        }
        if (op == QLatin1String("=") || op == QLatin1String("<>")) {
            const QRegularExpression pattern(QRegularExpression::wildcardToRegularExpression(
                    wanted, QRegularExpression::UnanchoredWildcardConversion),
                    QRegularExpression::CaseInsensitiveOption);
            const auto match = pattern.match(asText(cell), 0, QRegularExpression::NormalMatch,
                                             QRegularExpression::AnchorAtOffsetMatchOption);
            const bool same = match.hasMatch() && match.capturedLength() == asText(cell).size();
            return same == (op == QLatin1String("="));
        }
        return cell.kind == Value::Text && holds(op, compare(cell, string(wanted)));
    }

    Value function(const QString &name)
    {
        QList<Argument> arguments;
        take('(');
        if (!take(')')) {
            do {
                arguments << argument();
            } while (!m_broken && (take(',') || take(';')));
            if (!take(')'))
                broken();
        }
        if (m_broken)
            return error("#ERROR");

        const qsizetype count = arguments.size();
        auto is = [&name](const char *other) { return name == QLatin1String(other); };
        // The value of argument i, or what is used when it is left out.
        auto value = [&](qsizetype i, const Value &otherwise = Value()) {
            return i < count ? single(arguments.at(i)) : otherwise;
        };

        if (is("SUM") || is("AVERAGE") || is("MIN") || is("MAX")) {
            QList<double> list;
            const Value problem = numbers(arguments, &list);
            if (problem.kind == Value::Error)
                return problem;
            double total = 0;
            for (const double n : std::as_const(list))
                total += n;
            if (is("SUM"))
                return number(total);
            if (is("AVERAGE"))
                return list.isEmpty() ? error("#DIV/0") : number(total / list.size());
            if (list.isEmpty())
                return number(0);
            return number(is("MIN") ? *std::min_element(list.cbegin(), list.cend())
                                    : *std::max_element(list.cbegin(), list.cend()));
        }
        if (is("COUNT") || is("COUNTA")) {
            const bool all = is("COUNTA");
            int found = 0;
            for (const Argument &argument : std::as_const(arguments)) {
                if (argument.isRange) {
                    eachCell(argument, [&](const Value &cell) {
                        if (all ? cell.kind != Value::Empty : cell.kind == Value::Number)
                            ++found;
                    });
                } else if (all || asNumber(argument.value).kind == Value::Number) {
                    ++found;
                }
            }
            return number(found);
        }
        if (is("IF")) {
            if (count < 2 || count > 3)
                return error("#ERROR");
            const Value test = asNumber(value(0));
            if (test.kind == Value::Error)
                return test;
            return test.number != 0 ? value(1) : value(2, boolean(false));
        }
        if (is("IFERROR")) {
            if (count != 2)
                return error("#ERROR");
            const Value first = value(0);
            return first.kind == Value::Error ? value(1) : first;
        }
        if (is("AND") || is("OR")) {
            QList<bool> list;
            Value problem;
            for (const Argument &argument : std::as_const(arguments)) {
                if (argument.isRange) {
                    eachCell(argument, [&](const Value &cell) {
                        if (cell.kind == Value::Number || cell.kind == Value::Boolean)
                            list << (cell.number != 0);
                        else if (cell.kind == Value::Error)
                            problem = cell;
                    });
                } else {
                    const Value truth = asNumber(argument.value);
                    if (truth.kind == Value::Error)
                        problem = truth;
                    else
                        list << (truth.number != 0);
                }
            }
            if (problem.kind == Value::Error)
                return problem;
            if (list.isEmpty())
                return error("#VALUE");
            return boolean(is("AND") ? !list.contains(false) : list.contains(true));
        }
        if (is("COUNTIF") || is("SUMIF")) {
            const bool sums = is("SUMIF");
            if (count < 2 || count > (sums ? 3 : 2) || !arguments.at(0).isRange
                    || (count == 3 && !arguments.at(2).isRange))
                return error("#ERROR");
            const Argument &tested = arguments.at(0);
            const Argument &added = count == 3 ? arguments.at(2) : tested;
            const Value condition = value(1);
            if (condition.kind == Value::Error)
                return condition;
            const int bottom = std::min(tested.bottom, m_sheet.m_rows - 1);
            const int right = std::min(tested.right, m_sheet.m_columns - 1);
            double total = 0;
            int found = 0;
            for (int row = tested.top; row <= bottom; ++row) {
                for (int column = tested.left; column <= right; ++column) {
                    if (!meets(m_sheet.value(row, column), condition))
                        continue;
                    ++found;
                    if (!sums)
                        continue;
                    const int across = added.left + column - tested.left;
                    const int down = added.top + row - tested.top;
                    if (down >= m_sheet.m_rows || across >= m_sheet.m_columns)
                        continue;
                    const Value cell = m_sheet.value(down, across);
                    if (cell.kind == Value::Error)
                        return cell;
                    if (cell.kind == Value::Number)
                        total += cell.number;
                }
            }
            return number(sums ? total : found);
        }
        if (is("VLOOKUP")) {
            if (count < 3 || count > 4 || !arguments.at(1).isRange)
                return error("#ERROR");
            const Value wanted = value(0);
            const Argument &table = arguments.at(1);
            const Value across = asNumber(value(2));
            // Left out means "about": the first column is sorted.
            const Value about = asNumber(value(3, boolean(true)));
            for (const Value &part : {wanted, across, about}) {
                if (part.kind == Value::Error)
                    return part;
            }
            const int column = int(across.number) - 1;
            if (column < 0 || column > table.right - table.left)
                return error("#REF");
            const int bottom = std::min(table.bottom, m_sheet.m_rows - 1);
            int best = -1;
            for (int row = table.top; row <= bottom; ++row) {
                const Value cell = m_sheet.value(row, table.left);
                if (cell.kind == Value::Empty || (cell.kind == Value::Text) != (wanted.kind == Value::Text))
                    continue;
                const int order = compare(cell, wanted);
                if (about.number == 0) {
                    if (order == 0) {
                        best = row;
                        break;
                    }
                } else if (order <= 0) {
                    best = row;
                } else {
                    break;
                }
            }
            return best < 0 ? error("#N/A") : m_sheet.value(best, table.left + column);
        }
        if (is("ROUND")) {
            if (count < 1 || count > 2)
                return error("#ERROR");
            const Value x = asNumber(value(0));
            const Value places = asNumber(value(1, number(0)));
            if (x.kind == Value::Error)
                return x;
            if (places.kind == Value::Error)
                return places;
            const double scale = std::pow(10.0, std::clamp(int(places.number), -10, 10));
            return number(std::round(x.number * scale) / scale);
        }
        if (is("CONCAT") || is("CONCATENATE")) {
            QString all;
            Value problem;
            auto add = [&](const Value &part) {
                if (part.kind == Value::Error)
                    problem = part;
                else if (all.size() <= 10000)
                    all += asText(part);
            };
            for (const Argument &argument : std::as_const(arguments)) {
                if (argument.isRange)
                    eachCell(argument, add);
                else
                    add(argument.value);
            }
            if (problem.kind == Value::Error)
                return problem;
            return all.size() > 10000 ? error("#VALUE") : string(all);
        }
        if (is("LEFT") || is("RIGHT")) {
            if (count < 1 || count > 2)
                return error("#ERROR");
            const Value text = value(0);
            const Value length = asNumber(value(1, number(1)));
            if (text.kind == Value::Error)
                return text;
            if (length.kind == Value::Error || length.number < 0)
                return error("#VALUE");
            const int letters = int(std::min(length.number, 10000.0));
            return string(is("LEFT") ? asText(text).left(letters) : asText(text).right(letters));
        }
        if (is("LEN") || is("TRIM")) {
            if (count != 1)
                return error("#ERROR");
            const Value text = value(0);
            if (text.kind == Value::Error)
                return text;
            return is("LEN") ? number(asText(text).size()) : string(asText(text).simplified());
        }
        if (is("TODAY")) {
            // Written out, as there are no date formats to show a number as.
            return count == 0 ? string(QDate::currentDate().toString(Qt::ISODate)) : error("#ERROR");
        }
        return error("#NAME");
    }

    const Spreadsheet &m_sheet;
    const QString m_text;
    qsizetype m_at = 0;
    int m_depth = 0;
    bool m_broken = false;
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
    return {{Qt::DisplayRole, "display"}, {InputRole, "input"}, {NumberRole, "isNumber"},
            {ErrorRole, "isError"}};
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
        return value(index.row(), index.column()).kind == Value::Number;
    if (role == ErrorRole)
        return value(index.row(), index.column()).kind == Value::Error;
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
    double number = 0;
    if (text.isEmpty()) {
        return result;
    } else if (text.startsWith(QLatin1Char('='))) {
        // A formula that needs itself, directly or through others.
        if (m_working.contains(cell))
            return Value{Value::Error, 0, QStringLiteral("#CYCLE")};
        if (m_working.size() >= deepest || text.size() > 500)
            return Value{Value::Error, 0, QStringLiteral("#ERROR")};
        m_working.insert(cell);
        result = Formula(*this, text.mid(1)).result();
        m_working.remove(cell);
    } else if (toNumber(text, &number)) {
        result = Value{Value::Number, number, QString()};
    } else if (text.compare(QLatin1String("TRUE"), Qt::CaseInsensitive) == 0
               || text.compare(QLatin1String("FALSE"), Qt::CaseInsensitive) == 0) {
        result = Value{Value::Boolean, text.size() == 4 ? 1.0 : 0.0, QString()};
    } else {
        result = Value{Value::Text, 0, text};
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
    switch (result.kind) {
    case Value::Number: return QString::number(result.number, 'g', 12);
    case Value::Boolean: return result.number != 0 ? QStringLiteral("TRUE") : QStringLiteral("FALSE");
    default: return result.text;
    }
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
