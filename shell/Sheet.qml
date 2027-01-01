import QtQuick
import QtQuick.Shapes

// A dialog that covers its parent. Esc closes it, and keys do not pass through.
FocusScope {
    id: sheet

    property alias title: heading.text
    property real panelWidth: 520
    property real panelHeight: 220
    default property alias content: body.data
    // Shows a button in the corner that closes the dialog, or at the bottom, below
    // the rest, where the window has much to choose among.
    property bool closable: false
    property bool closeBelow: false
    property alias closeName: closeButton.objectName
    // Asks for a password: warm paper with the Albatross logo at the top in place of the
    // title, and hills of Nordic Pine at the bottom. The window grows by the logo's height.
    property bool paper: false
    readonly property real paperExtra: paper ? 36 : 0

    signal dismissed()

    anchors.fill: parent
    visible: false
    z: 20

    // Comes softly: the dark behind it first, the window a little later and
    // growing from a little smaller. Short, so that nothing waits for it.
    onVisibleChanged: {
        if (visible)
            opening.restart()
    }

    ParallelAnimation {
        id: opening

        NumberAnimation {
            target: backdrop
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.ms(140)
        }
        NumberAnimation {
            target: panel
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.ms(160)
        }
        NumberAnimation {
            target: panel
            property: "scale"
            from: 0.96
            to: 1
            duration: Theme.ms(200)
            easing.type: Easing.OutCubic
        }
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape && !event.isAutoRepeat)
            sheet.dismissed()
        event.accepted = true
    }

    Rectangle {
        id: backdrop

        anchors.fill: parent
        color: Theme.scrim

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    Rectangle {
        id: panel

        anchors.centerIn: parent
        width: Math.min(sheet.panelWidth, parent.width - 32)
        height: Math.min(sheet.panelHeight + sheet.paperExtra, parent.height - 32)
        radius: sheet.paper ? 24 : Theme.cardRadius
        color: sheet.paper ? Theme.paper : Theme.panel
        border.color: sheet.paper ? Theme.paperEdge : Theme.line
        border.width: 2

        Shadow {}

        // Two soft hills along the bottom, inside the rounded corners: flat colours, drawn
        // to the window's size.
        Shape {
            anchors.fill: parent
            visible: sheet.paper
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: -1
                fillColor: Qt.rgba(232 / 255, 201 / 255, 168 / 255, 0.35)
                startX: 1
                startY: panel.height - 76
                PathCubic {
                    x: panel.width * 0.62
                    y: panel.height - 26
                    control1X: panel.width * 0.18
                    control1Y: panel.height - 106
                    control2X: panel.width * 0.38
                    control2Y: panel.height - 18
                }
                PathCubic {
                    x: panel.width - 1
                    y: panel.height - 50
                    control1X: panel.width * 0.80
                    control1Y: panel.height - 32
                    control2X: panel.width * 0.92
                    control2Y: panel.height - 64
                }
                PathLine { x: panel.width - 1; y: panel.height - 1 - panel.radius }
                PathArc {
                    x: panel.width - 1 - panel.radius
                    y: panel.height - 1
                    radiusX: panel.radius
                    radiusY: panel.radius
                }
                PathLine { x: 1 + panel.radius; y: panel.height - 1 }
                PathArc {
                    x: 1
                    y: panel.height - 1 - panel.radius
                    radiusX: panel.radius
                    radiusY: panel.radius
                }
            }
            ShapePath {
                strokeWidth: -1
                fillColor: Qt.rgba(232 / 255, 201 / 255, 168 / 255, 0.55)
                startX: 1
                startY: panel.height - 36
                PathCubic {
                    x: panel.width * 0.55
                    y: panel.height - 1
                    control1X: panel.width * 0.20
                    control1Y: panel.height - 60
                    control2X: panel.width * 0.36
                    control2Y: panel.height - 6
                }
                PathLine { x: 1 + panel.radius; y: panel.height - 1 }
                PathArc {
                    x: 1
                    y: panel.height - 1 - panel.radius
                    radiusX: panel.radius
                    radiusY: panel.radius
                }
            }
        }
        Image {
            objectName: "sheetLogo"
            x: 28
            y: 24
            visible: sheet.paper
            source: "images/logo-light.svg"
            sourceSize: Qt.size(171, 44)
        }
        Text {
            id: heading

            visible: !sheet.paper
            textFormat: Text.PlainText
            x: 24
            y: 20
            width: parent.width - x - (sheet.closable && !sheet.closeBelow ? closeButton.width + 24 : 24)
            elide: Text.ElideRight
            color: Theme.text
            font.pixelSize: 22
        }
        BarButton {
            id: closeButton

            anchors.right: sheet.closeBelow ? undefined : parent.right
            anchors.left: sheet.closeBelow ? parent.left : undefined
            anchors.top: sheet.closeBelow ? undefined : parent.top
            anchors.bottom: sheet.closeBelow ? parent.bottom : undefined
            anchors.margins: sheet.closeBelow ? 24 : 12
            visible: sheet.closable
            text: sheet.closeBelow ? "Close" : "✕  Close"
            onClicked: sheet.dismissed()
        }
        Item {
            id: body

            anchors.fill: parent
            anchors.margins: sheet.paper ? 28 : 24
            anchors.topMargin: sheet.paper ? 64 + sheet.paperExtra : 64
            anchors.bottomMargin: sheet.closeBelow && sheet.closable ? 24 + closeButton.height + 16 : sheet.paper ? 28 : 24
        }
    }
}
