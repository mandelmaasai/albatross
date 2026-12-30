#pragma once

#include <QSyntaxHighlighter>

// What is drawn over the text in Inks without being part of it, and so never
// saved or undone: every match of what is searched for, the one at hand more
// strongly, and the word at hand in Spelling. The wavy lines under misspelt
// words are drawn by Editor.qml (Document::misspeltBetween): Qt Quick before 6.12
// draws no wavy or coloured underline.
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
