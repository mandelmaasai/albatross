#pragma once

#include <QImage>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

// The pictures of apps that others have made are of every shape. Here they are
// made round, as Albatross's own.
class RoundIcons : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // Also tells the engine how "image://round/" is drawn.
    static RoundIcons *create(QQmlEngine *engine, QJSEngine *);

    // The address of the round picture of a file; any other address as it is.
    Q_INVOKABLE QString of(const QString &picture) const;

    // A picture that fills the circle is cut to it. One of another shape is
    // made smaller and put on a light disc.
    static QImage rounded(const QImage &picture, int size);

private:
    RoundIcons() = default;
};
