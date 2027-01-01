import QtQuick

// How loud it is: a line with a filled circle on it, which is dragged. A press on
// the line moves the circle there. It is never highlighted: with the keyboard and
// a gamepad the plus and minus at its ends do the same.
Item {
    id: track

    // From the bottom up, instead of from left to right.
    property bool upright: false
    readonly property alias dragging: area.pressed
    // The circle's middle goes from one end of the line to the other.
    readonly property real length: upright ? height : width
    readonly property real along: length * Math.max(0, Math.min(100, Sound.level)) / 100

    implicitWidth: upright ? 44 : 150
    implicitHeight: upright ? 100 : 44
    enabled: Sound.level >= 0
    opacity: enabled ? 1 : 0.4

    // White under it, so that it is seen on every background.
    Rectangle {
        anchors.centerIn: parent
        width: track.upright ? 10 : track.length + 4
        height: track.upright ? track.length + 4 : 10
        radius: 5
        color: Theme.panel
        border.color: Theme.edge
    }

    Rectangle {
        x: track.upright ? (track.width - width) / 2 : 0
        y: track.upright ? track.height - height : (track.height - height) / 2
        width: track.upright ? 6 : track.along
        height: track.upright ? track.along : 6
        radius: 3
        color: Sound.muted ? Theme.edge : Theme.action
    }

    Rectangle {
        objectName: "volumeHandle"
        x: (track.upright ? track.width / 2 : track.along) - width / 2
        y: (track.upright ? track.height - track.along : track.height / 2) - height / 2
        width: 24
        height: 24
        radius: 12
        color: Sound.muted ? Theme.muted : Theme.forest
        border.color: Theme.panel
        border.width: 3
        scale: area.pressed ? 1.2 : 1
        Behavior on scale { NumberAnimation { duration: Theme.ms(90) } }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        preventStealing: true

        // Dragging it also turns the sound on, if it was off.
        function follow(mouse) {
            const share = track.upright ? 1 - mouse.y / height : mouse.x / width
            Sound.set(Math.round(100 * share), false)
        }

        onPressed: mouse => follow(mouse)
        onPositionChanged: mouse => follow(mouse)
    }
}
