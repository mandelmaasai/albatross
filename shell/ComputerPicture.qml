import QtQuick
import QtQuick.Shapes

// This computer, as a screen in black and white with the Albatross mark on it, on a stand: in
// the pictures of the firewall and of connecting to a wireless network.
Item {
    id: computer

    implicitWidth: 120
    implicitHeight: 104

    Rectangle {
        id: screen

        width: parent.width
        height: 86
        radius: 6
        color: "#111111"

        Rectangle {
            anchors.fill: parent
            anchors.margins: 6
            radius: 2
            color: "#ffffff"

            // The mark, from images/bird.svg, in black.
            Item {
                anchors.centerIn: parent
                width: 46
                height: 46

                Shape {
                    width: 180
                    height: 180
                    scale: parent.width / 180
                    transformOrigin: Item.TopLeft
                    preferredRendererType: Shape.CurveRenderer

                    ShapePath {
                        fillColor: "#111111"
                        strokeColor: "transparent"
                        PathSvg {
                            path: "M1 102A90 90 0 0 1 165 40C138 29 102 32 79 52C60 69 38 99 1 102Z"
                        }
                    }
                    ShapePath {
                        fillColor: "#111111"
                        strokeColor: "transparent"
                        PathSvg {
                            path: "M6 121C35 130 65 122 85 100C105 78 125 56 150 53C162 52 171 57 176 64"
                                  + "A90 90 0 0 1 90 180C105 165 118 148 132 138C110 150 75 158 48 152"
                                  + "C30 148 16 137 6 121Z"
                        }
                    }
                }
            }
        }
    }
    // The stand.
    Rectangle {
        x: parent.width / 2 - width / 2
        y: screen.height
        width: 16
        height: 12
        color: "#111111"
    }
    Rectangle {
        x: parent.width / 2 - width / 2
        y: screen.height + 12
        width: 60
        height: 6
        radius: 3
        color: "#111111"
    }
}
