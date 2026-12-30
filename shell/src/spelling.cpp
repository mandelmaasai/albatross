#include "spelling.h"

#include "firefoxlook.h"
#include "marks.h"

#include <algorithm>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#ifdef ALBATROSS_HUNSPELL
#include <hunspell.hxx>
#endif

namespace {

Spelling *s_instance = nullptr;

// Where Debian puts the dictionaries; the tests give a folder of their own.
QStringList folders()
{
    const QString own = qEnvironmentVariable("ALBATROSS_DICTIONARIES");
    if (!own.isEmpty())
        return {own};
    return {QStringLiteral("/usr/share/hunspell"), QStringLiteral("/opt/homebrew/share/hunspell")};
}

// The words of a plain text, as (start, length), but not those on lines that begin
// with ">", which are quoted from another mail.
QList<std::pair<int, int>> wordsOf(const QString &text)
{
    QList<std::pair<int, int>> found;
    for (qsizetype line = 0; line <= text.size();) {
        qsizetype end = text.indexOf(u'\n', line);
        if (end < 0)
            end = text.size();
        const QString one = text.mid(line, end - line);
        if (!one.startsWith(u'>')) {
            for (const auto &[start, length] : Marks::words(one))
                found.append({int(line) + start, length});
        }
        line = end + 1;
    }
    return found;
}

QVariantMap misspeltWord(const QString &text, int start, int length)
{
    return {{QStringLiteral("start"), start}, {QStringLiteral("end"), start + length},
            {QStringLiteral("word"), text.mid(start, length)}};
}

}

// A dictionary as Hunspell has it, and the encoding of its words: UTF-8 or Latin-1.
struct Spelling::Dictionary
{
#ifdef ALBATROSS_HUNSPELL
    std::unique_ptr<Hunspell> hunspell;
#endif
    bool latin1 = false;

    std::string encode(const QString &word) const
    {
        return latin1 ? word.toLatin1().toStdString() : word.toUtf8().toStdString();
    }
    QString decode(const std::string &word) const
    {
        return latin1 ? QString::fromLatin1(word.c_str()) : QString::fromStdString(word);
    }
};

Spelling::Spelling(QObject *parent)
    : QObject(parent)
    , m_folders(folders())
{
    s_instance = this;
    rescan();
    readWords();
}

Spelling::~Spelling()
{
    if (s_instance == this)
        s_instance = nullptr;
}

Spelling *Spelling::instance() { return s_instance; }

bool Spelling::available() const
{
#ifdef ALBATROSS_HUNSPELL
    return true;
#else
    return false;
#endif
}

void Spelling::rescan()
{
    QStringList found;
    for (const QString &folder : std::as_const(m_folders)) {
        const QStringList files = QDir(folder).entryList({QStringLiteral("*.dic")}, QDir::Files | QDir::Readable);
        for (const QString &file : files) {
            const QString code = QFileInfo(file).completeBaseName();
            // Hyphenation and thesaurus files lie there too.
            if (!code.startsWith(QLatin1String("hyph_")) && !code.startsWith(QLatin1String("th_"))
                && QFileInfo::exists(folder + u'/' + code + QStringLiteral(".aff")) && !found.contains(code))
                found.append(code);
        }
    }
    found.sort();
    if (found != m_installed) {
        m_installed = found;
        emit installedChanged();
    }
    load();
}

QString Spelling::dictionaryFor(const QString &code) const
{
    if (m_installed.contains(code))
        return code;
    // "de_DE" may come as "de" alone, and "de" as "de_DE".
    const QString language = code.section(u'_', 0, 0);
    for (const QString &one : m_installed) {
        if (one == language || one.section(u'_', 0, 0) == language)
            return one;
    }
    return {};
}

void Spelling::setLanguages(const QStringList &languages)
{
    if (languages == m_languages)
        return;
    m_languages = languages;
    emit languagesChanged();
    load();
    tellFirefox();
}

void Spelling::load()
{
    QStringList wanted;
#ifdef ALBATROSS_HUNSPELL
    for (const QString &code : std::as_const(m_languages)) {
        const QString name = dictionaryFor(code);
        if (!name.isEmpty() && !wanted.contains(name))
            wanted.append(name);
    }
#endif
    // One that is no longer in use is let go at once.
    for (auto it = m_loaded.begin(); it != m_loaded.end();)
        it = wanted.contains(it.key()) ? std::next(it) : m_loaded.erase(it);
    // Every open document is marked anew, so only when something changed.
    if (QSet<QString>(wanted.cbegin(), wanted.cend()) == QSet<QString>(m_wanted.cbegin(), m_wanted.cend()))
        return;
    m_wanted = wanted;
    emit changed();
}

void Spelling::ensureLoaded() const
{
#ifdef ALBATROSS_HUNSPELL
    for (const QString &name : std::as_const(m_wanted)) {
        if (m_loaded.contains(name) || m_unreadable.contains(name))
            continue;
        for (const QString &folder : std::as_const(m_folders)) {
            const QString aff = folder + u'/' + name + QStringLiteral(".aff");
            const QString dic = folder + u'/' + name + QStringLiteral(".dic");
            if (!QFileInfo::exists(aff) || !QFileInfo::exists(dic))
                continue;
            auto dictionary = std::make_shared<Dictionary>();
            dictionary->hunspell = std::make_unique<Hunspell>(QFile::encodeName(aff).constData(),
                                                              QFile::encodeName(dic).constData());
            const QString encoding = QString::fromStdString(dictionary->hunspell->get_dict_encoding()).toUpper();
            dictionary->latin1 = encoding == u"ISO8859-1" || encoding == u"ISO-8859-1";
            if (!dictionary->latin1 && encoding != u"UTF-8") {
                qWarning("Spelling: %s is in %s, which is not read", qPrintable(name), qPrintable(encoding));
                m_unreadable.insert(name);
                break;
            }
            m_loaded.insert(name, dictionary);
            break;
        }
    }
#endif
}

