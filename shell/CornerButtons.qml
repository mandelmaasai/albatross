pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// The buttons that belong to the black half circle at the bottom of the home
// screen, in an arc over it: from left to right the volume, the AI button
// (Claude and ChatGPT, AssistantSheet.qml), Settings, the network, the battery
// and power. They cannot be moved. A press on power brings
// Lock, Sign out, Restart and Shut down (PowerMenu), as Esc held does. A press on
// the volume brings out a button that turns the sound off, and beside it plus and
// minus with a line between them. The picture of the AI button moves while it is
// pointed at or highlighted.
FocusScope {
    id: corner

    // The middle of the half circle, in the coordinates of the home screen.
    property point hub
    // The picture behind the home screen, seen blurred around the two buttons.
    property Image backdrop: null
    // What is highlighted, for the name by the bird.
    readonly property string label: volume.activeFocus ? volumeLabel
            : volumeList.activeFocus
              ? (volumeCurrent > 0 ? volumeChoices[volumeCurrent].name + " · " + Sound.level + "%"
                 : Sound.silent ? "Turn on sound" : "Turn off sound")
            : settings.activeFocus
            ? (!Jobs.updating ? "Settings"
               : "Updating" + (Updater.percent >= 0 ? " · " + Updater.percent + "%" : "…"))
            : network.activeFocus ? (Status.online ? "Connected" : "No network")
            : assistant.activeFocus ? "AI assistants"
            : battery.activeFocus ? (!Status.pluggedIn ? "Battery " + Status.charge + "%"
                                     : Status.battery ? "Plugged in " + Status.charge + "%"
                                                      : "Plugged in")
            : "Power"

    // Evenly spread a little apart from the half circle: six, 26 degrees apart,
    // 158 from its middle.
    readonly property point volumeAt: Qt.point(hub.x - 143, hub.y - 67)
    readonly property point assistantAt: Qt.point(hub.x - 99, hub.y - 123)
    readonly property point settingsAt: Qt.point(hub.x - 36, hub.y - 154)
    readonly property point networkAt: Qt.point(hub.x + 36, hub.y - 154)
    readonly property point batteryAt: Qt.point(hub.x + 99, hub.y - 123)
    readonly property point powerAt: Qt.point(hub.x + 143, hub.y - 67)
    readonly property real ringRadius: 29
    // The buttons are of dark glass with a white rim and white signs, as in the design:
    // the picture is seen through it, and the white is seen on every picture.
    readonly property color glassTint: "#6606283b"
    readonly property color glassRim: "#b3ffffff"

    // What the volume button brings out, and where, from the middle of it. Plus
    // and minus stand on the line, one at each end.
    property bool volumeOpen: false
    property int volumeCurrent: 1
    property real volumeSpread: volumeOpen ? 1 : 0
    Behavior on volumeSpread { NumberAnimation { duration: Theme.ms(220); easing.type: Easing.OutCubic } }
    readonly property var volumeChoices: [
        { key: "off", name: "", at: Qt.point(-130, -38) },
        { key: "louder", name: "Louder", at: Qt.point(-66, -116) },
        { key: "quieter", name: "Quieter", at: Qt.point(-66, 40) }
    ]
    readonly property string volumeLabel: Sound.level < 0 ? "No sound"
            : Sound.silent ? "Sound is off" : "Volume " + Sound.level + "%"

    signal powerWanted()
    signal settingsWanted()
    signal networkWanted()
    signal assistantsWanted()
    // The keyboard is to go back to the icons.
    signal handedBack()

    function enterPower() {
        button.forceActiveFocus()
    }

    function enterAssistants() {
        assistant.forceActiveFocus()
    }

    function enterVolume() {
        volume.forceActiveFocus()
    }

    function toggleVolume() {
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

    function openPower() {
        volumeOpen = false
        powerWanted()
    }

    function openSettings() {
        volumeOpen = false
        settingsWanted()
    }

    function openAssistants() {
        volumeOpen = false
        assistantsWanted()
    }

    function openNetwork() {
        volumeOpen = false
        networkWanted()
    }

    // One step along the arc from the button that is highlighted: 1 towards
    // power, -1 towards the volume. Past either end lie the icons of the ring.
    function walk(direction) {
        const arc = [volume, assistant, settings, network, battery, button]
        const next = arc[arc.findIndex(item => item.activeFocus) + direction]
        volumeOpen = false
        if (next)
            next.forceActiveFocus()
        else
            handedBack()
    }

    onActiveFocusChanged: {
        if (!activeFocus)
            volumeOpen = false
    }

    // Nothing here lets a key through to the icons behind.
    Keys.onPressed: event => {
        if (volumeOpen && (volume.activeFocus || volumeList.activeFocus) && volumeKey(event.key)) {
            event.accepted = true
            return
        }
        switch (event.key) {
        case Qt.Key_Escape:
            handedBack()
            break
        // The arc runs from the volume over to the right to power, and the ring
        // lies beyond both its ends.
        case Qt.Key_Up:
        case Qt.Key_Left:
            walk(-1)
            break
        case Qt.Key_Down:
        case Qt.Key_Right:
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

    // A click beside what the volume button brought out folds it.
    MouseArea {
        anchors.fill: parent
        enabled: corner.volumeOpen
        onClicked: {
            corner.volumeOpen = false
            corner.handedBack()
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
                tint: turnsOff && Sound.silent ? Theme.danger : corner.glassTint
                rim: corner.glassRim
                highlighted: selected

                function take() {
                    volumeRound.forceActiveFocus()
                }

                // They come out from behind the button.
                transform: Translate {
                    x: (corner.volumeSpread - 1) * volumeChoice.modelData.at.x
                    y: (corner.volumeSpread - 1) * volumeChoice.modelData.at.y
                }

                Behavior on scale { NumberAnimation { duration: Theme.ms(90) } }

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
                        source: volumeChoice.modelData.key === "louder" ? "images/plus-light.svg"
                                : volumeChoice.modelData.key === "quieter" ? "images/minus-light.svg"
                                : "images/muted-light.svg"
                        sourceSize: Qt.size(26 * Pixels.stage, 26 * Pixels.stage)
                        width: 26
                        height: 26
                    }
                }
            }
        }
    }

    // Red with a crossed out loudspeaker while the sound is off, so that it is
    // seen at once. Forest while plus, minus and the line are out.
    Glass {
        objectName: "volumeGlass"
        picture: corner.backdrop
        center: corner.volumeAt
        radius: corner.ringRadius
        tint: Sound.silent ? Theme.danger : corner.volumeOpen ? "#d9174f43" : corner.glassTint
        rim: corner.glassRim
        highlighted: volume.activeFocus
    }

    // The AI button's picture is a glass of its own, set in the same rim.
    Glass {
        objectName: "assistantsGlass"
        picture: corner.backdrop
        tint: corner.glassTint
        rim: corner.glassRim
        center: corner.assistantAt
        radius: corner.ringRadius
        highlighted: assistant.activeFocus
    }

    Glass {
        objectName: "settingsGlass"
        picture: corner.backdrop
        tint: corner.glassTint
        rim: corner.glassRim
        center: corner.settingsAt
        radius: corner.ringRadius
        highlighted: settings.activeFocus
    }

    Glass {
        objectName: "networkGlass"
        picture: corner.backdrop
        tint: corner.glassTint
        rim: corner.glassRim
        center: corner.networkAt
        radius: corner.ringRadius
        highlighted: network.activeFocus
    }

    Glass {
        objectName: "batteryGlass"
        picture: corner.backdrop
        tint: corner.glassTint
        rim: corner.glassRim
        center: corner.batteryAt
        radius: corner.ringRadius
        highlighted: battery.activeFocus
    }

    Glass {
        objectName: "powerGlass"
        picture: corner.backdrop
        tint: corner.glassTint
        rim: corner.glassRim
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
            source: Sound.level < 0 || Sound.silent ? "images/muted-light.svg" : "images/volume-light.svg"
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
            source: "images/light/gear.svg"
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
            source: "images/light/network/" + (!Status.online ? "none" : !Status.wireless ? "cable"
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
        onUsed: corner.openPower()

        Image {
            anchors.centerIn: parent
            source: "images/light/power/shutdown.svg"
            sourceSize: Qt.size(29 * Pixels.stage, 29 * Pixels.stage)
            width: 29
            height: 29
        }
    }

    // Claude and ChatGPT: a round glass of light that moves while it is pointed
    // at or highlighted, and stands still at its first picture otherwise, or with
    // Reduce motion. Inside the rim, which its glass draws.
    Round {
        id: assistant

        objectName: "assistantsButton"
        center: corner.assistantAt
        onUsed: corner.openAssistants()

        AnimatedImage {
            objectName: "assistantsOrb"
            anchors.fill: parent
            anchors.margins: 2
            source: "images/assistants/orb.gif"
            // Not all its pictures kept in memory: it is small, and seldom moves.
            cache: false
            playing: (assistant.pointedAt || assistant.activeFocus) && !Theme.still
            onPlayingChanged: {
                if (!playing)
                    currentFrame = 0
            }
            smooth: true
        }
        // The rim again, over the picture's own edge.
        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "transparent"
            border.color: assistant.activeFocus ? Theme.focus : Theme.glass(corner.glassRim)
            border.width: assistant.activeFocus ? 4 : 2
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
            source: "images/light/power/plug.svg"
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
                    border.color: Theme.onDark
                    border.width: 2

                    Rectangle {
                        x: 4
                        y: 4
                        width: Math.max(1, (parent.width - 8) * Status.charge / 100)
                        height: parent.height - 8
                        radius: 1
                        color: Status.charge <= 15 ? Theme.danger : Theme.onDark
                    }
                }
                Rectangle {
                    x: 30
                    anchors.verticalCenter: parent.verticalCenter
                    width: 3
                    height: 7
                    radius: 1
                    color: Theme.onDark
                }
            }
            Text {
                objectName: "charge"
                anchors.horizontalCenter: parent.horizontalCenter
                text: Status.charge + "%"
                color: Theme.onDark
                font.pixelSize: 14
                font.bold: true
            }
        }
    }
}
