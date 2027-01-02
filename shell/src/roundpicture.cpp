#include "roundpicture.h"

#include <QImageReader>
#include <QPainter>
#include <QQmlFile>
#include <QQuickWindow>
#include <QtMath>
#include <QtQml>

RoundPicture::RoundPicture(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
}

void RoundPicture::setSource(const QUrl &source)
{
    if (m_source == source)
        return;
    m_source = source;
    emit sourceChanged();
    polish();
}

void RoundPicture::setRadius(qreal radius)
{
    if (qFuzzyCompare(m_radius, radius))
        return;
    m_radius = radius;
    emit radiusChanged();
    update();
}

void RoundPicture::setStatus(int status)
{
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged();
}

void RoundPicture::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size())
        polish();
}

// Runs before the next frame, when the size has settled.
void RoundPicture::updatePolish()
{
    update();
    m_picture = QImage();
    if (m_source.isEmpty() || width() < 1 || height() < 1 || !window()) {
        setStatus(0);
        return;
    }
    // As fine as the screen shows it, counting what it is enlarged by around it.
    const qreal parents = mapToScene(QPointF(1, 0)).x() - mapToScene(QPointF(0, 0)).x();
    const qreal fine = qBound(1.0, parents * window()->effectiveDevicePixelRatio(), 4.0);
    const QSize wanted(qCeil(width() * fine), qCeil(height() * fine));
    setTextureSize(wanted);

    // As Image does: a name alone is beside the QML file it is written in.
    const QQmlContext *context = qmlContext(this);
    QImageReader reader(QQmlFile::urlToLocalFileOrQrc(context ? context->resolvedUrl(m_source) : m_source));
    const QSize whole = reader.size();
    if (whole.isValid())
        reader.setScaledSize(whole.scaled(wanted, Qt::KeepAspectRatioByExpanding));
    const QImage picture = reader.read();
    if (picture.isNull()) {
        setStatus(3);
        return;
    }
    // The middle of it.
    m_picture = picture.copy(QRect(QPoint((picture.width() - wanted.width()) / 2,
                                          (picture.height() - wanted.height()) / 2), wanted));
    setStatus(1);
}

void RoundPicture::paint(QPainter *painter)
{
    if (m_picture.isNull())
        return;
    const QRectF whole(0, 0, width(), height());
    QBrush brush(m_picture);
    brush.setTransform(QTransform::fromScale(width() / m_picture.width(), height() / m_picture.height()));
    painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    painter->setPen(Qt::NoPen);
    painter->setBrush(brush);
    painter->drawRoundedRect(whole, m_radius, m_radius);
}
