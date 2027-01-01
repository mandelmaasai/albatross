import QtQuick
import QtQuick.Window

// Installed on Linux, the lock lies over every window, panel and notice on one
// screen, and takes every key, so that nothing behind it can be reached: the
// window manager gives the keys to no other window while it is there. One for
// each screen; the first holds where the password is written, the others are dark.
Window {
    id: cover

    property bool main: true
    property var avatar: ({})
    property string name
    property url background
    property var check: null
    property bool leaving: false

    objectName: main ? "lockWindow" : "lockCover"
    title: "Albatross"
    flags: Qt.FramelessWindowHint
    transientParent: null
    // The lock screen draws its own dark, so that it can fade in and out over what is
    // behind; the window shows nothing of its own.
    color: "transparent"
    visible: false

    // It has to be put in its place before it is first shown.
    Component.onCompleted: {
        OtherWindows.placeCover(cover, cover.main)
        visible = true
        if (main) {
            requestActivate()
            view.begin()
        }
    }

    // The other screens are only dark.
    Rectangle {
        property real shown: 0

        anchors.fill: parent
        visible: !cover.main
        color: Theme.night
        opacity: cover.leaving ? 0 : shown
        Component.onCompleted: shown = 1

        Behavior on opacity {
            NumberAnimation {
                duration: Theme.ms(260)
                easing.type: Easing.OutCubic
            }
        }
    }
    LockScreen {
        id: view

        anchors.fill: parent
        visible: cover.main
        focus: true
        leaving: cover.leaving
        avatar: cover.avatar
        name: cover.name
        background: cover.background
        check: cover.check
    }
}
