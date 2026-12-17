import QtQuick

// A dialog that covers its parent. Esc closes it, and keys do not pass through.
FocusScope {
    id: sheet

    property alias title: heading.text
    property real panelWidth: 520
    property real panelHeight: 220
    default property alias content: body.data
    // Shows a button in the corner that closes the dialog.
    property bool closable: false
    property alias closeName: closeButton.objectName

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
            duration: 140
        }
        NumberAnimation {
            target: panel
            property: "opacity"
            from: 0
            to: 1
            duration: 160
        }
        NumberAnimation {
            target: panel
            property: "scale"
            from: 0.96
            to: 1
            duration: 200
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
        height: Math.min(sheet.panelHeight, parent.height - 32)
        radius: 16
        color: Theme.panel
        border.color: Theme.line
        border.width: 2

        Text {
            id: heading

            textFormat: Text.PlainText
            x: 24
            y: 20
            width: parent.width - x - (sheet.closable ? closeButton.width + 24 : 24)
            elide: Text.ElideRight
            color: Theme.text
            font.pixelSize: 22
        }
        BarButton {
            id: closeButton

            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 12
            visible: sheet.closable
            text: "✕  Close"
            onClicked: sheet.dismissed()
        }
        Item {
            id: body

            anchors.fill: parent
            anchors.margins: 24
            anchors.topMargin: 64
        }
    }
}
