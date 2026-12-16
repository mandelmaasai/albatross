#include "wallpaper.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QPainter>
#include <QSaveFile>
#include <QUrl>

namespace {
// The home screen is 1280×720 and is scaled to the window; this is enough for a large screen.
constexpr int widest = 1920;
constexpr int highest = 1080;
constexpr qint64 largestFile = 40 * 1024 * 1024;

QString copyPath()
{
    return QDir::homePath() + QLatin1String("/.config/albatross/wallpaper.jpg");
}

QString addressOf(const QString &path)
{
    // A new picture has the same name, so the time says that it is another.
    return QUrl::fromLocalFile(path).toString() + u'?'
            + QString::number(QFileInfo(path).lastModified().toMSecsSinceEpoch());
}
}

QVariantMap Wallpaper::fromFile(const QString &path) const
{
    const auto problem = [](const QString &text) {
        return QVariantMap{{QStringLiteral("error"), text}};
    };
    const QFileInfo info(path);
    if (!info.isFile() || info.size() > largestFile)
        return problem(tr("That picture cannot be read."));
    QImageReader reader(path);
    reader.setAutoTransform(true);
    QImage picture = reader.read();
    if (picture.isNull())
        return problem(tr("That picture cannot be read."));
    if (picture.width() > widest || picture.height() > highest)
        picture = picture.scaled(widest, highest, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    // A picture with clear parts has them white, as a JPEG has no such thing.
    QImage flat(picture.size(), QImage::Format_RGB32);
    flat.fill(Qt::white);
    QPainter painter(&flat);
    painter.drawImage(0, 0, picture);
    painter.end();

    QDir().mkpath(QFileInfo(copyPath()).path());
    QSaveFile file(copyPath());
    if (!file.open(QIODevice::WriteOnly) || !flat.save(&file, "JPEG", 90) || !file.commit())
        return problem(tr("The picture could not be saved."));
    return {{QStringLiteral("url"), addressOf(copyPath())}};
}

QString Wallpaper::current() const
{
    return QFileInfo::exists(copyPath()) ? addressOf(copyPath()) : QString();
}
