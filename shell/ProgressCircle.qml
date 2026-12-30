pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The circle around an icon while something is done with it: empty at first, it
// fills as far as it has come, and a part of it goes round while that is not
// known. All of it is red if it did not work.
Item {
    id: circle

    // 0 to 100, or -1 if not known.
    property int percent: -1
    property bool failed: false
    // Nothing moves where it is not seen.
    property bool moving: true
    readonly property bool turning: percent < 0 && !failed

    component Arc: ShapePath {
        id: arc

        property real degrees: 360

        fillColor: "transparent"
        capStyle: ShapePath.RoundCap

        PathAngleArc {
            centerX: circle.width / 2
            centerY: circle.height / 2
            radiusX: circle.width / 2 - 4
            radiusY: circle.height / 2 - 4
            startAngle: -90
            sweepAngle: arc.degrees
        }
    }

    // The empty circle, white so that it shows on every background.
    Shape {
        anchors.fill: parent

        Arc {
            strokeColor: "#e6ffffff"
            strokeWidth: 8
        }
    }

    Shape {
        anchors.fill: parent
        visible: !circle.turning && (circle.failed || circle.percent > 0)

        Arc {
            strokeColor: circle.failed ? Theme.danger : Theme.forest
            strokeWidth: 5
            degrees: circle.failed ? 360 : 3.6 * circle.percent
        }
    }

    Shape {
        anchors.fill: parent
        visible: circle.turning

        Arc {
            strokeColor: Theme.forest
            strokeWidth: 5
            degrees: 90
        }

        RotationAnimator on rotation {
            running: circle.turning && circle.moving && circle.visible
            from: 0
            to: 360
            duration: 1400
            loops: Animation.Infinite
        }
    }
}
