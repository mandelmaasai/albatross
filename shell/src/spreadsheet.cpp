#include "spreadsheet.h"
#include "created.h"
#include "foldermodel.h"
#include "spelling.h"

#include <QClipboard>
#include <QColor>
#include <QDate>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStringDecoder>

#include <algorithm>
#include <cmath>

namespace {

const QString usualFamily = QStringLiteral("Arial");
constexpr int usualSize = 12;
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
        static const QRegularExpression pattern(QStringLiteral("\\$?[A-Za-z]{1,2}\\$?\\d{1,5}"));
        QString found = match(pattern);
        if (found.isEmpty())
            return false;
        // $ keeps a cell in place when formulas are copied in other programs.
        found.remove(QLatin1Char('$'));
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
            {ErrorRole, "isError"}, {BoldRole, "bold"}, {ItalicRole, "italic"},
            {UnderlineRole, "underline"}, {AlignmentRole, "alignment"}, {SizeRole, "pointSize"},
            {FamilyRole, "family"}, {ColorRole, "textColor"}, {FillRole, "fillColor"}};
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
    // In the delegate, which is a rectangle with a colour of its own.
    if (role == ColorRole)
        return format(index.row(), index.column()).value(QStringLiteral("color"));
    if (role == FillRole)
        return format(index.row(), index.column()).value(QStringLiteral("fill"));
    if (role >= BoldRole && role <= FamilyRole)
        return format(index.row(), index.column()).value(QString::fromLatin1(roleNames().value(role)));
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
    } else if (text.startsWith(QLatin1String("'="))) {
        // A text that would otherwise be a formula.
        result = Value{Value::Text, 0, text.mid(1)};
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
        return text.startsWith(QLatin1String("'=")) ? text.mid(1) : text;
    const Value result = value(row, column);
    switch (result.kind) {
    case Value::Number: return QString::number(result.number, 'g', 12);
    case Value::Boolean: return result.number != 0 ? QStringLiteral("TRUE") : QStringLiteral("FALSE");
    default: return result.text;
    }
}

