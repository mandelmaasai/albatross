import QtQuick
import QtQuick.Window

// While the screens are arranged in Settings, Display: the name of each screen in
// its upper right corner, so that it is clear which is which. Installed on Linux.
Window {
    id: corner

    property string text

    // Measured as the home screen is, which is 720 high, but never smaller.
    readonly property real unit: Math.max(1, Math.min(Screen.width / 1280, Screen.height / 720))

    objectName: "screenName"
    title: "Albatross"
    width: Math.round(label.width * unit)
    height: Math.round(label.height * unit)
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
    transientParent: null
    color: "transparent"
    visible: false

    // It has to be put in its place before it is first shown.
    Component.onCompleted: {
        OtherWindows.placeCorner(corner, Math.round(24 * unit))
        visible = true
    }

    Rectangle {
        id: label

        width: name.implicitWidth + 48
        height: 64
        scale: corner.unit
        transformOrigin: Item.TopLeft
        radius: 14
        color: Theme.night

        Text {
            id: name

            anchors.centerIn: parent
            text: corner.text
            color: "white"
            font.pixelSize: 30
            font.weight: Font.Medium
        }
    }
}
