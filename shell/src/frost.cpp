#include "frost.h"

#include <QImageReader>
#include <QPainter>
#include <QQmlFile>
#include <QQuickWindow>
#include <QtMath>
#include <cmath>

namespace {

// Gives each pixel the average of those around it, first sideways and then
// up and down.
QImage boxBlur(const QImage &image, int radius)
{
    QImage result = image;
    for (const bool sideways : {true, false}) {
        const QImage from = result;
        for (int y = 0; y < from.height(); ++y) {
            for (int x = 0; x < from.width(); ++x) {
                int red = 0, green = 0, blue = 0;
                for (int step = -radius; step <= radius; ++step) {
                    const QRgb pixel = from.pixel(
                            sideways ? qBound(0, x + step, from.width() - 1) : x,
                            sideways ? y : qBound(0, y + step, from.height() - 1));
                    red += qRed(pixel);
                    green += qGreen(pixel);
                    blue += qBlue(pixel);
                }
                const int count = 2 * radius + 1;
                result.setPixel(x, y, qRgb(red / count, green / count, blue / count));
            }
        }
    }
    return result;
}

}

Frost::Frost(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
}

void Frost::setSource(const QUrl &source)
{
    if (m_source == source)
        return;
    m_source = source;
    emit sourceChanged();
    polish();
}

void Frost::setMask(const QUrl &mask)
{
    if (m_mask == mask)
        return;
    m_mask = mask;
    emit maskChanged();
    polish();
}

void Frost::setImage(const QImage &image)
{
    m_image = image;
    emit imageChanged();
    polish();
}

void Frost::setRound(bool round)
{
    if (m_round == round)
        return;
    m_round = round;
    emit roundChanged();
    update();
}

void Frost::setRadius(qreal radius)
{
    if (m_radius == radius)
        return;
    m_radius = radius;
    emit radiusChanged();
    update();
}

void Frost::setBackdrop(QQuickItem *backdrop)
{
    if (m_backdrop == backdrop)
        return;
    if (m_backdrop)
        m_backdrop->disconnect(this);
    m_backdrop = backdrop;
    if (backdrop) {
        connect(backdrop, &QQuickItem::widthChanged, this, &QQuickItem::polish);
        connect(backdrop, &QQuickItem::heightChanged, this, &QQuickItem::polish);
    }
    emit backdropChanged();
    polish();
}

void Frost::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    polish();
}

// The window being resized changes the scale of the home screen, and so how
// fine the picture has to be.
void Frost::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickPaintedItem::itemChange(change, value);
    if (change != ItemSceneChange)
        return;
    if (m_window)
        m_window->disconnect(this);
    m_window = value.window;
    if (m_window) {
        connect(m_window, &QWindow::widthChanged, this, &QQuickItem::polish);
        connect(m_window, &QWindow::heightChanged, this, &QQuickItem::polish);
    }
    polish();
}

// How much this item is enlarged by what it sits in. In steps of a half, so that a
// window being dragged does not make it all anew at every pixel.
qreal Frost::enlarged() const
{
    if (!window())
        return 1;
    const qreal parents = mapToScene(QPointF(1, 0)).x() - mapToScene(QPointF(0, 0)).x();
    return qBound(1.0, std::ceil(parents * 2 - 0.01) / 2, 4.0);
}

qreal Frost::detail() const
{
    return window() ? enlarged() * window()->effectiveDevicePixelRatio() : 1;
}

