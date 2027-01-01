import QtQuick

// The switch of a row that turns something on or off: green with "On", or red with
// "Off", so that it is clear at a glance. The knob moves softly to the other side.
Rectangle {
    id: mark

    property bool on: false

    implicitWidth: 76
    implicitHeight: 32
    radius: height / 2
    color: on ? Theme.ok : Theme.danger

    Behavior on color {
        ColorAnimation {
            duration: Theme.ms(160)
        }
    }

    Text {
        x: mark.on ? 12 : mark.width - width - 12
        anchors.verticalCenter: parent.verticalCenter
        text: mark.on ? "On" : "Off"
        color: Theme.onDark
        font.pixelSize: 14
        font.bold: true
    }
    Rectangle {
        x: mark.on ? mark.width - width - 4 : 4
        y: 4
        width: mark.height - 8
        height: width
        radius: width / 2
        color: Theme.panel

        Behavior on x {
            NumberAnimation {
                duration: Theme.ms(160)
                easing.type: Easing.OutCubic
            }
        }
    }
}
