import QtQuick

// A switch on its own, such as beside the heading of a block in Settings: the green or red
// OnOff, which can be chosen by pointer, touch, keyboard and gamepad. What it turns is up to
// what holds it, which may ask first.
Item {
    id: toggle

    property bool checked: false
    // What a screen reader says it turns.
    property string name: ""

    signal toggled()

    implicitWidth: mark.implicitWidth + 12
    implicitHeight: mark.implicitHeight + 12
    activeFocusOnTab: true
    opacity: enabled ? 1 : 0.4
    Accessible.role: Accessible.CheckBox
    Accessible.name: name
    Accessible.checked: checked
    Keys.onPressed: event => {
        if (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter
                && event.key !== Qt.Key_Space)
            return
        if (!event.isAutoRepeat)
            toggle.toggled()
        event.accepted = true
    }

    // The ring of the keyboard and gamepad, round the switch.
    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: "transparent"
        border.color: Theme.focus
        border.width: toggle.activeFocus ? 4 : 0
    }
    OnOff {
        id: mark

        anchors.centerIn: parent
        on: toggle.checked
    }
    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: {
            toggle.forceActiveFocus()
            toggle.toggled()
        }
    }
}
