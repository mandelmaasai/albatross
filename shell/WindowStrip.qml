import QtQuick
import QtQuick.Window

// Above other programs' windows, such as Firefox, which have no albatross button
// of their own: a strip high enough for a thumb, with a button that is held to
// close the window in front.
Window {
    id: strip

    // Measured as the home screen is, which is 720 high, but never smaller.
    readonly property real unit: Math.max(1, Math.min(Screen.width / 1280, Screen.height / 720))
    property bool placed: false

    // The button beside the albatross was pressed.
    signal switchAsked()

    objectName: "strip"
    title: "Albatross"
    width: Screen.width
    height: Math.round(76 * unit)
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
        height: 76
        scale: strip.unit
        transformOrigin: Item.TopLeft

        HomeButton {
            id: button

            objectName: "stripButton"
            x: 8
            y: 6
            width: 64
            height: 64
            pictureSize: Qt.size(36, 36)
            onClicked: OtherWindows.close()
        }

        // Esc held while the other program is in front closes it too, with the
        // circle closing here. The program still gets the key, so a short press
        // does there what it always does.
        Connections {
            target: EscapeKey

            function onPressed() {
                if (OtherWindows.inFront && !button.closing)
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
            x: 80
            y: 6
            width: 64
            height: 64
            onClicked: strip.switchAsked()
        }

        Text {
            objectName: "stripTitle"
            anchors.left: switcher.right
            anchors.right: parent.right
            anchors.margins: 16
            anchors.verticalCenter: parent.verticalCenter
            text: button.closing ? "Keep holding to close"
                  : Jobs.message !== "" ? Jobs.message : OtherWindows.title
            // A web page chooses its title, which must not be read as anything else.
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: Theme.text
            font.pixelSize: 20

            MouseArea {
                anchors.fill: parent
                enabled: Jobs.message !== "" && Jobs.failure
                onClicked: Jobs.dismiss()
            }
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
