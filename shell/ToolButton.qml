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
    // Dragged to move something. A DragHandler on a button does not do: before
    // Qt 6.12 or so, a page that can be scrolled takes the drag for itself.
    property bool handle: false
    // The item in whose measures the drag is told, such as the page.
    property Item ground: null
    // A short word on what it does, below it (Tip.qml), for a button with only an icon.
    property string tip: ""
    property int iconSize: 24

    signal clicked()
    signal dragStarted()
    // How far from where the button was pressed.
    signal dragged(real across, real down)
    signal dragEnded()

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
            sourceSize: Qt.size(button.iconSize, button.iconSize)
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

    Tip {
        text: button.tip
        hovered: area.containsMouse
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        preventStealing: button.handle
        onClicked: button.clicked()

        property point from
        property bool dragging: false

        function where(mouse) {
            return mapToItem(button.ground, mouse.x, mouse.y)
        }

        function letGo() {
            if (dragging) {
                dragging = false
                button.dragEnded()
            }
        }

        onPressed: mouse => from = where(mouse)
        onPositionChanged: mouse => {
            if (!button.handle || !pressed)
                return
            const at = where(mouse)
            const across = at.x - from.x
            const down = at.y - from.y
            // A shaky finger is not a drag.
            if (!dragging) {
                if (Math.hypot(across, down) < Qt.styleHints.startDragDistance)
                    return
                dragging = true
                button.dragStarted()
            }
            button.dragged(across, down)
        }
        onReleased: letGo()
        onCanceled: letGo()
    }
}
