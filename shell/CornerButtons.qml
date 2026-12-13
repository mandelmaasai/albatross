pragma ComponentBehavior: Bound

import QtQuick

// The two buttons that belong to the bird in the lower left corner of the home
// screen: Settings above it and power to the right of it. They cannot be moved.
// A short press on power unfolds what can be done around it. Each of those has
// to be held, as the albatross does to close an app, and so does the power
// button itself to log out at once.
FocusScope {
    id: corner

    // The middle of the circle around the bird, in the coordinates of the home
    // screen.
    property point hub
    // The picture behind the home screen, seen blurred around the two buttons.
    property Image backdrop: null
    property bool open: false
    property int current: 0
    // From 0, folded, to 1, open: the same movement as the small icons around
    // an app in the ring.
    property real spread: open ? 1 : 0
    Behavior on spread { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
    // What is highlighted, for the name by the bird. While the power button is
    // held, what holding it will do.
    readonly property string label: button.progress >= 0.25 ? "Log out"
            : settings.activeFocus ? "Settings"
            : list.activeFocus ? choices[current].name : "Power"

    // A little apart from the bird's circle, 20 degrees from straight above it
    // and from straight to the right: the two mirror each other.
    readonly property point powerAt: Qt.point(hub.x + 133, hub.y - 49)
    readonly property point settingsAt: Qt.point(hub.x + 49, hub.y - 133)
    readonly property real ringRadius: 34

    // Around the side of the power button that faces away from the bird, from
    // the top down. The angle is counted clockwise from straight above it.
    readonly property var choices: [
        { key: "logout", name: "Log out", icon: "images/power/logout.svg", angle: 45 },
        { key: "restart", name: "Restart", icon: "images/power/restart.svg", angle: 90 },
        { key: "shutdown", name: "Shut down", icon: "images/power/shutdown.svg", angle: 135 }
    ]

    signal chosen(string key)
    signal settingsWanted()
    // The keyboard is to go back to the icons.
    signal handedBack()

    function enterPower() {
        button.forceActiveFocus()
    }

    function enterSettings() {
        settings.forceActiveFocus()
    }

    function toggle() {
        open = !open
        current = 0
        // Under a resting pointer the button keeps its highlight, so that only
        // one thing has one.
        if (open && !button.pointedAt)
            pick(0)
        else
            button.forceActiveFocus()
    }

    function choose(key) {
        // The choice is about to go away, and must not take the keyboard with it.
        button.forceActiveFocus()
        open = false
        chosen(key)
    }

    function openSettings() {
        open = false
        settingsWanted()
    }

    // Goes to one of the choices.
    function pick(index) {
        current = index
        // qmllint disable missing-property
        choiceItems.itemAt(index).take()
        // qmllint enable missing-property
    }

    onActiveFocusChanged: {
        if (!activeFocus)
            open = false
    }

    // Nothing here lets a key through to the icons behind.
    Keys.onPressed: event => {
        const last = corner.choices.length - 1
        const onList = list.activeFocus
        switch (event.key) {
        case Qt.Key_Escape:
            if (open)
                toggle()
            else
                handedBack()
            break
        // Settings is up to the left of power, and the ring up to the right.
        case Qt.Key_Up:
            if (onList)
                pick(Math.max(0, current - 1))
            else if (settings.activeFocus)
                handedBack()
            else if (open)
                pick(0)
            else
                enterSettings()
            break
        case Qt.Key_Down:
            if (onList)
                pick(Math.min(last, current + 1))
            else if (settings.activeFocus)
                enterPower()
            else if (open)
                pick(last)
            else
                handedBack()
            break
        case Qt.Key_Left:
            if (onList)
                button.forceActiveFocus()
            else if (open)
                toggle()
            else
                handedBack()
            break
        case Qt.Key_Right:
            if (open && !onList)
                pick(1)
            else if (!open)
                handedBack()
            break
        // Tab goes from Settings to power, and on to the first icon.
        case Qt.Key_Tab:
            open = false
            if (settings.activeFocus)
                enterPower()
            else
                handedBack()
            break
        case Qt.Key_Backtab:
            open = false
            if (settings.activeFocus)
                handedBack()
            else
                enterSettings()
            break
        default: return
        }
        event.accepted = true
    }

    // A click beside the choices folds them.
    MouseArea {
        anchors.fill: parent
        enabled: corner.open
        onClicked: {
            corner.open = false
            corner.handedBack()
        }
    }

    Glass {
        objectName: "settingsGlass"
        picture: corner.backdrop
        center: corner.settingsAt
        radius: corner.ringRadius
        highlighted: settings.activeFocus
    }

    Glass {
        objectName: "powerGlass"
        picture: corner.backdrop
        center: corner.powerAt
        radius: corner.ringRadius
        highlighted: button.activeFocus && !button.closing
    }

    FocusScope {
        id: list

        Repeater {
            id: choiceItems

            model: corner.choices

            delegate: Glass {
                id: choice

                required property var modelData
                required property int index
                readonly property bool selected: holder.activeFocus
                // Which way it lies from the power button.
                readonly property real across: Math.sin(modelData.angle * Math.PI / 180)
                readonly property real up: Math.cos(modelData.angle * Math.PI / 180)

                objectName: "power-" + modelData.key
                visible: corner.spread > 0
                enabled: corner.open
                opacity: corner.spread
                scale: selected ? 1.18 : 1
                picture: corner.backdrop
                center: Qt.point(corner.powerAt.x + 80 * across, corner.powerAt.y - 80 * up)
                radius: 26
                highlighted: selected && !holder.closing

                function take() {
                    holder.forceActiveFocus()
                }

                // It comes out from behind the power button. Moved this way, the
                // glass is not worked out anew for every frame.
                transform: Translate {
                    x: corner.spread > 0 ? (1 - corner.spread) * (corner.powerAt.x - choice.center.x) : 0
                    y: corner.spread > 0 ? (1 - corner.spread) * (corner.powerAt.y - choice.center.y) : 0
                }

                Behavior on scale { NumberAnimation { duration: 90 } }

                HomeButton {
                    id: holder

                    anchors.centerIn: parent
                    // Its circle then closes along the rim of the glass.
                    width: 2 * choice.radius + 8
                    height: width
                    activeFocusOnTab: false
                    bare: true
                    escapeHolds: false
                    picture: choice.modelData.icon
                    pictureSize: Qt.size(26, 26)
                    // Not while they move: that is not the pointer moving.
                    onPointedAtChanged: {
                        if (pointedAt && corner.spread === 1)
                            corner.pick(choice.index)
                    }
                    // Also a finger, and a pointer that was already there.
                    onClosingChanged: {
                        if (closing)
                            corner.pick(choice.index)
                    }
                    onClicked: corner.choose(choice.modelData.key)
                }
            }
        }
    }

    HomeButton {
        id: button

        objectName: "powerButton"
        // Tab is taken care of above; Qt's own would go back and forth between
        // the two buttons.
        activeFocusOnTab: false
        x: corner.powerAt.x - width / 2
        y: corner.powerAt.y - height / 2
        // Its own circles then fall on the rim of the glass.
        width: 2 * corner.ringRadius + 8
        height: width
        bare: true
        picture: "images/power/shutdown.svg"
        pictureSize: Qt.size(32, 32)
        taps: true
        escapeHolds: false
        onPointedAtChanged: {
            if (pointedAt)
                forceActiveFocus()
        }
        onTapped: corner.toggle()
        onClicked: corner.choose("logout")
    }

    // The glass behind it is what is seen; this takes the press.
    Item {
        id: settings

        readonly property bool selected: activeFocus

        objectName: "app-Settings"
        x: corner.settingsAt.x - width / 2
        y: corner.settingsAt.y - height / 2
        width: 2 * corner.ringRadius
        height: width

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                    || event.key === Qt.Key_Space) {
                if (!event.isAutoRepeat)
                    corner.openSettings()
                event.accepted = true
            }
        }

        Image {
            anchors.centerIn: parent
            source: "images/gear.svg"
            sourceSize: Qt.size(34, 34)
        }
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onContainsMouseChanged: {
                if (containsMouse)
                    settings.forceActiveFocus()
            }
            onClicked: corner.openSettings()
        }
    }
}
