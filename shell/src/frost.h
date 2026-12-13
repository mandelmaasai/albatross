#pragma once

#include <QImage>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// A round piece of frosted glass: the part of the background picture that is
// behind it, blurred. It is worked out once, and again only when the picture or
// the size of the window changes, so it costs nothing while nothing happens. It
// needs no graphics effects, which old computers may be slow at.
class Frost : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    // The picture, and the item that shows it cropped to fill its own size.
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(QQuickItem *backdrop READ backdrop WRITE setBackdrop NOTIFY backdropChanged)

public:
    explicit Frost(QQuickItem *parent = nullptr);

    QUrl source() const { return m_source; }
    void setSource(const QUrl &source);
    QQuickItem *backdrop() const { return m_backdrop; }
    void setBackdrop(QQuickItem *backdrop);

    void paint(QPainter *painter) override;

signals:
    void sourceChanged();
    void backdropChanged();

protected:
    void updatePolish() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    QUrl m_source;
    QPointer<QQuickItem> m_backdrop;
    QImage m_blurred;
};
