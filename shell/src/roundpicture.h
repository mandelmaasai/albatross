#pragma once

#include <QImage>
#include <QQuickPaintedItem>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// A picture that fills its place, with rounded corners, such as the one in a guide
// (AlbatrossGuide.qml). It is read at the size it is shown in, once, and painted
// without graphics effects, which old computers may be slow at.
class RoundPicture : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(qreal radius READ radius WRITE setRadius NOTIFY radiusChanged)
    // As Image.status: 0 without a picture, 1 when it is there, 3 when it cannot be read.
    Q_PROPERTY(int status READ status NOTIFY statusChanged)

public:
    explicit RoundPicture(QQuickItem *parent = nullptr);

    QUrl source() const { return m_source; }
    void setSource(const QUrl &source);
    qreal radius() const { return m_radius; }
    void setRadius(qreal radius);
    int status() const { return m_status; }

    void paint(QPainter *painter) override;

signals:
    void sourceChanged();
    void radiusChanged();
    void statusChanged();

protected:
    void updatePolish() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    void setStatus(int status);

    QUrl m_source;
    QImage m_picture;
    qreal m_radius = 12;
    int m_status = 0;
};
