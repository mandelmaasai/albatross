#include "roundicons.h"

#include <QImageReader>
#include <QPainter>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QUrl>

#include <cmath>

namespace {

constexpr auto encoding = QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals;

class Provider : public QQuickImageProvider
{
public:
    Provider() : QQuickImageProvider(QQuickImageProvider::Image) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &wanted) override
    {
        const int asked = qMax(wanted.width(), wanted.height());
        const int edge = asked > 0 ? qBound(16, asked, 512) : 128;
        QImageReader reader(QUrl(QString::fromUtf8(QByteArray::fromBase64(id.toLatin1(), encoding)))
                                    .toLocalFile());
        // A drawing (SVG) is drawn at the size asked for.
        const QSize natural = reader.size();
        if (natural.isValid())
            reader.setScaledSize(natural.scaled(edge, edge, Qt::KeepAspectRatio));
        const QImage picture = reader.read();
        const QImage result = picture.isNull() ? QImage() : RoundIcons::rounded(picture, edge);
        if (size)
            *size = result.size();
        return result;
    }
};

} // namespace

RoundIcons *RoundIcons::create(QQmlEngine *engine, QJSEngine *)
{
    // The engine takes care of it from here.
    engine->addImageProvider(QStringLiteral("round"), new Provider);
    return new RoundIcons;
}

QString RoundIcons::of(const QString &picture) const
{
    if (!picture.startsWith(QLatin1String("file:")))
        return picture;
    return QLatin1String("image://round/")
            + QString::fromLatin1(picture.toUtf8().toBase64(encoding));
}

QImage RoundIcons::rounded(const QImage &picture, int size)
{
    const QImage source = picture.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    QImage result(size, size, QImage::Format_ARGB32_Premultiplied);
    result.fill(Qt::transparent);

    // What is seen of it, without the empty edge that many icons have, and
    // without shadows.
    int left = source.width(), top = source.height(), right = -1, bottom = -1;
    for (int y = 0; y < source.height(); ++y) {
        for (int x = 0; x < source.width(); ++x) {
            if (qAlpha(source.pixel(x, y)) < 128)
                continue;
            left = qMin(left, x);
            right = qMax(right, x);
            top = qMin(top, y);
            bottom = qMax(bottom, y);
        }
    }
    if (right < 0)
        return result;

    // That part, in the middle of a square that it just fits in.
    const QRectF seen(left, top, right - left + 1, bottom - top + 1);
    const qreal scale = size / qMax(seen.width(), seen.height());
    const QRectF place((size - seen.width() * scale) / 2, (size - seen.height() * scale) / 2,
                       seen.width() * scale, seen.height() * scale);
    QImage square = result;
    {
        QPainter painter(&square);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(place, source, seen);
    }

    // How much of the circle it covers, and how far out from the middle it goes.
    const qreal middle = size / 2.0;
    int inside = 0, covered = 0;
    qreal far = 0;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const int alpha = qAlpha(square.pixel(x, y));
            const qreal from = std::hypot(x + 0.5 - middle, y + 0.5 - middle);
            if (from <= middle - 1) {
                ++inside;
                covered += alpha > 200;
            }
            if (alpha >= 128)
                far = qMax(far, from);
        }
    }

    QPainter painter(&result);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    painter.setPen(Qt::NoPen);
    if (covered >= inside * 0.9) {
        painter.setBrush(QBrush(square));
        painter.drawEllipse(QRectF(0, 0, size, size));
    } else {
        // The light grey of the pages, which is seen on white and on dark.
        painter.setBrush(QColor(0xec, 0xec, 0xeb));
        painter.drawEllipse(QRectF(0, 0, size, size));
        const qreal smaller = qMin(1.0, middle * 0.78 / qMax(far, 1.0));
        painter.translate(middle, middle);
        painter.scale(smaller, smaller);
        painter.drawImage(QPointF(-middle, -middle), square);
    }
    return result;
}
