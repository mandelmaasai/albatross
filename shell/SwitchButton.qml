import QtQuick

// Beside the albatross in every app: shows the open apps, to go to one of them.
// A short press is enough, unlike the albatross, which closes the app.
Item {
    id: button

    signal clicked()

    readonly property bool pointedAt: area.containsMouse

    implicitWidth: 52
    implicitHeight: 52
    activeFocusOnTab: true

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                button.clicked()
            event.accepted = true
        }
    }

    Rectangle {
        id: disc

        anchors.fill: parent
        anchors.margins: 4
        radius: width / 2
        color: area.containsMouse ? Theme.button : Theme.panel
        border.color: button.activeFocus ? Theme.focus : Theme.button
        border.width: button.activeFocus ? 4 : 2

        // Two windows, one behind the other.
        Item {
            id: windows

            readonly property real side: disc.width * 0.3
            readonly property color ink: area.containsMouse ? Theme.onDark : Theme.button

            anchors.centerIn: parent
            width: side * 1.6
            height: side * 1.6

            Rectangle {
                width: windows.side
                height: windows.side
                radius: 3
                color: "transparent"
                border.color: windows.ink
                border.width: 2
            }
            Rectangle {
                x: windows.side * 0.6
                y: windows.side * 0.6
                width: windows.side
                height: windows.side
                radius: 3
                color: disc.color
                border.color: windows.ink
                border.width: 2
            }
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.clicked()
    }
}
