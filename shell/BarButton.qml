import QtQuick

// A button for top bars and dialogs, usable with both mouse and keyboard.
Rectangle {
    id: button

    property alias text: label.text
    // Filled in when it is the chosen one of several.
    property bool checked: false

    signal clicked()

    implicitWidth: Math.max(110, label.implicitWidth + 40)
    implicitHeight: 48
    radius: 24
    color: checked ? "#3f6fc8" : area.containsMouse ? "#55ffffff" : "#26ffffff"
    border.color: "#9cc8ff"
    border.width: activeFocus ? 3 : 0
    opacity: enabled ? 1 : 0.4
    activeFocusOnTab: true

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                button.clicked()
            event.accepted = true
        }
    }

    Text {
        id: label

        anchors.centerIn: parent
        color: "white"
        font.pixelSize: 18
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.clicked()
    }
}
