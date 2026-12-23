import QtQuick
import QtQuick.Window

// Above other programs' windows, such as Firefox, which have no albatross button
// of their own: a strip as high as the bar of an app, with the same buttons. The
// albatross is held to close the window in front.
Window {
    id: strip

    // Measured as the home screen is, which is 720 high, but never smaller.
    readonly property real unit: Math.max(1, Math.min(Screen.width / 1280, Screen.height / 720))
    property bool placed: false
    // The program in front is playing sound.
    property bool playing: false

    // The button beside the albatross was pressed.
    signal switchAsked()

    objectName: "strip"
    title: "Albatross"
    width: Screen.width
    height: Math.round(Theme.barHeight * unit)
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
    transientParent: null
    color: Theme.panel
    visible: false

    // It has to be put in its place before it is first shown.
    Component.onCompleted: {
        OtherWindows.placeStrip(strip)
        placed = true
        visible = Qt.binding(() => OtherWindows.inFront)
    }
    onHeightChanged: {
        if (placed)
            OtherWindows.placeStrip(strip)
    }

    Item {
        width: strip.width / strip.unit
        height: Theme.barHeight
        scale: strip.unit
        transformOrigin: Item.TopLeft

        HomeButton {
            id: button

            objectName: "stripButton"
            x: 8
            anchors.verticalCenter: parent.verticalCenter
            onClicked: OtherWindows.close()
        }

        // Esc held while the other program is in front closes it too, with the
        // circle closing here. The program still gets the key, so a short press
        // does there what it always does.
        Connections {
            target: EscapeKey

            // Not behind the lock, where the program in front is not to be touched.
            function onPressed() {
                if (OtherWindows.inFront && !OtherWindows.locked && !button.closing)
                    button.start()
            }

            function onReleased() {
                if (button.closing)
                    button.stop()
            }
        }

        SwitchButton {
            id: switcher

            objectName: "stripSwitch"
            // As far from the albatross as in the bar of an app.
            x: 70
            anchors.verticalCenter: parent.verticalCenter
            onClicked: strip.switchAsked()
        }

        VolumeControl {
            id: volume

            objectName: "stripVolume"
            anchors.left: switcher.right
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            visible: strip.playing || dragging
        }

        Text {
            objectName: "stripTitle"
            anchors.left: volume.visible ? volume.right : switcher.right
            anchors.right: parent.right
            anchors.margins: 16
            anchors.verticalCenter: parent.verticalCenter
            text: button.closing ? "Keep holding to close" : OtherWindows.title
            // A web page chooses its title, which must not be read as anything else.
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: Theme.text
            font.pixelSize: 20
        }

        // The same line as under the bar of an app.
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 2
            color: Theme.line
        }

        // The thumb covers the button and its circle, so how far it has come is
        // also shown along the strip.
        Rectangle {
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            width: parent.width * button.progress
            height: 5
            color: Theme.aurora
        }
    }
}
