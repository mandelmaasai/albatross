import QtQuick

// A lever from 0 to 100 per cent, in steps of ten. Drag the handle or click
// along the track; Left and Right on the keyboard take a step.
FocusScope {
    id: lever

    property int value: 0
    readonly property int step: 10
    readonly property string phase: value >= 100 ? "Complete" : value <= 0 ? "Not started"
                                                                           : "In progress"

    implicitWidth: 420
    implicitHeight: 52
    activeFocusOnTab: true

    function setValue(next) {
        value = Math.max(0, Math.min(100, Math.round(next / step) * step))
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Left || event.key === Qt.Key_Down) {
            setValue(value - step)
        } else if (event.key === Qt.Key_Right || event.key === Qt.Key_Up) {
            setValue(value + step)
        } else if (event.key === Qt.Key_Home) {
            setValue(0)
        } else if (event.key === Qt.Key_End) {
            setValue(100)
        } else {
            return
        }
        event.accepted = true
    }

    Rectangle {
        id: track

        x: 14
        width: parent.width - 28 - 150
        height: 10
        radius: 5
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.line
        border.color: lever.activeFocus ? Theme.focus : "transparent"
        border.width: 2

        Rectangle {
            width: parent.width * lever.value / 100
            height: parent.height
            radius: 5
            color: lever.value >= 100 ? Theme.accent : Theme.button
        }
        // A mark at every ten.
        Repeater {
            model: 11

            delegate: Rectangle {
                required property int index

                x: track.width * index / 10 - 1
                y: track.height + 4
                width: 2
                height: index % 5 === 0 ? 8 : 4
                color: Theme.edge
            }
        }
        Rectangle {
            x: track.width * lever.value / 100 - width / 2
            anchors.verticalCenter: parent.verticalCenter
            width: 30
            height: 30
            radius: 15
            color: Theme.panel
            border.color: lever.activeFocus ? Theme.focus : Theme.button
            border.width: lever.activeFocus ? 4 : 3
        }
        MouseArea {
            objectName: "leverTrack"
            x: -14
            width: parent.width + 28
            y: -20
            height: parent.height + 40
            onPressed: mouse => {
                lever.forceActiveFocus()
                lever.setValue((mouse.x - 14) / track.width * 100)
            }
            onPositionChanged: mouse => lever.setValue((mouse.x - 14) / track.width * 100)
        }
    }
    Text {
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: 140
        horizontalAlignment: Text.AlignRight
        text: lever.value + "% · " + lever.phase
        color: Theme.label
        font.pixelSize: 15
    }
}
