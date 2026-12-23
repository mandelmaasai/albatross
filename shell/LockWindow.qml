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

    objectName: main ? "lockWindow" : "lockCover"
    title: "Albatross"
    flags: Qt.FramelessWindowHint
    transientParent: null
    color: Theme.night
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

    LockScreen {
        id: view

        anchors.fill: parent
        visible: cover.main
        focus: true
        avatar: cover.avatar
        name: cover.name
        background: cover.background
        check: cover.check
    }
}
