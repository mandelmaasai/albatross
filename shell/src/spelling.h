#pragma once

#include <QHash>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QtQml/qqmlregistration.h>
#include <memory>

class Hunspell;

// Spell check for Inks, Cells and Emails: Hunspell with Debian's dictionaries
// (/usr/share/hunspell), the same as LibreOffice and Firefox use. Everything runs on
// the computer, and no text is sent anywhere. Every language chosen under Settings,
// Regional settings, is used at once: a word is right if one of them knows it. The
// words one adds are kept for the profile, for every language. Firefox is given the
// same languages and words (firefoxlook.h). Built without Hunspell, as where it is
// missing, nothing is ever marked.
class Spelling : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Built with Hunspell.
    Q_PROPERTY(bool available READ available CONSTANT)
    // The dictionaries on the computer, such as "sv_SE" and "en_US".
    Q_PROPERTY(QStringList installed READ installed NOTIFY installedChanged)
    // The languages in use, as Settings keeps them (Prefs.spellLanguages).
    Q_PROPERTY(QStringList languages READ languages WRITE setLanguages NOTIFY languagesChanged)
    // Something is checked: a language in use is on the computer. Its dictionary is read
    // the first time a word is checked, so that none is held while nothing is written.
    Q_PROPERTY(bool active READ active NOTIFY changed)

public:
    explicit Spelling(QObject *parent = nullptr);
    ~Spelling() override;

    // The one the program has, for the parts in C++ (marks.cpp, document.cpp).
    static Spelling *instance();

    bool available() const;
    QStringList installed() const { return m_installed; }
    QStringList languages() const { return m_languages; }
    void setLanguages(const QStringList &languages);
    bool active() const { return !m_wanted.isEmpty(); }
    // How many dictionaries have been read, for the tests.
    int loaded() const { return int(m_loaded.size()); }

    // Whether a word is right in one of the languages in use, or one's own.
    Q_INVOKABLE bool correct(const QString &word) const;
    // What it may have been meant to be, from every language in use, at most six.
    Q_INVOKABLE QStringList suggest(const QString &word) const;
    // Kept for the profile, so that it is never marked again.
    Q_INVOKABLE void addWord(const QString &word);
    // Not marked again until Albatross starts anew.
    Q_INVOKABLE void ignore(const QString &word);
    // Looks again for the dictionaries on the computer, as after a download.
    Q_INVOKABLE void rescan();
    // The dictionary on the computer for a language, such as "de_DE", or "".
    Q_INVOKABLE QString dictionaryFor(const QString &code) const;

    // For a plain text, as in Emails and Cells (Inks has its own, in document.h).
    // Every misspelt word from one place to another, each {start, end}, at most 400;
    // "to" -1 for the end. The word at "writing", where somebody is writing, is left
    // out until the cursor has left it. Lines that begin with ">" are quoted from
    // another mail, and are left alone.
    Q_INVOKABLE QVariantList misspeltIn(const QString &text, int from = 0, int to = -1,
                                        int writing = -1) const;
    // The next misspelt word from a place, going round to the beginning, and the one
    // at a place, each {start, end, word}, or empty.
    Q_INVOKABLE QVariantMap nextMisspeltIn(const QString &text, int from) const;
    Q_INVOKABLE QVariantMap misspeltInAt(const QString &text, int position) const;
    // Whether a piece of text lies inside one word: nothing but letters, so that the
    // cursor going over it has not left the word.
    Q_INVOKABLE static bool inOneWord(const QString &text);
    // Whether a place in the new text is in what differs from the text before, or
    // where something was taken away: where the cursor is while somebody writes.
    Q_INVOKABLE static bool editedAround(const QString &before, const QString &after, int position);

    // The words one has added, sorted, and more of them from elsewhere (Firefox).
    QStringList ownWords() const;
    void addWords(const QStringList &words);
    // The languages in use that are on the computer, as Firefox names them ("sv-SE").
    QStringList firefoxNames() const;

signals:
    void installedChanged();
    void languagesChanged();
    // What is right has changed: the languages, or a word added or ignored.
    void changed();

private:
    struct Dictionary;
    // Which dictionaries are in use; ensureLoaded reads them when they are needed.
    void load();
    void ensureLoaded() const;
    void readWords();
    void writeWords();
    QString wordsPath() const;
    // Firefox gets the languages and the words, from its next start.
    void tellFirefox() const;

    QStringList m_folders;
    QStringList m_installed;
    QStringList m_languages;
    QStringList m_wanted;
    mutable QHash<QString, std::shared_ptr<Dictionary>> m_loaded;
    mutable QSet<QString> m_unreadable;
    QSet<QString> m_own;
    QSet<QString> m_ignored;
};
