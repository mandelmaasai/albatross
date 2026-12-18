pragma ComponentBehavior: Bound

import QtQuick

// The buttons that belong to the black half circle at the lower left of the home
// screen, in an arc over it: from left to right Settings, the network, the
// battery and power. They cannot be moved. A short press on power unfolds what can be done around it. Each of those has
// to be held, as the albatross does to close an app, and so does the power
// button itself to log out at once.
FocusScope {
    id: corner

    // The middle of the half circle, in the coordinates of the home screen.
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
            : network.activeFocus ? (Status.online ? "Connected" : "No network")
            : battery.activeFocus ? (!Status.pluggedIn ? "Battery " + Status.charge + "%"
                                     : Status.battery ? "Plugged in " + Status.charge + "%"
                                                      : "Plugged in")
            : list.activeFocus ? choices[current].name : "Power"

    // With the button for the keyboard on the screen straight above the middle
    // of the half circle (SearchBox), the others move aside for it.
    property bool keyboardShown: false
    readonly property point keyboardAt: Qt.point(hub.x, hub.y - 166)
    property real aside: keyboardShown ? 1 : 0
    Behavior on aside { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }

    // Evenly spread a little apart from the half circle, two to each side of
    // straight above its middle.
    function between(x, y, asideX, asideY) {
        return Qt.point(hub.x + x + (asideX - x) * aside, hub.y + y + (asideY - y) * aside)
    }
    readonly property point settingsAt: between(-134, -98, -147, -78)
    readonly property point networkAt: between(-51, -158, -85, -142)
    readonly property point batteryAt: between(51, -158, 85, -142)
    readonly property point powerAt: between(134, -98, 147, -78)
    readonly property real ringRadius: 32

    // Further out than the other buttons, from the top down, counted from the
    // middle of the half circle.
    readonly property var choices: [
        { key: "logout", name: "Log out", icon: "images/power/logout.svg", x: 130, y: -198 },
        { key: "restart", name: "Restart", icon: "images/power/restart.svg", x: 180, y: -142 },
        { key: "shutdown", name: "Shut down", icon: "images/power/shutdown.svg", x: 200, y: -76 }
    ]

    signal chosen(string key)
    signal settingsWanted()
    signal networkWanted()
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

    function openNetwork() {
        open = false
        networkWanted()
    }

    // One step along the arc from the button that is highlighted: 1 towards
    // power, -1 towards Settings. Past either end lie the icons of the ring.
    function walk(direction) {
        const arc = [settings, network, battery, button]
        const next = arc[arc.findIndex(item => item.activeFocus) + direction]
        open = false
        if (next)
            next.forceActiveFocus()
        else
            handedBack()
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
        // The arc runs from Settings down to the right to power, and the ring
        // lies beyond both its ends.
        case Qt.Key_Up:
            if (onList)
                pick(Math.max(0, current - 1))
            else if (open)
                pick(0)
            else
                walk(-1)
            break
        case Qt.Key_Down:
            if (onList)
                pick(Math.min(last, current + 1))
            else if (open)
                pick(last)
            else
                walk(1)
            break
        case Qt.Key_Left:
            if (onList)
                button.forceActiveFocus()
            else if (open)
                toggle()
            else
                walk(-1)
            break
        case Qt.Key_Right:
            if (open && !onList)
                pick(1)
            else if (!open)
                walk(1)
            break
        case Qt.Key_Tab:
            walk(1)
            break
        case Qt.Key_Backtab:
            walk(-1)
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
        objectName: "networkGlass"
        picture: corner.backdrop
        center: corner.networkAt
        radius: corner.ringRadius
        highlighted: network.activeFocus
    }

    Glass {
        objectName: "batteryGlass"
        picture: corner.backdrop
        center: corner.batteryAt
        radius: corner.ringRadius
        highlighted: battery.activeFocus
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
                objectName: "power-" + modelData.key
                visible: corner.spread > 0
                enabled: corner.open
                opacity: corner.spread
                scale: selected ? 1.18 : 1
                picture: corner.backdrop
                center: Qt.point(corner.hub.x + modelData.x, corner.hub.y + modelData.y)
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
                    spaceHolds: false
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
        spaceHolds: false
        onPointedAtChanged: {
            if (pointedAt)
                forceActiveFocus()
        }
        onTapped: corner.toggle()
        onClicked: corner.choose("logout")
    }

    // The glass behind each of these is what is seen; they take the press.
    component Round: Item {
        id: round

        property point center
        readonly property bool selected: activeFocus

        signal used()

        x: center.x - width / 2
        y: center.y - height / 2
        width: 2 * corner.ringRadius
        height: width

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                if (!event.isAutoRepeat)
                    round.used()
                event.accepted = true
            }
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onContainsMouseChanged: {
                if (containsMouse)
                    round.forceActiveFocus()
            }
            onClicked: {
                round.forceActiveFocus()
                round.used()
            }
        }
    }

    Round {
        id: settings

        objectName: "app-Settings"
        center: corner.settingsAt
        onUsed: corner.openSettings()

        Image {
            anchors.centerIn: parent
            source: "images/gear.svg"
            sourceSize: Qt.size(34 * Pixels.stage, 34 * Pixels.stage)
            width: 34
            height: 34
            fillMode: Image.PreserveAspectFit
        }
    }

    Round {
        id: network

        objectName: "network"
        center: corner.networkAt
        onUsed: corner.openNetwork()

        Image {
            objectName: "networkIcon"
            anchors.centerIn: parent
            source: "images/network/" + (!Status.online ? "none" : !Status.wireless ? "cable"
                                         : "wifi-" + Status.strength) + ".svg"
            sourceSize: Qt.size(34 * Pixels.stage, 34 * Pixels.stage)
            width: 34
            height: 34
            fillMode: Image.PreserveAspectFit
        }
    }

    // Only shows how things are; there is nothing to open.
    Round {
        id: battery

        objectName: "battery"
        center: corner.batteryAt

        Image {
            objectName: "plugIcon"
            anchors.centerIn: parent
            visible: Status.pluggedIn
            source: "images/power/plug.svg"
            sourceSize: Qt.size(34 * Pixels.stage, 34 * Pixels.stage)
            width: 34
            height: 34
            fillMode: Image.PreserveAspectFit
        }

        // Without the cord, how much is left.
        Column {
            anchors.centerIn: parent
            visible: !Status.pluggedIn
            spacing: 2

            Item {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 33
                height: 17

                Rectangle {
                    width: 30
                    height: parent.height
                    radius: 4
                    color: "transparent"
                    border.color: Theme.button
                    border.width: 2

                    Rectangle {
                        x: 4
                        y: 4
                        width: Math.max(1, (parent.width - 8) * Status.charge / 100)
                        height: parent.height - 8
                        radius: 1
                        color: Status.charge <= 15 ? Theme.danger : Theme.button
                    }
                }
                Rectangle {
                    x: 30
                    anchors.verticalCenter: parent.verticalCenter
                    width: 3
                    height: 7
                    radius: 1
                    color: Theme.button
                }
            }
            Text {
                objectName: "charge"
                anchors.horizontalCenter: parent.horizontalCenter
                text: Status.charge + "%"
                color: Theme.text
                font.pixelSize: 14
                font.bold: true
            }
        }
    }
}
