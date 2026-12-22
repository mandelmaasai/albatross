import QtQuick

// A row with a box to tick, and what it means under it.
Rectangle {
    id: box

    property alias text: label.text
    // A few words more, under the text.
    property alias about: more.text
    property bool checked: false

    signal toggled()

    implicitHeight: Math.max(56, words.height + 24)
    radius: 12
    color: area.containsMouse && enabled ? Theme.hover : Theme.panel
    border.color: activeFocus ? Theme.focus : Theme.line
    border.width: activeFocus ? 4 : 2
    activeFocusOnTab: true
    opacity: enabled ? 1 : 0.6

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat && box.enabled)
                box.toggled()
            event.accepted = true
        }
    }

    Rectangle {
        id: square

        x: 16
        anchors.verticalCenter: parent.verticalCenter
        width: 26
        height: 26
        radius: 6
        color: box.checked ? Theme.accent : Theme.panel
        border.color: box.checked ? Theme.accent : Theme.button
        border.width: 2

        // A tick, drawn as two strokes.
        Rectangle {
            visible: box.checked
            x: 6
            y: 12
            width: 7
            height: 3
            radius: 1.5
            rotation: 45
            color: Theme.onDark
        }
        Rectangle {
            visible: box.checked
            x: 9
            y: 10
            width: 13
            height: 3
            radius: 1.5
            rotation: -50
            color: Theme.onDark
        }
    }

    Column {
        id: words

        x: 58
        width: parent.width - x - 16
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2

        Text {
            id: label

            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            color: Theme.text
            font.pixelSize: 18
        }
        Text {
            id: more

            width: parent.width
            visible: text !== ""
            wrapMode: Text.Wrap
            color: Theme.muted
            font.pixelSize: 14
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        onClicked: {
            box.forceActiveFocus()
            if (box.enabled)
                box.toggled()
        }
    }
}