bool Spelling::correct(const QString &word) const
{
    if (!active() || word.isEmpty())
        return true;
    ensureLoaded();
    if (m_loaded.isEmpty())
        return true;
    const QString lower = word.toLower();
    if (m_own.contains(word) || m_own.contains(lower) || m_ignored.contains(word))
        return true;
#ifdef ALBATROSS_HUNSPELL
    for (const auto &dictionary : m_loaded) {
        if (dictionary->hunspell->spell(dictionary->encode(word)))
            return true;
    }
    return false;
#else
    return true;
#endif
}

QStringList Spelling::suggest(const QString &word) const
{
    QStringList found;
    ensureLoaded();
#ifdef ALBATROSS_HUNSPELL
    for (const auto &dictionary : m_loaded) {
        const std::vector<std::string> some = dictionary->hunspell->suggest(dictionary->encode(word));
        for (const std::string &one : some) {
            const QString text = dictionary->decode(one);
            if (!found.contains(text))
                found.append(text);
        }
    }
#else
    Q_UNUSED(word)
#endif
    return found.mid(0, 6);
}

QString Spelling::wordsPath() const
{
    // Beside the profile's settings (Prefs.qml), on the Mac too.
    return QDir::homePath() + QStringLiteral("/.config/albatross/words");
}

void Spelling::readWords()
{
    QFile file(wordsPath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    const QStringList lines = QString::fromUtf8(file.readAll()).split(u'\n', Qt::SkipEmptyParts);
    m_own = QSet<QString>(lines.cbegin(), lines.cend());
}

void Spelling::addWord(const QString &word)
{
    const QString kept = word.trimmed();
    if (kept.isEmpty() || kept.contains(u'\n') || m_own.contains(kept))
        return;
    m_own.insert(kept);
    writeWords();
    emit changed();
    tellFirefox();
}

void Spelling::addWords(const QStringList &words)
{
    bool added = false;
    for (const QString &word : words) {
        const QString kept = word.trimmed();
        if (kept.isEmpty() || kept.contains(u'\n') || m_own.contains(kept))
            continue;
        m_own.insert(kept);
        added = true;
    }
    if (!added)
        return;
    writeWords();
    emit changed();
}

QStringList Spelling::ownWords() const
{
    QStringList all(m_own.cbegin(), m_own.cend());
    all.sort();
    return all;
}

void Spelling::writeWords()
{
    QDir().mkpath(QFileInfo(wordsPath()).absolutePath());
    QSaveFile file(wordsPath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(ownWords().join(u'\n').toUtf8() + '\n');
        file.commit();
    }
}

QStringList Spelling::firefoxNames() const
{
    QStringList names;
    for (const QString &code : std::as_const(m_languages)) {
        // Firefox names them by their files, with "-" for "_".
        QString name = dictionaryFor(code);
        name.replace(u'_', u'-');
        if (!name.isEmpty() && !names.contains(name))
            names.append(name);
    }
    return names;
}

void Spelling::tellFirefox() const
{
#ifdef Q_OS_LINUX
    FirefoxLook::apply();
#endif
}

QVariantList Spelling::misspeltIn(const QString &text, int from, int to, int writing) const
{
    QVariantList found;
    if (!active())
        return found;
    if (to < 0)
        to = int(text.size());
    for (const auto &[start, length] : wordsOf(text)) {
        if (start + length < from || start > to || (writing >= start && writing <= start + length)
            || correct(text.mid(start, length)))
            continue;
        found.append(QVariantMap{{QStringLiteral("start"), start}, {QStringLiteral("end"), start + length}});
        if (found.size() >= 400)
            break;
    }
    return found;
}

QVariantMap Spelling::nextMisspeltIn(const QString &text, int from) const
{
    if (!active())
        return {};
    const QList<std::pair<int, int>> words = wordsOf(text);
    // From the place to the end, then from the beginning to the place.
    for (int round = 0; round < 2; ++round) {
        for (const auto &[start, length] : words) {
            if ((round == 0) == (start >= from) && !correct(text.mid(start, length)))
                return misspeltWord(text, start, length);
        }
    }
    return {};
}

QVariantMap Spelling::misspeltInAt(const QString &text, int position) const
{
    if (!active())
        return {};
    for (const auto &[start, length] : wordsOf(text)) {
        if (position >= start && position <= start + length && !correct(text.mid(start, length)))
            return misspeltWord(text, start, length);
    }
    return {};
}

bool Spelling::inOneWord(const QString &text)
{
    return std::all_of(text.cbegin(), text.cend(), [](QChar c) {
        return c.isLetter() || c.isMark() || c == u'\'' || c == u'\u2019';
    });
}

bool Spelling::editedAround(const QString &before, const QString &after, int position)
{
    if (before == after)
        return false;
    const qsizetype shorter = std::min(before.size(), after.size());
    qsizetype same = 0;
    while (same < shorter && before.at(same) == after.at(same))
        ++same;
    qsizetype tail = 0;
    while (tail < shorter - same && before.at(before.size() - 1 - tail) == after.at(after.size() - 1 - tail))
        ++tail;
    return position >= same && position <= after.size() - tail;
}

void Spelling::ignore(const QString &word)
{
    if (word.isEmpty() || m_ignored.contains(word))
        return;
    m_ignored.insert(word);
    emit changed();
}
