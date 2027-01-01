import QtQuick

// Where the external screen stands beside the primary one, when the screens are
// extended (Settings, Display): the two as rectangles in their shapes. The
// external one is dragged to a side with the mouse or a finger, and lands on the
// nearest. With keys or a game controller: Enter takes it, the arrows move it and
// Enter or Esc puts it down. While this has the keys, each real screen shows its
// name in a corner.
FocusScope {
    id: arrangement

    readonly property var primary: Screens.list.find(screen => screen.primary) ?? null
    readonly property var external: Screens.list.find(screen => !screen.primary) ?? null
    // Taken with Enter, so that the arrows move it.
    property bool held: false
    readonly property bool dragging: area.drag.active
    readonly property string place: Screens.place
    readonly property real gap: 6

    // The sizes on the desktop, the external one in its own pixels.
    readonly property real primaryWidth: primary ? primary.width : 16
    readonly property real primaryHeight: primary ? primary.height : 9
    readonly property real externalWidth: external ? external.width : 16
    readonly property real externalHeight: external ? external.height : 9
    readonly property bool sideways: place === "left" || place === "right"
    // How much smaller the picture is than the screens.
    readonly property real ratio: Math.min(
            (width - 40) / (sideways ? primaryWidth + externalWidth : Math.max(primaryWidth, externalWidth)),
            (height - 40) / (sideways ? Math.max(primaryHeight, externalHeight) : primaryHeight + externalHeight))

    function choose(side) {
        Prefs.screenPlace = side
        Screens.place = side
    }

    // Where the external screen is for a side, beside the primary one, in the middle of it.
    function spot(side) {
        const w = externalWidth * ratio
        const h = externalHeight * ratio
        const left = primaryBox.x
        const top = primaryBox.y
        if (side === "left")
            return Qt.point(left - w - gap, top + (primaryBox.height - h) / 2)
        if (side === "above")
            return Qt.point(left + (primaryBox.width - w) / 2, top - h - gap)
        if (side === "below")
            return Qt.point(left + (primaryBox.width - w) / 2, top + primaryBox.height + gap)
        return Qt.point(left + primaryBox.width + gap, top + (primaryBox.height - h) / 2)
    }

    // The side whose place is nearest to where the external one was let go.
    function nearest() {
        let best = place
        let shortest = Infinity
        for (const side of ["left", "right", "above", "below"]) {
            const at = spot(side)
            const distance = Math.hypot(at.x - externalBox.x, at.y - externalBox.y)
            if (distance < shortest) {
                shortest = distance
                best = side
            }
        }
        return best
    }

    objectName: "screenArrangement"
    implicitHeight: 280
    activeFocusOnTab: true

    // The screens show their names while this has the keys, or is dragged.
    Binding {
        target: Screens
        property: "arranging"
        value: arrangement.visible && (arrangement.activeFocus || arrangement.dragging)
    }
    Component.onDestruction: Screens.arranging = false
    onActiveFocusChanged: {
        if (!activeFocus)
            held = false
    }

    Keys.onPressed: event => {
        const key = event.key
        if (key === Qt.Key_Return || key === Qt.Key_Enter || key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                held = !held
        } else if (key === Qt.Key_Escape && held) {
            held = false
        } else if (held && key === Qt.Key_Left) {
            choose("left")
        } else if (held && key === Qt.Key_Right) {
            choose("right")
        } else if (held && key === Qt.Key_Up) {
            choose("above")
        } else if (held && key === Qt.Key_Down) {
            choose("below")
        } else {
            return
        }
        event.accepted = true
    }

    Rectangle {
        id: frame

        anchors.fill: parent
        radius: 10
        color: Theme.page
        // The ring is where the keyboard or gamepad is, and only one has it.
        border.color: arrangement.activeFocus ? Theme.focus : Theme.line
        border.width: arrangement.activeFocus ? 5 : 2
    }

    Item {
        id: field

        anchors.fill: parent

        // The primary screen stays in the middle of what both take up.
        Rectangle {
            id: primaryBox

            objectName: "arrangePrimary"
            readonly property real both: arrangement.sideways
                    ? width + arrangement.externalWidth * arrangement.ratio + arrangement.gap
                    : height + arrangement.externalHeight * arrangement.ratio + arrangement.gap

            width: arrangement.primaryWidth * arrangement.ratio
            height: arrangement.primaryHeight * arrangement.ratio
            x: arrangement.place === "left" ? (field.width + both) / 2 - width
               : arrangement.place === "right" ? (field.width - both) / 2
               : (field.width - width) / 2
            y: arrangement.place === "above" ? (field.height + both) / 2 - height
               : arrangement.place === "below" ? (field.height - both) / 2
               : (field.height - height) / 2
            // Drawn as the home screen, as in the list of open apps: a few
            // icons and the half circle. It stays here; the apps can be moved to the other.
            radius: 10
            color: Theme.forest

            Rectangle {
                id: primaryGlass

                anchors.fill: parent
                anchors.margins: 6
                radius: 5
                clip: true
                color: "#f4f1ec"

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height * 0.16
                    spacing: parent.width * 0.08

                    Repeater {
                        model: 3

                        Rectangle {
                            width: Math.max(8, primaryGlass.height * 0.1)
                            height: width
                            radius: width / 2
                            color: "#8fa89a"
                        }
                    }
                }
                Rectangle {
                    width: parent.height * 0.42
                    height: width
                    radius: width / 2
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height - height * 0.4
                    color: Theme.forest
                }
            }
            Column {
                anchors.centerIn: parent
                width: parent.width - 20
                spacing: 2

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: "Home screen"
                    color: Theme.text
                    font.pixelSize: 16
                    font.weight: Font.Medium
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: arrangement.primary ? arrangement.primary.label : ""
                    color: Theme.label
                    font.pixelSize: 14
                }
            }
        }

        Rectangle {
            id: externalBox

            objectName: "arrangeExternal"
            readonly property point home: arrangement.spot(arrangement.place)

            width: arrangement.externalWidth * arrangement.ratio
            height: arrangement.externalHeight * arrangement.ratio
            x: home.x
            y: home.y
            // An empty screen, by its own name. Taken, its edge is the highlight's colour.
            radius: 10
            color: area.pressed || arrangement.held ? Theme.focus : Theme.forest

            Rectangle {
                anchors.fill: parent
                anchors.margins: 6
                radius: 5
                color: area.pressed || arrangement.held ? "#e9efed" : "#f4f1ec"
            }

            Behavior on x {
                enabled: !area.drag.active
                NumberAnimation { duration: Theme.ms(160); easing.type: Easing.OutCubic }
            }
            Behavior on y {
                enabled: !area.drag.active
                NumberAnimation { duration: Theme.ms(160); easing.type: Easing.OutCubic }
            }

            Text {
                anchors.centerIn: parent
                width: parent.width - 20
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: arrangement.held ? "Use the arrows" : arrangement.external ? arrangement.external.label : ""
                color: Theme.text
                font.pixelSize: 14
                font.weight: Font.Medium
            }

            MouseArea {
                id: area

                anchors.fill: parent
                cursorShape: Qt.OpenHandCursor
                drag.target: externalBox
                drag.threshold: 4
                // Not taken for scrolling the page.
                preventStealing: true
                onPressed: arrangement.forceActiveFocus()
                // Let go, it lands at the nearest side; where it was, if that is the same.
                onReleased: {
                    const side = arrangement.nearest()
                    if (side !== arrangement.place)
                        arrangement.choose(side)
                    externalBox.x = Qt.binding(() => externalBox.home.x)
                    externalBox.y = Qt.binding(() => externalBox.home.y)
                }
            }
        }
    }
}
