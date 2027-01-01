import QtQuick

// Touch keyboard, on or off: a wooden tile with a finger on it, a line, the words and a
// switch, green with the knob to the right when it is on. The same in Settings, Devices,
// Keyboard, where it is turned on, and small on the keyboard on the screen, where it is
// turned off. What it turns is up to what holds it.
Rectangle {
    id: toggle

    property bool checked: false
    // Small, as a key on the keyboard on the screen, whose own highlight it shows.
    property bool compact: false
    // Shown highlighted: where it has the keys itself, or where the keyboard walks to it.
    property bool selected: activeFocus

    signal toggled()

    readonly property real tile: compact ? 32 : 52
    readonly property real padding: compact ? 8 : 14
    readonly property bool pointed: area.containsMouse

    // From the words' own length, not from what is left of the width for them.
    implicitWidth: tile + 2 + 2 * content.spacing + label.implicitWidth + knobTrack.width
                   + 3 * padding + (compact ? 0 : 16)
    implicitHeight: compact ? 48 : 80
    radius: compact ? 8 : 24
    color: pointed ? "#f3ede4" : Theme.paper
    border.color: selected ? Theme.focus : Theme.paperEdge
    border.width: selected ? 4 : 2
    activeFocusOnTab: !compact
    Accessible.role: Accessible.CheckBox
    Accessible.name: "Touch keyboard"
    Accessible.checked: checked
    Keys.onPressed: event => {
        if (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter
                && event.key !== Qt.Key_Space)
            return
        if (!event.isAutoRepeat)
            toggle.toggled()
        event.accepted = true
    }

    Row {
        id: content

        x: toggle.padding
        anchors.verticalCenter: parent.verticalCenter
        spacing: toggle.compact ? 8 : 18

        // Light wood, a little darker at the foot.
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: toggle.tile
            height: toggle.tile
            radius: toggle.tile * 0.24
            gradient: Gradient {
                GradientStop { position: 0; color: "#ebcd9f" }
                GradientStop { position: 1; color: "#dcb37f" }
            }

            Image {
                anchors.centerIn: parent
                source: "images/touch.svg"
                width: toggle.tile * 0.78
                height: width
                sourceSize: Qt.size(width * 2, height * 2)
            }
        }
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 2
            height: toggle.tile * 0.9
            radius: 1
            color: "#e2d8c9"
        }
        Text {
            id: label

            // What is left beside the switch; shortened with … where it does not fit.
            readonly property real room: toggle.width - 3 * toggle.padding - knobTrack.width
                                         - (toggle.compact ? 0 : 16) - toggle.tile - 2
                                         - 2 * content.spacing

            anchors.verticalCenter: parent.verticalCenter
            width: Math.max(0, Math.min(implicitWidth, room))
            elide: Text.ElideRight
            text: "Touch keyboard"
            color: "#3b2f25"
            font.pixelSize: toggle.compact ? 16 : 22
            font.weight: Font.Medium
        }
    }

    // The switch: green when on, red when off, the knob sliding softly across.
    Rectangle {
        id: knobTrack

        objectName: "touchKeyboardSwitch"
        anchors.right: parent.right
        anchors.rightMargin: toggle.padding + (toggle.compact ? 0 : 8)
        anchors.verticalCenter: parent.verticalCenter
        width: toggle.compact ? 48 : 76
        height: toggle.compact ? 26 : 40
        radius: height / 2
        color: toggle.checked ? "#5f7f3b" : Theme.danger
        border.color: Qt.darker(color, 1.15)
        border.width: 1

        Behavior on color {
            ColorAnimation {
                duration: Theme.ms(160)
            }
        }

        Rectangle {
            x: toggle.checked ? parent.width - width - 3 : 3
            anchors.verticalCenter: parent.verticalCenter
            width: parent.height - 6
            height: width
            radius: width / 2
            color: "#ffffff"
            border.color: "#d9d2c6"
            border.width: 1

            Behavior on x {
                NumberAnimation {
                    duration: Theme.ms(160)
                    easing.type: Easing.OutCubic
                }
            }
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: {
            if (toggle.activeFocusOnTab)
                toggle.forceActiveFocus()
            toggle.toggled()
        }
    }
}
