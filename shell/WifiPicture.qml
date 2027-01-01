pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// Connecting to a wireless network, as a picture in the manner of the firewall's: this computer
// on the left, the network as a disc with the waves of Wi-Fi on the right, and a line between
// them. While it tries, dots run from the computer to the network and its waves light up one
// after another. Connected, the line is green with a tick in the middle; failed, it is faded
// with a cross.
Item {
    id: picture

    // The network's name, under it.
    property string name: ""
    // "connecting", "connected" or "failed".
    property string stage: "connecting"

    readonly property bool trying: stage === "connecting"
    readonly property bool joined: stage === "connected"
    // The computer and the network, as large as each other.
    readonly property real side: 120
    readonly property real middle: 60
    // Where the line begins and ends.
    readonly property real near: side + 14
    readonly property real far: width - side - 14
    // How many of the waves are lit while it tries, 0 to 3, over and over.
    property int lit: 3
    property real phase: 0

    implicitHeight: networkCaption.y + networkCaption.height

    NumberAnimation on phase {
        running: picture.trying && picture.visible && !Theme.still
        from: 0
        to: 1
        duration: 1600
        loops: Animation.Infinite
    }
    Timer {
        running: picture.trying && picture.visible
        interval: 350
        repeat: true
        onTriggered: picture.lit = (picture.lit + 1) % 4
        onRunningChanged: picture.lit = running ? 0 : 3
    }

    ComputerPicture {
        y: picture.middle - 50
        width: picture.side
    }
    Text {
        x: picture.side / 2 - width / 2
        y: picture.middle + picture.side / 2 + 6
        text: "Computer"
        color: Theme.text
        font.pixelSize: 15
        font.weight: Font.Medium
    }

    // The line between them: faint while it tries, green when connected, faded when it failed.
    Rectangle {
        x: picture.near
        y: picture.middle - height / 2
        width: Math.max(0, picture.far - picture.near)
        height: picture.joined ? 4 : 2
        radius: height / 2
        color: picture.joined ? Theme.ok : picture.trying ? Theme.line : Theme.muted
        opacity: picture.stage === "failed" ? 0.35 : 1
    }
    // Three, a third of the way apart, fading in and out at the ends.
    Repeater {
        model: picture.trying ? 3 : 0

        Rectangle {
            required property int index
            readonly property real along: (picture.phase + index / 3) % 1

            objectName: "wifiRunning"
            x: picture.near + (picture.far - picture.near) * along - width / 2
            y: picture.middle - height / 2
            width: 12
            height: 12
            radius: 6
            color: Theme.accent
            border.color: Theme.panel
            border.width: 2
            opacity: Math.min(1, along * 5, (1 - along) * 5)
        }
    }
    // A tick when connected, a cross when it failed.
    Rectangle {
        objectName: "wifiOutcome"
        visible: !picture.trying
        x: (picture.near + picture.far) / 2 - width / 2
        y: picture.middle - height / 2
        width: 40
        height: 40
        radius: 20
        color: picture.joined ? Theme.ok : Theme.danger
        border.color: Theme.panel
        border.width: 3
        scale: visible ? 1 : 0.6

        Behavior on scale {
            NumberAnimation {
                duration: 220
                easing.type: Easing.OutBack
            }
        }

        Text {
            anchors.centerIn: parent
            text: picture.joined ? "✓" : "✕"
            color: Theme.onDark
            font.pixelSize: 20
            font.bold: true
        }
    }

    // The network: a disc with the dot and three waves of Wi-Fi, lit from the dot outwards.
    Rectangle {
        id: network

        readonly property color wave: picture.joined ? Theme.ok
                                      : picture.trying ? Theme.accent : Theme.muted

        // The colour of a wave, counted from the dot: faint until it is lit.
        function shade(wave) {
            return wave < picture.lit ? network.wave : Theme.line
        }

        x: picture.width - width
        y: picture.middle - height / 2
        width: picture.side
        height: picture.side
        radius: width / 2
        color: Theme.accentSoft
        border.color: picture.joined ? Theme.ok : Theme.line
        border.width: 2

        Shape {
            id: waves

            // Where the waves spread from, a little under the middle.
            readonly property real cx: network.width / 2
            readonly property real cy: network.height * 0.68

            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: network.shade(0)
                strokeWidth: 7
                capStyle: ShapePath.RoundCap
                fillColor: "transparent"
                PathAngleArc {
                    moveToStart: true
                    centerX: waves.cx
                    centerY: waves.cy
                    radiusX: 16
                    radiusY: 16
                    startAngle: -135
                    sweepAngle: 90
                }
            }
            ShapePath {
                strokeColor: network.shade(1)
                strokeWidth: 7
                capStyle: ShapePath.RoundCap
                fillColor: "transparent"
                PathAngleArc {
                    moveToStart: true
                    centerX: waves.cx
                    centerY: waves.cy
                    radiusX: 30
                    radiusY: 30
                    startAngle: -135
                    sweepAngle: 90
                }
            }
            ShapePath {
                strokeColor: network.shade(2)
                strokeWidth: 7
                capStyle: ShapePath.RoundCap
                fillColor: "transparent"
                PathAngleArc {
                    moveToStart: true
                    centerX: waves.cx
                    centerY: waves.cy
                    radiusX: 44
                    radiusY: 44
                    startAngle: -135
                    sweepAngle: 90
                }
            }
        }
        Rectangle {
            x: waves.cx - width / 2
            y: waves.cy - height / 2
            width: 12
            height: 12
            radius: 6
            color: network.wave
        }
    }
    Text {
        id: networkCaption

        x: picture.width - picture.side / 2 - width / 2
        y: picture.middle + picture.side / 2 + 6
        width: Math.min(implicitWidth, picture.side + 40)
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        // A name is what somebody else has made up.
        textFormat: Text.PlainText
        text: picture.name
        color: Theme.text
        font.pixelSize: 15
        font.weight: Font.Medium
    }
}