// Runs before the next frame, when the sizes and positions have settled.
void Frost::updatePolish()
{
    m_blurred = QImage();
    const qreal fine = detail();
    // The picture is made as fine as the screen shows it, and painting still goes on
    // in the units of the item.
    const QSize texture(qCeil(width() * fine), qCeil(height() * fine));
    if (textureSize() != texture)
        setTextureSize(texture);
    update();
    if ((m_source.isEmpty() && m_image.isNull()) || !m_backdrop || width() < 1 || height() < 1
            || m_backdrop->width() < 1 || m_backdrop->height() < 1)
        return;

    QImageReader reader(m_image.isNull() ? QQmlFile::urlToLocalFileOrQrc(m_source) : QString());
    // The drawn backgrounds are made at the size of the home screen, and for a
    // window to see through, as fine as the screen.
    if (m_image.isNull() && reader.format() == "svg") {
        qreal wanted = 1;
        if (!m_mask.isEmpty() && m_backdrop && window()) {
            wanted = qMax(1.0, qMax(m_backdrop->width() / 1280, m_backdrop->height() / 720)
                                       * window()->effectiveDevicePixelRatio());
        }
        reader.setScaledSize(QSize(qCeil(1280 * wanted), qCeil(720 * wanted)));
    }
    const QImage picture = (m_image.isNull() ? reader.read() : m_image)
                                   .convertToFormat(QImage::Format_RGB32);
    if (picture.isNull())
        return;

    // Where in the picture this item is, when the picture fills the backdrop.
    const qreal scale = qMax(m_backdrop->width() / picture.width(),
                             m_backdrop->height() / picture.height());
    const QPointF offset((m_backdrop->width() - picture.width() * scale) / 2,
                         (m_backdrop->height() - picture.height() * scale) / 2);
    const QRectF here = mapRectToItem(m_backdrop, QRectF(0, 0, width(), height()));
    const QRectF behind((here.topLeft() - offset) / scale, here.size() / scale);

    // A good deal more than what is behind, so that also a small circle gets
    // the colours from around it. Made small first, which blurs most of it and
    // costs little.
    const qreal perPixel = width() / behind.width();
    const qreal margin = 48 / perPixel;
    const QRect taken = behind.adjusted(-margin, -margin, margin, margin).toRect();
    const int shrink = 12;
    // Where the circle reaches past the edge of the picture there is nothing to
    // take, and nothing is drawn there.
    const QRect inside = taken.intersected(picture.rect());
    if (inside.isEmpty())
        return;
    const QRectF target((inside.x() - behind.x()) * perPixel, (inside.y() - behind.y()) * perPixel,
                        inside.width() * perPixel, inside.height() * perPixel);
    if (!m_mask.isEmpty()) {
        const QImage window(QQmlFile::urlToLocalFileOrQrc(m_mask));
        if (window.isNull())
            return;
        m_blurred = QImage(qCeil(width() * fine), qCeil(height() * fine),
                           QImage::Format_ARGB32_Premultiplied);
        m_blurred.fill(Qt::transparent);
        QPainter sharp(&m_blurred);
        sharp.setRenderHint(QPainter::SmoothPixmapTransform);
        sharp.scale(fine, fine);
        sharp.drawImage(target, picture.copy(inside));
        sharp.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        sharp.drawImage(QRectF(0, 0, width(), height()), window);
        return;
    }
    QImage small = picture.copy(inside).scaled(qMax(1, qRound(target.width() / shrink)),
                                               qMax(1, qRound(target.height() / shrink)),
                                               Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    for (int pass = 0; pass < 3; ++pass)
        small = boxBlur(small, 3);

    m_blurred = QImage(qRound(width()), qRound(height()), QImage::Format_ARGB32_Premultiplied);
    m_blurred.fill(Qt::transparent);
    QPainter painter(&m_blurred);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(target, small);
}

void Frost::paint(QPainter *painter)
{
    if (m_blurred.isNull())
        return;
    if (!m_mask.isEmpty()) {
        painter->setRenderHint(QPainter::SmoothPixmapTransform);
        painter->drawImage(QRectF(0, 0, width(), height()), m_blurred);
        return;
    }
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    if (!m_round && m_radius <= 0) {
        painter->drawImage(QRectF(0, 0, width(), height()), m_blurred);
        return;
    }
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(QBrush(m_blurred));
    if (m_round)
        painter->drawEllipse(QRectF(0, 0, width(), height()));
    else
        painter->drawRoundedRect(QRectF(0, 0, width(), height()), m_radius, m_radius);
}
