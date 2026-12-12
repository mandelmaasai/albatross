import QtQuick

// A button in Writer's light theme: an icon or a letter. A mouse click does not
// move the keyboard focus, so the selection in the text stays.
Rectangle {
    id: button

    property alias icon: picture.source
    property alias text: label.text
    property alias textFont: label.font
    // Shown as switched on, like Bold when the text is bold.
    property bool checked: false
    property bool primary: false

    signal clicked()

    implicitWidth: primary ? content.implicitWidth + 40 : 44
    implicitHeight: 44
    radius: 8
    color: primary ? "#1a62e8"
           : checked ? "#d3e2fd"
           : area.containsMouse ? "#e8eefb" : "transparent"
    border.color: primary ? "#0b1f4d" : "#1a62e8"
    border.width: activeFocus ? 3 : 0
    opacity: enabled ? 1 : 0.35
    activeFocusOnTab: true

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                button.clicked()
            event.accepted = true
        }
    }

    Row {
        id: content

        anchors.centerIn: parent
        spacing: 8

        Image {
            id: picture

            anchors.verticalCenter: parent.verticalCenter
            visible: source.toString() !== ""
            sourceSize: Qt.size(24, 24)
        }
        Text {
            id: label

            anchors.verticalCenter: parent.verticalCenter
            visible: text !== ""
            color: button.primary ? "white" : button.checked ? "#1a62e8" : "#1b2742"
            font.pixelSize: 18
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.clicked()
    }
}
