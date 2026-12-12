import QtQuick

// A row with an on/off switch.
Rectangle {
    id: toggle

    property alias text: label.text
    // The icon of a service, shown before the text.
    property string icon: ""
    property bool checked: false
    property bool light: false

    signal toggled()

    implicitHeight: 56
    radius: 12
    color: area.containsMouse ? (light ? "#dbe4f8" : "#33ffffff") : (light ? "#eef2fb" : "#1affffff")
    border.color: light ? "#1a62e8" : "#9cc8ff"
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

    ServiceIcon {
        x: 12
        anchors.verticalCenter: parent.verticalCenter
        visible: toggle.icon !== ""
        icon: toggle.icon
        size: 32
    }

    Text {
        id: label

        x: toggle.icon !== "" ? 56 : 18
        anchors.verticalCenter: parent.verticalCenter
        color: toggle.light ? "#14213d" : "white"
        font.pixelSize: 18
    }

    Rectangle {
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        width: 56
        height: 30
        radius: 15
        color: toggle.checked ? "#3f8cff" : toggle.light ? "#aab4cf" : "#4a5578"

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
