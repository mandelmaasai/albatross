pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// The buttons that belong to the black half circle at the bottom of the home
// screen, in an arc over it: from left to right the volume, Settings, the
// network, the battery and power. They cannot be moved. What can be done with
// power peeks out from behind its button; a press on it brings them out. Each of
// those has to be held, as the albatross is to close an app. A press on the volume
// brings out a button that turns the sound off, and beside it plus and minus with
// a line between them.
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
    // What is highlighted, for the name by the bird.
    readonly property string label: volume.activeFocus ? volumeLabel
            : volumeList.activeFocus
              ? (volumeCurrent > 0 ? volumeChoices[volumeCurrent].name + " · " + Sound.level + "%"
                 : Sound.silent ? "Turn on sound" : "Turn off sound")
            : settings.activeFocus
            ? (!Jobs.updating ? "Settings"
               : "Updating" + (Updater.percent >= 0 ? " · " + Updater.percent + "%" : "…"))
            : network.activeFocus ? (Status.online ? "Connected" : "No network")
            : battery.activeFocus ? (!Status.pluggedIn ? "Battery " + Status.charge + "%"
                                     : Status.battery ? "Plugged in " + Status.charge + "%"
                                                      : "Plugged in")
            : list.activeFocus ? choices[current].name : "Power"

    // With the button for the keyboard on the screen among them (SearchBox), just
    // right of straight above the half circle, the others move aside for it.
    property bool keyboardShown: false
    readonly property point keyboardAt: Qt.point(hub.x + 34, hub.y - 154)
    property real aside: keyboardShown ? 1 : 0
    Behavior on aside { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }

    // Evenly spread a little apart from the half circle, with the network
    // straight above its middle.
    function between(x, y, asideX, asideY) {
        return Qt.point(hub.x + x + (asideX - x) * aside, hub.y + y + (asideY - y) * aside)
    }
    readonly property point volumeAt: between(-132, -76, -140, -73)
    readonly property point settingsAt: between(-76, -132, -96, -125)
    readonly property point networkAt: between(0, -152, -34, -154)
    readonly property point batteryAt: between(76, -132, 96, -125)
    readonly property point powerAt: between(132, -76, 140, -73)
    readonly property real ringRadius: 29
    // While they wait behind the power button the choices are smaller, without
    // their symbols, and this far from its middle, so that only a rim of each
    // sticks out: enough to see that there is something behind.
    readonly property real peek: 25
    readonly property real waitingScale: 0.7
    // Brought out, they are on a circle around the power button, this far out.
    readonly property real orbit: 65

    // From the top down. "turn" is where on that circle, in degrees from
    // straight out from the half circle: a little further down than even to both
    // sides, so that the first keeps clear of the battery.
    readonly property var choices: [
        { key: "logout", name: "Log out", icon: "images/power/logout.svg", turn: -56 },
        { key: "restart", name: "Restart", icon: "images/power/restart.svg", turn: 8 },
        { key: "shutdown", name: "Shut down", icon: "images/power/shutdown.svg", turn: 72 }
    ]

    // The place this far from the power button, in the direction of a choice.
    function fromPower(far, turn) {
        const angle = Math.atan2(powerAt.x - hub.x, hub.y - powerAt.y) + turn * Math.PI / 180
        return Qt.point(powerAt.x + far * Math.sin(angle), powerAt.y - far * Math.cos(angle))
    }

    // What the volume button brings out, and where, from the middle of it. Plus
    // and minus stand on the line, one at each end.
    property bool volumeOpen: false
    property int volumeCurrent: 1
    property real volumeSpread: volumeOpen ? 1 : 0
    Behavior on volumeSpread { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
    readonly property var volumeChoices: [
        { key: "off", name: "", at: Qt.point(-130, -38) },
        { key: "louder", name: "Louder", at: Qt.point(-66, -116) },
        { key: "quieter", name: "Quieter", at: Qt.point(-66, 40) }
    ]
    readonly property string volumeLabel: Sound.level < 0 ? "No sound"
            : Sound.silent ? "Sound is off" : "Volume " + Sound.level + "%"

    signal chosen(string key)
    signal settingsWanted()
    signal networkWanted()
    // The keyboard is to go back to the icons.
    signal handedBack()

    function enterPower() {
        button.forceActiveFocus()
    }

    function enterVolume() {
        volume.forceActiveFocus()
    }

    function toggleVolume() {
        open = false
        volumeOpen = !volumeOpen
        if (volumeOpen)
            Sound.look()
        if (volumeOpen && !volume.pointedAt)
            takeVolume(1)
        else
            volume.forceActiveFocus()
    }

    // Goes to one of those that the volume button has brought out.
    function takeVolume(index) {
        volumeCurrent = index
        // qmllint disable missing-property
        volumeItems.itemAt(index).take()
        // qmllint enable missing-property
    }

    function useVolume(key) {
        if (key === "off")
            Sound.toggle()
        else if (key === "louder")
            Sound.louder()
        else
            Sound.quieter()
    }

    // The keys while those are out: up and down are plus and minus, and the one
    // that turns the sound off is furthest to the left. False if the key is not
    // for them.
    function volumeKey(key) {
        const at = volumeList.activeFocus ? volumeCurrent : -1
        switch (key) {
        case Qt.Key_Up: takeVolume(1); return true
        case Qt.Key_Down: takeVolume(2); return true
        case Qt.Key_Left: takeVolume(at < 0 ? 1 : 0); return true
        case Qt.Key_Right:
            if (at < 0)
                return false
            if (at === 0)
                takeVolume(1)
            else
                volume.forceActiveFocus()
            return true
        case Qt.Key_Tab:
            if (at < 2) {
                takeVolume(at + 1)
                return true
            }
            // On along the arc.
            volume.forceActiveFocus()
            return false
        case Qt.Key_Backtab:
            if (at < 0)
                return false
            if (at > 0)
                takeVolume(at - 1)
            else
                volume.forceActiveFocus()
            return true
        case Qt.Key_Escape: toggleVolume(); return true
        }
        return false
    }

    function toggle() {
        volumeOpen = false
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
    // power, -1 towards the volume. Past either end lie the icons of the ring.
    function walk(direction) {
        const arc = [volume, settings, network, battery, button]
        const next = arc[arc.findIndex(item => item.activeFocus) + direction]
        open = false
        volumeOpen = false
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
        if (!activeFocus) {
            open = false
            volumeOpen = false
        }
    }

    // Nothing here lets a key through to the icons behind.
    Keys.onPressed: event => {
        const last = corner.choices.length - 1
        const onList = list.activeFocus
        if (volumeOpen && (volume.activeFocus || volumeList.activeFocus) && volumeKey(event.key)) {
            event.accepted = true
            return
        }
        switch (event.key) {
        case Qt.Key_Escape:
            if (open)
                toggle()
            else
                handedBack()
            break
        // The arc runs from the volume over to the right to power, and the ring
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
        enabled: corner.open || corner.volumeOpen
        onClicked: {
            corner.open = false
            corner.volumeOpen = false
            corner.handedBack()
        }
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
                enabled: corner.open
                scale: selected ? 1.18 : corner.waitingScale + (1 - corner.waitingScale) * corner.spread
                picture: corner.backdrop
                center: corner.fromPower(corner.orbit, modelData.turn)
                radius: 23
                highlighted: selected && !holder.closing

                function take() {
                    holder.forceActiveFocus()
                }

                readonly property point waiting: corner.fromPower(corner.peek, modelData.turn)

                // It comes out from behind the power button. Moved this way, the
                // glass is not worked out anew for every frame.
                transform: Translate {
                    x: (1 - corner.spread) * (choice.waiting.x - choice.center.x)
                    y: (1 - corner.spread) * (choice.waiting.y - choice.center.y)
                }

                Behavior on scale { NumberAnimation { duration: 90 } }

                HomeButton {
                    id: holder

                    objectName: "hold-" + choice.modelData.key
                    // The symbol comes as the choice comes out.
                    opacity: corner.spread
                    anchors.centerIn: parent
                    // Its circle then closes along the rim of the glass.
                    width: 2 * choice.radius + 8
                    height: width
                    activeFocusOnTab: false
                    bare: true
                    escapeHolds: false
                    spaceHolds: false
                    picture: choice.modelData.icon
                    pictureSize: Qt.size(23, 23)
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

    FocusScope {
        id: volumeList

        // Between plus and minus, whose edges it does not reach.
        VolumeTrack {
            objectName: "volumeSlider"
            upright: true
            x: corner.volumeAt.x - 66 - width / 2
            y: corner.volumeAt.y - 116 + 36
            height: 156 - 72
            visible: corner.volumeSpread > 0
            opacity: corner.volumeSpread * (enabled ? 1 : 0.4)
            enabled: corner.volumeOpen && Sound.level >= 0
        }

        Repeater {
            id: volumeItems

            model: corner.volumeChoices

            delegate: Glass {
                id: volumeChoice

                required property var modelData
                required property int index
                readonly property bool turnsOff: modelData.key === "off"
                readonly property bool selected: volumeRound.activeFocus

                objectName: "volume-" + modelData.key
                enabled: corner.volumeOpen
                visible: corner.volumeSpread > 0
                opacity: corner.volumeSpread
                scale: selected ? 1.12 : 0.6 + 0.4 * corner.volumeSpread
                picture: corner.backdrop
                center: Qt.point(corner.volumeAt.x + modelData.at.x,
                                 corner.volumeAt.y + modelData.at.y)
                radius: 24
                tint: turnsOff && Sound.silent ? Theme.danger : "#d9f5f5f4"
                highlighted: selected

                function take() {
                    volumeRound.forceActiveFocus()
                }

                // They come out from behind the button, as those of the power
                // button do.
                transform: Translate {
                    x: (corner.volumeSpread - 1) * volumeChoice.modelData.at.x
                    y: (corner.volumeSpread - 1) * volumeChoice.modelData.at.y
                }

                Behavior on scale { NumberAnimation { duration: 90 } }

                Round {
                    id: volumeRound

                    center: Qt.point(volumeChoice.radius, volumeChoice.radius)
                    size: volumeChoice.radius
                    settled: corner.volumeSpread === 1
                    // Held, Enter goes on.
                    repeats: !volumeChoice.turnsOff
                    onActiveFocusChanged: {
                        if (activeFocus)
                            corner.volumeCurrent = volumeChoice.index
                    }
                    onUsed: corner.useVolume(volumeChoice.modelData.key)

                    Image {
                        anchors.centerIn: parent
                        source: volumeChoice.modelData.key === "louder" ? "images/plus.svg"
                                : volumeChoice.modelData.key === "quieter" ? "images/minus.svg"
                                : Sound.silent ? "images/muted-light.svg" : "images/muted.svg"
                        sourceSize: Qt.size(26 * Pixels.stage, 26 * Pixels.stage)
                        width: 26
                        height: 26
                    }
                }
            }
        }
    }

    // Red with a crossed out loudspeaker while the sound is off, so that it is
    // seen at once.
    Glass {
        objectName: "volumeGlass"
        picture: corner.backdrop
        center: corner.volumeAt
        radius: corner.ringRadius
        tint: Sound.silent ? Theme.danger : "#d9f5f5f4"
        highlighted: volume.activeFocus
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
        highlighted: button.activeFocus
    }

    // The glass behind each of these is what is seen; they take the press.
    component Round: Item {
        id: round

        property point center
        readonly property bool selected: activeFocus
        readonly property alias pointedAt: area.containsMouse
        // How far outside itself it also takes a press.
        property real reach: 0
        property real size: corner.ringRadius
        // Not while it moves: that is not the pointer moving.
        property bool settled: true
        // Used again and again while Enter is held.
        property bool repeats: false

        signal used()

        x: center.x - width / 2
        y: center.y - height / 2
        width: 2 * size
        height: width

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                if (!event.isAutoRepeat || round.repeats)
                    round.used()
                event.accepted = true
            }
        }

        MouseArea {
            id: area

            anchors.fill: parent
            anchors.margins: -round.reach
            hoverEnabled: true
            onContainsMouseChanged: {
                if (containsMouse && round.settled)
                    round.forceActiveFocus()
            }
            onClicked: {
                round.forceActiveFocus()
                round.used()
            }
        }
    }

    Round {
        id: volume

        objectName: "volumeButton"
        center: corner.volumeAt
        onUsed: corner.toggleVolume()

        Image {
            objectName: "volumeIcon"
            anchors.centerIn: parent
            source: Sound.level < 0 ? "images/muted.svg"
                    : Sound.silent ? "images/muted-light.svg" : "images/volume.svg"
            sourceSize: Qt.size(31 * Pixels.stage, 31 * Pixels.stage)
            width: 31
            height: 31
            fillMode: Image.PreserveAspectFit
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
            sourceSize: Qt.size(31 * Pixels.stage, 31 * Pixels.stage)
            width: 31
            height: 31
            fillMode: Image.PreserveAspectFit
        }

        // Updates are found under Settings.
        Loader {
            anchors.centerIn: parent
            width: parent.width + 14
            height: parent.height + 14
            active: Jobs.updating

            sourceComponent: ProgressCircle {
                objectName: "progress-Settings"
                percent: Updater.percent
                moving: corner.visible && Window.visibility !== Window.Minimized
            }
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
            sourceSize: Qt.size(31 * Pixels.stage, 31 * Pixels.stage)
            width: 31
            height: 31
            fillMode: Image.PreserveAspectFit
        }
    }

    Round {
        id: button

        objectName: "powerButton"
        center: corner.powerAt
        // What sticks out from behind it belongs to it.
        reach: corner.open ? 0 : corner.peek - 14
        onUsed: corner.toggle()

        Image {
            anchors.centerIn: parent
            source: "images/power/shutdown.svg"
            sourceSize: Qt.size(29 * Pixels.stage, 29 * Pixels.stage)
            width: 29
            height: 29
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
            sourceSize: Qt.size(31 * Pixels.stage, 31 * Pixels.stage)
            width: 31
            height: 31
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
