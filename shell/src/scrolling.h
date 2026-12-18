#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Which way the wheel of a mouse, or two fingers on a touchpad, moves a page. The
// window manager decides that, so it goes for every program, also the browser:
// Albatross writes it into the profile's own copy of labwc's settings and asks
// labwc to read them again. The copy is made at login by distro/package/session,
// which names its folder in ALBATROSS_LABWC.
class Scrolling : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Only in the installed Albatross is there such a copy.
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    using QObject::QObject;

    bool available() const;
    Q_INVOKABLE void setReversed(bool reversed);
};
