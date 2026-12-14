import QtQuick

// A row with an on/off switch.
Rectangle {
    id: toggle

    property alias text: label.text
    // The icon of a service, shown before the text.
    property string icon: ""
    property bool checked: false

    signal toggled()

    implicitHeight: 56
    radius: 12
    color: area.containsMouse ? Theme.hover : Theme.panel
    border.color: activeFocus ? Theme.focus : Theme.line
    border.width: activeFocus ? 4 : 2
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
        color: Theme.text
        font.pixelSize: 18
    }

    Rectangle {
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        width: 56
        height: 30
        radius: 15
        color: toggle.checked ? Theme.accent : Theme.edge

        Rectangle {
            x: toggle.checked ? parent.width - width - 3 : 3
            y: 3
            width: 24
            height: 24
            radius: 12
            color: Theme.panel
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        onClicked: toggle.toggled()
    }
}
