import QtQuick
import QtQuick.Window

// The notice over another program's window, such as Firefox, where Albatross
// cannot draw in its own window. Only on Linux, where there are such windows; it
// takes no keys, so what is typed keeps going to the program.
Window {
    id: shelf

    // Measured as the home screen is, which is 720 high, but never smaller.
    readonly property real unit: Math.max(1, Math.min(Screen.width / 1280, Screen.height / 720))
    readonly property int margin: Math.round(16 * unit)
    property bool placed: false

    objectName: "noticeWindow"
    title: "Albatross"
    width: Math.round(card.width * unit)
    height: Math.round(card.height * unit)
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus | Qt.WindowStaysOnTopHint
    transientParent: null
    color: "transparent"
    visible: false

    // It has to be put in its place before it is first shown.
    Component.onCompleted: {
        OtherWindows.placeNotice(shelf, margin)
        placed = true
        // Never over the lock: a notice may tell what a message says.
        visible = Qt.binding(() => OtherWindows.inFront && card.visible && !OtherWindows.locked)
    }

    NoticeCard {
        id: card

        names: "noticeOutside"
        scale: shelf.unit
        transformOrigin: Item.TopLeft
    }
}
