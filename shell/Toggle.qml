import QtQuick

// A row with an on/off switch.
Rectangle {
    id: toggle

    property alias text: label.text
    property bool checked: false

    signal toggled()

    implicitHeight: 56
    radius: 12
    color: area.containsMouse ? "#33ffffff" : "#1affffff"
    border.color: "#9cc8ff"
    border.width: activeFocus ? 3 : 0
    activeFocusOnTab: true

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                toggle.toggled()
            event.accepted = true
        }
    }

    Text {
        id: label

        x: 18
        anchors.verticalCenter: parent.verticalCenter
        color: "white"
        font.pixelSize: 18
    }

    Rectangle {
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        width: 56
        height: 30
        radius: 15
        color: toggle.checked ? "#3f8cff" : "#4a5578"

        Rectangle {
            x: toggle.checked ? parent.width - width - 3 : 3
            y: 3
            width: 24
            height: 24
            radius: 12
            color: "white"
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        onClicked: toggle.toggled()
    }
}
