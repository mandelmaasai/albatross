import QtQuick

// A button for top bars and dialogs, usable with both mouse and keyboard.
Rectangle {
    id: button

    property alias text: label.text
    // The icon of a service, shown before the text.
    property string icon: ""
    // Filled in when it is the chosen one of several.
    property bool checked: false
    // For an app with a light theme.
    property bool light: false

    signal clicked()

    implicitWidth: Math.max(110, label.implicitWidth + (icon !== "" ? 70 : 40))
    implicitHeight: 48
    radius: 24
    color: checked ? (light ? "#2f66d0" : "#3f6fc8")
                   : area.containsMouse ? (light ? "#e3eafb" : "#55ffffff")
                                        : (light ? "white" : "#26ffffff")
    // A light button has an outline, so that it stands out from a light page.
    border.color: !light ? "#9cc8ff" : activeFocus ? "#0b2f75" : "#b9c5e0"
    border.width: activeFocus ? 3 : light && !checked ? 1 : 0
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

    ServiceIcon {
        anchors.right: label.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        visible: button.icon !== ""
        icon: button.icon
        size: 26
    }

    Text {
        id: label

        anchors.centerIn: parent
        anchors.horizontalCenterOffset: button.icon !== "" ? 17 : 0
        color: button.light && !button.checked ? "#14213d" : "white"
        font.pixelSize: 18
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.clicked()
    }
}
