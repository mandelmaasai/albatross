import QtQuick

// The round button with an arrow beside a password or a code, which goes on. On a
// white card it is filled in Spruce Forest; on a picture, such as behind the lock,
// it is of light glass with a white rim.
Rectangle {
    id: button

    // It lies on a picture, not on a card.
    property bool onPicture: false

    signal clicked()

    implicitWidth: 56
    implicitHeight: 56
    radius: height / 2
    color: onPicture ? (area.containsMouse ? "#66ffffff" : "#40ffffff")
           : area.containsMouse ? Qt.darker(Theme.accent, 1.4) : Theme.accent
    border.color: activeFocus ? Theme.focus : onPicture ? "#b3ffffff" : Theme.accent
    border.width: activeFocus ? 4 : 2
    opacity: enabled ? 1 : 0.4
    activeFocusOnTab: true

    Behavior on color {
        ColorAnimation { duration: Theme.quick }
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                button.clicked()
            event.accepted = true
        }
    }

    Image {
        anchors.centerIn: parent
        source: "images/arrow-light.svg"
        sourceSize: Qt.size(28, 28)
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.clicked()
    }
}
