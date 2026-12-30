import QtQuick

// The Create button of Diggy: filled in the green of Action, with a soft plus before
// the word. It is the one thing to press to make something new, so it is the
// only button that is filled from the start.
Rectangle {
    id: button

    property alias text: label.text
    // A white picture in place of the plus. Without text, the button is only that.
    property url picture

    signal clicked()

    implicitWidth: label.text === "" ? 76 : 200
    implicitHeight: 48
    radius: 24
    // Darker under the pointer.
    color: area.containsMouse ? Theme.accent : Theme.action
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

    // The ring for the keyboard and gamepad lies outside, with a gap, because
    // the button itself is already the colour of the ring.
    Rectangle {
        anchors.fill: parent
        anchors.margins: -7
        visible: button.activeFocus
        radius: button.radius + 7
        color: "transparent"
        border.color: Theme.focus
        border.width: 4
    }

    Row {
        anchors.centerIn: parent
        spacing: 12

        Image {
            anchors.verticalCenter: parent.verticalCenter
            visible: button.picture.toString() !== ""
            source: button.picture
            sourceSize: Qt.size(28, 28)
        }
        // A plus with round ends.
        Item {
            visible: button.picture.toString() === ""
            width: 20
            height: 20
            anchors.verticalCenter: parent.verticalCenter

            Rectangle {
                anchors.centerIn: parent
                width: 20
                height: 4
                radius: 2
                color: Theme.onDark
            }
            Rectangle {
                anchors.centerIn: parent
                width: 4
                height: 20
                radius: 2
                color: Theme.onDark
            }
        }
        Text {
            id: label

            visible: text !== ""
            anchors.verticalCenter: parent.verticalCenter
            textFormat: Text.PlainText
            color: Theme.onDark
            font.weight: Font.Medium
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
