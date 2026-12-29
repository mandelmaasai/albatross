#pragma once

#include <QSyntaxHighlighter>

// What is drawn over the text in Inks without being part of it, and so never
// saved or undone: a red wavy line under each misspelt word (spelling.h), and
// every match of what is searched for, the one at hand more strongly.
class Marks : public QSyntaxHighlighter
{
public:
    explicit Marks(QTextDocument *document);

    // What is searched for; empty for nothing.
    void setSearch(const QString &text);
    // The match at hand, from start to end; -1 for none.
    void setCurrent(int start, int end);

    // The words in a piece of text, as (start, length), letters and an apostrophe
    // inside them.
    static QList<std::pair<int, int>> words(const QString &text);

protected:
    void highlightBlock(const QString &text) override;

private:
    void rehighlightAt(int position);

    QString m_search;
    int m_currentStart = -1;
    int m_currentEnd = -1;
};
