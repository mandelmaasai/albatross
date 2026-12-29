#include "marks.h"

#include <algorithm>
#include "spelling.h"

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextDocument>

namespace {

// A soft yellow behind every match, and a stronger one behind the one at hand,
// both readable under black text.
const QColor found(0xff, 0xe8, 0xa3);
const QColor atHand(0xff, 0xc1, 0x4d);
// The red of misspelt words, as in other programs.
const QColor misspelt(0xd0, 0x2b, 0x2b);

}

Marks::Marks(QTextDocument *document)
    : QSyntaxHighlighter(document)
{
    if (Spelling *spelling = Spelling::instance())
        connect(spelling, &Spelling::changed, this, &QSyntaxHighlighter::rehighlight);
}

void Marks::setSearch(const QString &text)
{
    if (text == m_search)
        return;
    m_search = text;
    m_currentStart = m_currentEnd = -1;
    rehighlight();
}

void Marks::setCurrent(int start, int end)
{
    if (start == m_currentStart && end == m_currentEnd)
        return;
    const int before = m_currentStart;
    m_currentStart = start;
    m_currentEnd = end;
    rehighlightAt(before);
    rehighlightAt(start);
}

void Marks::rehighlightAt(int position)
{
    if (position < 0 || !document())
        return;
    const QTextBlock block = document()->findBlock(position);
    if (block.isValid())
        rehighlightBlock(block);
}

QList<std::pair<int, int>> Marks::words(const QString &text)
{
    static const QRegularExpression word(QStringLiteral("[\\p{L}\\p{M}]+(?:['\u2019][\\p{L}\\p{M}]+)*"));
    QList<std::pair<int, int>> found;
    for (auto it = word.globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch one = it.next();
        found.append({int(one.capturedStart()), int(one.capturedLength())});
    }
    return found;
}

void Marks::highlightBlock(const QString &text)
{
    const Spelling *spelling = Spelling::instance();
    if (spelling && spelling->active()) {
        for (const auto &[start, length] : words(text)) {
            if (spelling->correct(text.mid(start, length)))
                continue;
            QTextCharFormat format;
            format.setUnderlineStyle(QTextCharFormat::SpellCheckUnderline);
            format.setUnderlineColor(misspelt);
            setFormat(start, length, format);
        }
    }
    const int offset = currentBlock().position();
    if (m_search.isEmpty()) {
        // Without a search, the word at hand in Spelling.
        const int from = std::max(m_currentStart - offset, 0);
        const int to = std::min(m_currentEnd - offset, int(text.size()));
        for (int i = from; m_currentStart >= 0 && i < to; ++i) {
            QTextCharFormat format = this->format(i);
            format.setBackground(atHand);
            setFormat(i, 1, format);
        }
        return;
    }
    for (int at = text.indexOf(m_search, 0, Qt::CaseInsensitive); at >= 0;
         at = text.indexOf(m_search, at + m_search.size(), Qt::CaseInsensitive)) {
        const bool current = offset + at == m_currentStart;
        // Over a wavy line, if there is one.
        for (int i = at; i < at + m_search.size(); ++i) {
            QTextCharFormat format = this->format(i);
            format.setBackground(current ? atHand : found);
            setFormat(i, 1, format);
        }
    }
}
