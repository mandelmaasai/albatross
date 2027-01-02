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
    // A picture given as it is, such as a small one of the screen, in place of
    // the one at source.
    Q_PROPERTY(QImage image READ image WRITE setImage NOTIFY imageChanged)
    // Round, as by the half circle, or filling the whole item.
    Q_PROPERTY(bool round READ round WRITE setRound NOTIFY roundChanged)
    // The corners, when it fills the whole item.
    Q_PROPERTY(qreal radius READ radius WRITE setRadius NOTIFY radiusChanged)

public:
    explicit Frost(QQuickItem *parent = nullptr);

    QUrl source() const { return m_source; }
    void setSource(const QUrl &source);
    QQuickItem *backdrop() const { return m_backdrop; }
    void setBackdrop(QQuickItem *backdrop);
    QUrl mask() const { return m_mask; }
    void setMask(const QUrl &mask);
    QImage image() const { return m_image; }
    void setImage(const QImage &image);
    bool round() const { return m_round; }
    void setRound(bool round);
    qreal radius() const { return m_radius; }
    void setRadius(qreal radius);

    // Something it lies in has moved: what is behind it is another part.
    Q_INVOKABLE void renew() { polish(); }

    void paint(QPainter *painter) override;

signals:
    void sourceChanged();
    void backdropChanged();
    void maskChanged();
    void imageChanged();
    void roundChanged();
    void radiusChanged();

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
    QImage m_image;
    bool m_round = true;
    qreal m_radius = 0;
};
