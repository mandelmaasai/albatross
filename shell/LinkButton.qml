import QtQuick

// A choice that looks like a link: coloured words, underlined under the pointer, with
// a ring around them when the keyboard or gamepad is on them. As large to press as a
// button, for a finger.
Item {
    id: link

    property alias text: label.text
    // Takes something away: reddish.
    property bool danger: false

    signal clicked()

    implicitWidth: label.implicitWidth + 24
    implicitHeight: 44
    opacity: enabled ? 1 : 0.4
    activeFocusOnTab: true
    Accessible.role: Accessible.Link
    Accessible.name: text
    Accessible.onPressAction: link.clicked()

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                link.clicked()
            event.accepted = true
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: "transparent"
        border.color: Theme.focus
        border.width: link.activeFocus ? 3 : 0
    }
    Text {
        id: label

        anchors.centerIn: parent
        color: link.danger ? Theme.danger : Theme.accent
        font.pixelSize: 17
        font.weight: Font.Medium
        font.underline: area.containsMouse
    }
    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: {
            link.forceActiveFocus()
            link.clicked()
        }
    }
}
