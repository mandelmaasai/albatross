#pragma once

#include <QHash>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QtQml/qqmlregistration.h>
#include <memory>

class Hunspell;

// Spell check for Inks: Hunspell with Debian's dictionaries (/usr/share/hunspell),
// the same as LibreOffice and Firefox use. Everything runs on the computer, and
// no text is sent anywhere. Every language chosen under Settings, Regional
// settings, is used at once: a word is right if one of them knows it. The words
// one adds are kept for the profile, for every language. Built without Hunspell,
// as where it is missing, nothing is ever marked.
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
    // Something is checked: a language in use is on the computer.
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
    bool active() const { return !m_loaded.isEmpty(); }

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

signals:
    void installedChanged();
    void languagesChanged();
    // What is right has changed: the languages, or a word added or ignored.
    void changed();

private:
    struct Dictionary;
    void load();
    void readWords();
    QString wordsPath() const;

    QStringList m_folders;
    QStringList m_installed;
    QStringList m_languages;
    QHash<QString, std::shared_ptr<Dictionary>> m_loaded;
    QSet<QString> m_own;
    QSet<QString> m_ignored;
};
