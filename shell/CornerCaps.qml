import QtQuick
import QtQuick.Shapes

// Rounds the corners of a picture by covering them with the colour behind it. A
// picture cannot be cut round without an effect, which costs a graphics card's
// memory or does nothing without one; four small corners cost nothing.
Shape {
    id: caps

    // What lies behind the picture.
    property color color: Theme.page
    property real radius: Theme.cardRadius

    anchors.fill: parent
    preferredRendererType: Shape.CurveRenderer

    component Cap: ShapePath {
        id: cap

        // The corner, and which way the curve bends from it.
        property real cornerX
        property real cornerY
        property real sideX
        property real sideY
        property real radius

        fillColor: "transparent"
        strokeColor: "transparent"
        startX: cornerX
        startY: cornerY

        PathLine {
            x: cap.cornerX + cap.sideX * cap.radius
            y: cap.cornerY
        }
        PathArc {
            x: cap.cornerX
            y: cap.cornerY + cap.sideY * cap.radius
            radiusX: cap.radius
            radiusY: cap.radius
            direction: cap.sideX * cap.sideY > 0 ? PathArc.Counterclockwise : PathArc.Clockwise
        }
        PathLine {
            x: cap.cornerX
            y: cap.cornerY
        }
    }

    Cap { cornerX: 0; cornerY: 0; sideX: 1; sideY: 1; radius: caps.radius; fillColor: caps.color }
    Cap {
        cornerX: caps.width; cornerY: 0; sideX: -1; sideY: 1
        radius: caps.radius; fillColor: caps.color
    }
    Cap {
        cornerX: 0; cornerY: caps.height; sideX: 1; sideY: -1
        radius: caps.radius; fillColor: caps.color
    }
    Cap {
        cornerX: caps.width; cornerY: caps.height; sideX: -1; sideY: -1
        radius: caps.radius; fillColor: caps.color
    }
}
