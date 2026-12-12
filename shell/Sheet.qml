import QtQuick

// A dialog that covers its parent. Esc closes it, and keys do not pass through.
FocusScope {
    id: sheet

    property alias title: heading.text
    property real panelWidth: 520
    property real panelHeight: 220
    default property alias content: body.data

    signal dismissed()

    anchors.fill: parent
    visible: false
    z: 20

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape && !event.isAutoRepeat)
            sheet.dismissed()
        event.accepted = true
    }

    Rectangle {
        anchors.fill: parent
        color: "#c0101828"

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(sheet.panelWidth, parent.width - 32)
        height: Math.min(sheet.panelHeight, parent.height - 32)
        radius: 16
        color: "#2a3a5e"

        Text {
            id: heading

            x: 24
            y: 20
            color: "white"
            font.pixelSize: 22
        }
        Item {
            id: body

            anchors.fill: parent
            anchors.margins: 24
            anchors.topMargin: 64
        }
    }
}
