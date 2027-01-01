import QtQuick

// The round button with an arrow beside a password or a code, which goes on: of
// glass with a white rim and a white arrow. On a picture, such as behind the lock,
// the glass is light; on a light card, as at the sign-in, it is darkened so that it
// shows, and looks the same.
Rectangle {
    id: button

    // It lies on a picture, not on a light card.
    property bool onPicture: false

    signal clicked()

    implicitWidth: 56
    implicitHeight: 56
    radius: height / 2
    color: onPicture ? (area.containsMouse ? "#66ffffff" : "#40ffffff")
           : area.containsMouse ? "#a64b4b4b" : "#804b4b4b"
    border.color: activeFocus ? Theme.focus : "#b3ffffff"
    border.width: activeFocus ? 4 : 2
    opacity: enabled ? 1 : 0.4
    activeFocusOnTab: true

    Behavior on color {
        ColorAnimation { duration: Theme.ms(Theme.quick) }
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
