import QtQuick

// A button in a toolbar: an icon or a letter. A mouse click does not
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
    radius: height / 2
    color: primary ? (area.containsMouse ? Theme.text : Theme.button)
           : checked ? Theme.accentSoft
           : area.containsMouse ? Theme.hover : Theme.panel
    border.color: activeFocus ? Theme.focus : checked ? Theme.accent
                  : primary ? Theme.button : Theme.edge
    border.width: activeFocus ? 4 : 2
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
            color: button.primary ? Theme.onDark : button.checked ? Theme.accent : Theme.button
            font.pixelSize: 18
            font.weight: Font.Medium
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.clicked()
    }
}
