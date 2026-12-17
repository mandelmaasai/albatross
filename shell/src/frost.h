#pragma once

#include <QImage>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QQuickWindow>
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
    // A picture whose solid parts are windows: through them the background is
    // seen as it is, sharp, and nothing else is drawn.
    Q_PROPERTY(QUrl mask READ mask WRITE setMask NOTIFY maskChanged)

public:
    explicit Frost(QQuickItem *parent = nullptr);

    QUrl source() const { return m_source; }
    void setSource(const QUrl &source);
    QQuickItem *backdrop() const { return m_backdrop; }
    void setBackdrop(QQuickItem *backdrop);
    QUrl mask() const { return m_mask; }
    void setMask(const QUrl &mask);

    void paint(QPainter *painter) override;

signals:
    void sourceChanged();
    void backdropChanged();
    void maskChanged();

protected:
    void updatePolish() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    // How many pixels of the screen go to one unit of this item, counting its
    // parents' scale and the screen's own. What is drawn is made so fine, so
    // that it is not blurred when it is enlarged.
    qreal detail() const;
    qreal enlarged() const;

    QPointer<QQuickWindow> m_window;
    QUrl m_source;
    QUrl m_mask;
    QPointer<QQuickItem> m_backdrop;
    QImage m_blurred;
};
