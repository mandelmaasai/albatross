#include "spelling.h"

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
}

void Spelling::load()
{
    QHash<QString, std::shared_ptr<Dictionary>> loaded;
#ifdef ALBATROSS_HUNSPELL
    for (const QString &code : std::as_const(m_languages)) {
        const QString name = dictionaryFor(code);
        if (name.isEmpty() || loaded.contains(name))
            continue;
        // Each is read once, and kept while it is in use.
        if (m_loaded.contains(name)) {
            loaded.insert(name, m_loaded.value(name));
            continue;
        }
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
                break;
            }
            loaded.insert(name, dictionary);
            break;
        }
    }
#endif
    const bool same = QSet<QString>(loaded.keyBegin(), loaded.keyEnd())
                      == QSet<QString>(m_loaded.keyBegin(), m_loaded.keyEnd());
    m_loaded = loaded;
    // Every open document is marked anew, so only when something changed.
    if (!same)
        emit changed();
}

bool Spelling::correct(const QString &word) const
{
    if (m_loaded.isEmpty() || word.isEmpty())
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
    QStringList all(m_own.cbegin(), m_own.cend());
    all.sort();
    QDir().mkpath(QFileInfo(wordsPath()).absolutePath());
    QSaveFile file(wordsPath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(all.join(u'\n').toUtf8() + '\n');
        file.commit();
    }
    emit changed();
}

void Spelling::ignore(const QString &word)
{
    if (word.isEmpty() || m_ignored.contains(word))
        return;
    m_ignored.insert(word);
    emit changed();
}
