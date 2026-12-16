#pragma once

#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// A picture of the user's own as the background of the home screen. The picture is
// copied into the settings folder, made smaller if it is large, so that it works if the
// original is moved, and so that a photograph of many megapixels does not fill the
// memory of an old computer.
class Wallpaper : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    // Makes the background from a picture. Gives {url} with the address of the copy, or
    // {error} with what is wrong. The address changes every time, so that a new picture is shown.
    Q_INVOKABLE QVariantMap fromFile(const QString &path) const;
    // The address of the copy, if there is one.
    Q_INVOKABLE QString current() const;
};