void Spreadsheet::put(qint64 cell, const QString &text, const CellFormat &format)
{
    if (text.isEmpty())
        m_cells.remove(cell);
    else
        m_cells.insert(cell, text);
    if (format.isPlain())
        m_formats.remove(cell);
    else
        m_formats.insert(cell, format);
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

void Spreadsheet::change(const QList<Change> &changes)
{
    if (changes.isEmpty())
        return;
    m_undo << changes;
    if (m_undo.size() > 200)
        m_undo.removeFirst();
    m_redo.clear();
    for (const Change &change : changes)
        put(change.cell, change.after, change.formatAfter);
    changed();
}

void Spreadsheet::set(int row, int column, const QString &text)
{
    if (row < 0 || row >= m_rows || column < 0 || column >= m_columns)
        return;
    const qint64 cell = key(row, column);
    const QString before = m_cells.value(cell);
    if (text == before)
        return;
    const CellFormat format = m_formats.value(cell);
    change({{cell, before, text, format, format}});
}

void Spreadsheet::clear(int top, int left, int bottom, int right)
{
    QList<Change> changes;
    for (int row = std::max(0, top); row <= std::min(bottom, m_rows - 1); ++row) {
        for (int column = std::max(0, left); column <= std::min(right, m_columns - 1); ++column) {
            const qint64 cell = key(row, column);
            if (!m_cells.contains(cell))
                continue;
            const CellFormat format = m_formats.value(cell);
            changes << Change{cell, m_cells.value(cell), QString(), format, format};
        }
    }
    change(changes);
}

QVariantMap Spreadsheet::format(int row, int column) const
{
    const CellFormat format = m_formats.value(key(row, column));
    return {{QStringLiteral("bold"), format.bold},
            {QStringLiteral("italic"), format.italic},
            {QStringLiteral("underline"), format.underline},
            {QStringLiteral("alignment"), format.alignment},
            {QStringLiteral("pointSize"), format.size > 0 ? format.size : usualSize},
            {QStringLiteral("family"), format.family.isEmpty() ? usualFamily : format.family},
            {QStringLiteral("color"), format.color},
            {QStringLiteral("fill"), format.fill}};
}

namespace {
// A colour as #rrggbb, or empty for one that is not a colour.
QString colorName(const QVariant &value)
{
    const QColor color = QColor::fromString(value.toString());
    return value.toString().isEmpty() || !color.isValid() ? QString() : color.name();
}
} // namespace

void Spreadsheet::setFormat(int top, int left, int bottom, int right, const QString &name,
                            const QVariant &value)
{
    if (fileType() == QLatin1String("csv"))
        return;
    QList<Change> changes;
    for (int row = std::max(0, top); row <= std::min(bottom, m_rows - 1); ++row) {
        for (int column = std::max(0, left); column <= std::min(right, m_columns - 1); ++column) {
            const qint64 cell = key(row, column);
            const CellFormat before = m_formats.value(cell);
            CellFormat after = before;
            if (name == QLatin1String("bold"))
                after.bold = value.toBool();
            else if (name == QLatin1String("italic"))
                after.italic = value.toBool();
            else if (name == QLatin1String("underline"))
                after.underline = value.toBool();
            else if (name == QLatin1String("alignment"))
                after.alignment = value.toInt();
            else if (name == QLatin1String("pointSize"))
                after.size = value.toInt() == usualSize ? 0 : value.toInt();
            else if (name == QLatin1String("family"))
                after.family = value.toString() == usualFamily ? QString() : value.toString();
            else if (name == QLatin1String("color"))
                after.color = colorName(value);
            else if (name == QLatin1String("fill"))
                after.fill = colorName(value);
            if (after == before)
                continue;
            const QString text = m_cells.value(cell);
            changes << Change{cell, text, text, before, after};
        }
    }
    change(changes);
}

void Spreadsheet::undo()
{
    if (m_undo.isEmpty())
        return;
    const QList<Change> changes = m_undo.takeLast();
    for (auto change = changes.crbegin(); change != changes.crend(); ++change)
        put(change->cell, change->before, change->formatBefore);
    m_redo << changes;
    changed();
}

void Spreadsheet::redo()
{
    if (m_redo.isEmpty())
        return;
    const QList<Change> changes = m_redo.takeLast();
    for (const Change &change : changes)
        put(change.cell, change.after, change.formatAfter);
    m_undo << changes;
    changed();
}

void Spreadsheet::copy(int top, int left, int bottom, int right) const
{
    QStringList lines;
    for (int row = top; row <= bottom; ++row) {
        QStringList fields;
        for (int column = left; column <= right; ++column)
            fields << input(row, column);
        lines << fields.join(QLatin1Char('\t'));
    }
    QGuiApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
}

void Spreadsheet::paste(int row, int column)
{
    QString text = QGuiApplication::clipboard()->text();
    text.remove(QLatin1Char('\r'));
    if (text.endsWith(QLatin1Char('\n')))
        text.chop(1);
    if (text.isEmpty() || row < 0 || column < 0 || text.size() > largestFile)
        return;

    const QStringList lines = text.split(QLatin1Char('\n'));
    reach(std::min(row + int(lines.size()), mostRows - 1));
    QList<Change> changes;
    for (int down = 0; down < lines.size() && row + down < m_rows; ++down) {
        const QStringList fields = lines.at(down).split(QLatin1Char('\t'));
        for (int across = 0; across < fields.size() && column + across < m_columns; ++across) {
            const qint64 cell = key(row + down, column + across);
            const QString before = m_cells.value(cell);
            if (fields.at(across) == before)
                continue;
            const CellFormat format = m_formats.value(cell);
            changes << Change{cell, before, fields.at(across), format, format};
        }
    }
    change(changes);
}

QString Spreadsheet::columnName(int column)
{
    QString name;
    for (int rest = column; rest >= 0; rest = rest / 26 - 1)
        name.prepend(QChar(u'A' + rest % 26));
    return name;
}

QVariantList Spreadsheet::contents() const
{
    // Cells that only have a look, such as a bold empty one, are kept too.
    QList<qint64> cells = m_cells.keys();
    for (auto format = m_formats.cbegin(); format != m_formats.cend(); ++format) {
        if (!m_cells.contains(format.key()))
            cells.append(format.key());
    }
    std::sort(cells.begin(), cells.end());
    QVariantList list;
    for (const qint64 cell : std::as_const(cells)) {
        const int row = int(cell >> 16);
        const int column = int(cell & 0xffff);
        QVariantMap one{{QStringLiteral("row"), row},
                        {QStringLiteral("column"), column},
                        {QStringLiteral("text"), m_cells.value(cell)},
                        {QStringLiteral("shown"), display(row, column)}};
        // Only what is not as usual.
        const CellFormat format = m_formats.value(cell);
        if (format.bold)
            one.insert(QStringLiteral("bold"), true);
        if (format.italic)
            one.insert(QStringLiteral("italic"), true);
        if (format.underline)
            one.insert(QStringLiteral("underline"), true);
        if (format.alignment != 0)
            one.insert(QStringLiteral("alignment"), format.alignment);
        if (format.size > 0)
            one.insert(QStringLiteral("pointSize"), format.size);
        if (!format.family.isEmpty())
            one.insert(QStringLiteral("family"), format.family);
        if (!format.color.isEmpty())
            one.insert(QStringLiteral("color"), format.color);
        if (!format.fill.isEmpty())
            one.insert(QStringLiteral("fill"), format.fill);
        list.append(one);
    }
    return list;
}

void Spreadsheet::fill(const QVariantList &cells)
{
    m_cells.clear();
    m_formats.clear();
    m_undo.clear();
    m_redo.clear();
    for (const QVariant &found : cells) {
        const QVariantMap cell = found.toMap();
        const int row = cell.value(QStringLiteral("row")).toInt();
        const int column = cell.value(QStringLiteral("column")).toInt();
        const QString text = cell.value(QStringLiteral("text")).toString();
        if (row < 0 || row >= m_rows || column < 0 || column >= m_columns)
            continue;
        if (!text.isEmpty())
            m_cells.insert(key(row, column), text);
        CellFormat format;
        format.bold = cell.value(QStringLiteral("bold")).toBool();
        format.italic = cell.value(QStringLiteral("italic")).toBool();
        format.underline = cell.value(QStringLiteral("underline")).toBool();
        const int alignment = cell.value(QStringLiteral("alignment")).toInt();
        format.alignment = alignment == Qt::AlignLeft || alignment == Qt::AlignRight
                || alignment == Qt::AlignHCenter || alignment == Qt::AlignJustify ? alignment : 0;
        const int size = cell.value(QStringLiteral("pointSize")).toInt();
        format.size = size >= 6 && size <= 96 ? size : 0;
        format.family = cell.value(QStringLiteral("family")).toString().left(60);
        format.color = colorName(cell.value(QStringLiteral("color")));
        format.fill = colorName(cell.value(QStringLiteral("fill")));
        if (!format.isPlain())
            m_formats.insert(key(row, column), format);
    }
    m_values.clear();
    m_modified = false;
    ++m_revision;
    emit dataChanged(index(0, 0), index(m_rows - 1, m_columns - 1));
    emit stateChanged();
}

void Spreadsheet::reach(int row)
{
    if (row < m_rows - 1 || m_rows >= mostRows)
        return;
    const int more = std::max(20, row + 21 - m_rows);
    beginInsertRows(QModelIndex(), m_rows, m_rows + more - 1);
    m_rows += more;
    endInsertRows();
}

QString Spreadsheet::name() const
{
    return QFileInfo(m_path).completeBaseName();
}

void Spreadsheet::begin(const QString &folder)
{
    const QString base = folder + QStringLiteral("/Untitled spreadsheet");
    m_path = base + QStringLiteral(".xlsx");
    for (int number = 2; QFile::exists(m_path); ++number)
        m_path = base + QStringLiteral(" %1.xlsx").arg(number);
    m_onDisk = false;
    m_notice.clear();
    emit pathChanged();
}

QString Spreadsheet::readCsv(QByteArray bytes, QHash<qint64, QString> *cells)
{
    const QString refusal = tr("Albatross cannot open this file.");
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

    int row = 0;
    int column = 0;
    QString field;
    quoted = false;
    auto endField = [&] {
        if (!field.isEmpty())
            cells->insert(key(row, column), field);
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

    m_separator = separator;
    m_byteOrderMark = byteOrderMark;
    m_windowsLines = text.contains(QLatin1String("\r\n"));
    return QString();
}

QString Spreadsheet::readXlsx(const QByteArray &bytes, QHash<qint64, QString> *cells,
                              QHash<qint64, CellFormat> *formats, bool *moreSheets) const
{
    Xlsx::Sheet sheet;
    if (!Xlsx::read(bytes, mostRows, mostColumns, &sheet))
        return tr("Albatross cannot open this file.");
    if (sheet.tooBig)
        return tr("This file is too big for Cells.");
    for (const Xlsx::Cell &cell : std::as_const(sheet.cells)) {
        if (!cell.text.isEmpty())
            cells->insert(key(cell.row, cell.column), cell.text);
        if (!cell.format.isPlain())
            formats->insert(key(cell.row, cell.column), cell.format);
    }
    *moreSheets = sheet.moreSheets;
    return QString();
}

QString Spreadsheet::load(const QString &path)
{
    const QString refusal = tr("Albatross cannot open this file.");
    const QFileInfo info(path);
    const QString area = FolderModel::documentArea();
    const bool xlsx = info.suffix().compare(QLatin1String("xlsx"), Qt::CaseInsensitive) == 0;
    if ((!xlsx && info.suffix().compare(QLatin1String("csv"), Qt::CaseInsensitive) != 0)
            || !info.canonicalFilePath().startsWith(area + QLatin1Char('/')))
        return refusal;
    if (info.size() > largestFile)
        return tr("This file is too big for Cells.");
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return tr("The file could not be read.");
    const QByteArray bytes = file.readAll();

    QHash<qint64, QString> cells;
    QHash<qint64, CellFormat> formats;
    bool moreSheets = false;
    const QString problem = xlsx ? readXlsx(bytes, &cells, &formats, &moreSheets)
                                 : readCsv(bytes, &cells);
    if (!problem.isEmpty())
        return problem;

    int width = 0;
    int height = 0;
    const auto used = cells.keys() + formats.keys();
    for (const qint64 cell : used) {
        height = std::max(height, int(cell >> 16) + 1);
        width = std::max(width, int(cell & 0xffff) + 1);
    }

    beginResetModel();
    m_cells = cells;
    m_formats = formats;
    m_values.clear();
    m_rows = std::max(visibleRows, height + 20);
    m_columns = std::max(visibleColumns, width);
    m_path = path;
    m_onDisk = true;
    m_notice.clear();
    // A file from another program may hold more than Cells can keep, so it is
    // left as it is, and changes are saved in a copy.
    if (xlsx && !Xlsx::madeByAlbatross(bytes)) {
        const QString base = info.path() + QLatin1Char('/') + info.completeBaseName()
                + QStringLiteral(" copy");
        m_path = base + QStringLiteral(".xlsx");
        for (int number = 2; QFile::exists(m_path); ++number)
            m_path = base + QStringLiteral(" %1.xlsx").arg(number);
        m_onDisk = false;
        m_notice = moreSheets ? tr("Only the first sheet is shown. Changes are saved in a copy")
                              : tr("From another program: changes are saved in a copy");
    }
    endResetModel();
    m_undo.clear();
    m_redo.clear();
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

QByteArray Spreadsheet::toXlsx() const
{
    QList<qint64> used = m_cells.keys();
    for (auto it = m_formats.keyBegin(); it != m_formats.keyEnd(); ++it) {
        if (!m_cells.contains(*it))
            used << *it;
    }
    // Row by row, as the file wants them.
    std::sort(used.begin(), used.end());

    QList<Xlsx::Cell> cells;
    for (const qint64 at : std::as_const(used)) {
        Xlsx::Cell cell;
        cell.row = int(at >> 16);
        cell.column = int(at & 0xffff);
        cell.text = m_cells.value(at);
        cell.format = m_formats.value(at);
        if (cell.text.startsWith(QLatin1Char('='))) {
            const Value result = value(cell.row, cell.column);
            cell.result = result.kind == Value::Number ? Xlsx::Cell::Number
                    : result.kind == Value::Boolean ? Xlsx::Cell::Boolean
                    : result.kind == Value::Error ? Xlsx::Cell::Error : Xlsx::Cell::Text;
            if (result.kind == Value::Number)
                cell.value = QString::number(result.number, 'g', 15);
            else if (result.kind == Value::Boolean)
                cell.value = result.number != 0 ? QStringLiteral("TRUE") : QStringLiteral("FALSE");
            else
                cell.value = result.text;
        }
        cells << cell;
    }
    return Xlsx::write(cells);
}

bool Spreadsheet::write(const QString &path) const
{
    const QByteArray bytes = path.endsWith(QLatin1String(".csv"), Qt::CaseInsensitive) ? toCsv()
                                                                                        : toXlsx();
    const QDateTime made = Created::of(path);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return false;
    Created::keep(path, made);
    return true;
}

bool Spreadsheet::writeEmpty(const QString &path)
{
    Spreadsheet empty;
    return empty.write(path);
}

QString Spreadsheet::fileType() const
{
    return m_path.endsWith(QLatin1String(".csv"), Qt::CaseInsensitive) ? QStringLiteral("csv")
                                                                       : QStringLiteral("xlsx");
}

QString Spreadsheet::setFileType(const QString &type)
{
    if (m_path.isEmpty() || type == fileType()
            || (type != QLatin1String("csv") && type != QLatin1String("xlsx")))
        return QString();
    const QFileInfo info(m_path);
    const QString target = info.path() + QLatin1Char('/') + info.completeBaseName()
            + QLatin1Char('.') + type;
    if (QFile::exists(target))
        return tr("There is already a file named “%1”.").arg(QFileInfo(target).fileName());

    const bool toCsvFile = type == QLatin1String("csv");
    if (toCsvFile) {
        m_separator = QLatin1Char(',');
        // Without the mark Excel reads letters such as å wrongly.
        m_byteOrderMark = true;
        m_windowsLines = false;
    }
    if (m_onDisk && !write(target))
        return tr("The spreadsheet could not be saved.");
    const QString old = m_path;
    m_path = target;
    if (toCsvFile) {
        m_formats.clear();
        m_undo.clear();
        m_redo.clear();
    }
    emit pathChanged();
    emit dataChanged(index(0, 0), index(m_rows - 1, m_columns - 1));
    ++m_revision;
    emit stateChanged();
    if (!m_onDisk)
        return QString();
    m_modified = false;
    return FolderModel::moveToTrash(old);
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

    const QString target = QFileInfo(m_path).path() + QLatin1Char('/') + name + QLatin1Char('.')
            + fileType();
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
    if (!write(m_path))
        return tr("The spreadsheet could not be saved.");
    m_onDisk = true;
    m_modified = false;
    emit stateChanged();
    return QString();
}

bool Spreadsheet::spellChecked(int row, int column) const
{
    const QString text = m_cells.value(key(row, column));
    return !text.isEmpty() && !text.startsWith(u'=') && !text.startsWith(QLatin1String("'="))
           && value(row, column).kind == Value::Text;
}

QVariantMap Spreadsheet::nextMisspelt(int row, int column, int from) const
{
    const Spelling *spelling = Spelling::instance();
    if (!spelling || !spelling->active())
        return {};
    QList<qint64> cells = m_cells.keys();
    std::sort(cells.begin(), cells.end());
    const qint64 here = key(row, column);
    // From the word in the cell on, then from the beginning up to the cell.
    for (int round = 0; round < 3; ++round) {
        for (const qint64 cell : std::as_const(cells)) {
            if ((round == 0 && cell != here) || (round == 1 && cell <= here) || (round == 2 && cell > here))
                continue;
            const int atRow = int(cell >> 16);
            const int atColumn = int(cell & 0xffff);
            if (!spellChecked(atRow, atColumn))
                continue;
            const QString text = m_cells.value(cell);
            for (const QVariant &one : spelling->misspeltIn(text)) {
                const QVariantMap word = one.toMap();
                const int start = word.value(QStringLiteral("start")).toInt();
                // In the cell itself, only after the word, or before it on the way round.
                if (round == 0 && start < from)
                    continue;
                const int end = word.value(QStringLiteral("end")).toInt();
                return {{QStringLiteral("row"), atRow}, {QStringLiteral("column"), atColumn},
                        {QStringLiteral("start"), start}, {QStringLiteral("end"), end},
                        {QStringLiteral("word"), text.mid(start, end - start)}};
            }
        }
    }
    return {};
}

QVariantList Spreadsheet::find(const QString &text) const
{
    QVariantList found;
    if (text.isEmpty())
        return found;
    QList<qint64> cells = m_cells.keys();
    std::sort(cells.begin(), cells.end());
    for (const qint64 cell : std::as_const(cells)) {
        const int row = int(cell >> 16);
        const int column = int(cell & 0xffff);
        if (display(row, column).contains(text, Qt::CaseInsensitive))
            found.append(QVariantMap{{QStringLiteral("row"), row}, {QStringLiteral("column"), column}});
    }
    return found;
}
