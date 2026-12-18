#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// The language of the keyboard. The window manager reads it, so it goes for
// every program: Albatross writes it into the profile's own copy of labwc's
// settings, in the folder that distro/package/session names in ALBATROSS_LABWC,
// and asks labwc to read them again. The login screen keeps the keyboard that
// the computer was set up with.
class Keyboards : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The layout that was in use when Albatross started.
    Q_PROPERTY(QString computer READ computer CONSTANT)

public:
    using QObject::QObject;

    static QString computer();
    Q_INVOKABLE void setLayout(const QString &code);
};
