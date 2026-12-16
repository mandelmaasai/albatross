#pragma once

#include <QColor>
#include <QFont>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

#include <memory>

// A terminal: a shell on a pseudo terminal, with libvterm keeping track of what
// is on the screen. Without libvterm Albatross is built without it, and only
// says so (available).
class Terminal : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    explicit Terminal(QQuickItem *parent = nullptr);
    ~Terminal() override;

    static bool available();

    // Starts the user's shell, once.
    // With a command, the shell runs that and the terminal ends with it.
    Q_INVOKABLE void start(const QString &command = QString());
    // Esc is also held to close the app, so what is short is sent from outside.
    Q_INVOKABLE void sendEscape();
    // What is on the screen now, a line for each row.
    Q_INVOKABLE QString screenText() const;

    void paint(QPainter *painter) override;

signals:
    // The shell has ended.
    void finished();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void inputMethodEvent(QInputMethodEvent *event) override;
    QVariant inputMethodQuery(Qt::InputMethodQuery query) const override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    struct Session;
    std::unique_ptr<Session> d;

    QFont m_font;
    qreal m_cellWidth = 8;
    qreal m_cellHeight = 16;
    qreal m_ascent = 12;
};
