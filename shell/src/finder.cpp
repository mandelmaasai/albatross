#include "finder.h"
#include "foldermodel.h"

#include <QDir>
#include <QFileInfo>
#include <QStringList>

#include <algorithm>

namespace {

// So that typing stays quick also with very many files on an old computer.
constexpr int mostLookedAt = 20000;

struct Found
{
    int rank;
    QString name;
    QFileInfo file;
};

int rankOf(const QString &name, const QString &wanted)
{
    qsizetype at = name.indexOf(wanted);
    if (at < 0)
        return -1;
    if (at == 0)
        return 0;
    for (; at > 0; at = name.indexOf(wanted, at + 1)) {
        if (!name.at(at - 1).isLetterOrNumber())
            return 1;
    }
    return 2;
}

// A Mac may write "å" as an "a" and a ring of its own.
QString plain(const QString &text)
{
    return text.normalized(QString::NormalizationForm_C).toLower();
}

} // namespace

QVariantList Finder::find(const QString &text, int most) const
{
    const QString wanted = plain(text.trimmed());
    if (wanted.isEmpty() || most <= 0)
        return QVariantList();

    const QString area = FolderModel::documentArea();
    QList<Found> found;
    // Level by level, so that what lies near the top is looked at first.
    QStringList folders{area};
    int looked = 0;
    for (qsizetype i = 0; i < folders.size() && looked < mostLookedAt; ++i) {
        const QFileInfoList entries = QDir(folders.at(i)).entryInfoList(
                QDir::AllEntries | QDir::NoDotAndDotDot | QDir::NoSymLinks,
                QDir::Name | QDir::IgnoreCase);
        for (const QFileInfo &entry : entries) {
            ++looked;
            if (entry.isDir())
                folders << entry.filePath();
            const QString name = plain(entry.fileName());
            const int rank = rankOf(name, wanted);
            if (rank >= 0)
                found << Found{rank, name, entry};
        }
    }

    std::stable_sort(found.begin(), found.end(), [](const Found &a, const Found &b) {
        return a.rank != b.rank ? a.rank < b.rank : a.name.size() < b.name.size();
    });

    QVariantList result;
    for (const Found &entry : std::as_const(found).mid(0, most)) {
        const QString below = QDir(area).relativeFilePath(entry.file.path());
        result << QVariantMap{{QStringLiteral("path"), entry.file.filePath()},
                              {QStringLiteral("name"), entry.file.fileName()},
                              {QStringLiteral("folder"),
                               below == QLatin1String(".") ? tr("Computer") : below},
                              {QStringLiteral("isFolder"), entry.file.isDir()},
                              {QStringLiteral("rank"), entry.rank}};
    }
    return result;
}
