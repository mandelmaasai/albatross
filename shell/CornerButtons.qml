pragma ComponentBehavior: Bound

import QtQuick

// The two buttons that belong to the bird in the lower left corner of the home
// screen: Settings above it, and power to the right of it. They cannot be moved.
// A short press on power unfolds what can be done around it; holding it logs
// out, as holding the albatross closes an app.
FocusScope {
    id: corner

    // The middle of the circle around the bird, in the coordinates of the home
    // screen.
    property point hub
    // The picture behind the home screen, seen blurred around the two buttons.
    property Image backdrop: null
    property bool open: false
    property int current: 0
    // What is highlighted, for the name by the bird. While the power button is
    // held, what holding it will do.
    readonly property string label: button.progress >= 0.25 ? "Log out"
            : settings.activeFocus ? "Settings"
            : list.activeFocus ? choices[current].name : "Power"

    // Straight to the right of the bird's circle and straight above it, so that
    // the two mirror each other. Their circles just meet it.
    readonly property point powerAt: Qt.point(hub.x + 129, hub.y)
    readonly property point settingsAt: Qt.point(hub.x, hub.y - 129)
    readonly property real ringRadius: 42

    // Clockwise around the power button, from straight above it.
    readonly property var choices: [
        { key: "logout", name: "Log out", icon: "images/power/logout.svg", angle: 0 },
        { key: "restart", name: "Restart", icon: "images/power/restart.svg", angle: 45 },
        { key: "shutdown", name: "Shut down", icon: "images/power/shutdown.svg", angle: 90 }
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
            list.forceActiveFocus()
        else
            button.forceActiveFocus()
    }

    function choose(key) {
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
        list.forceActiveFocus()
    }

    onActiveFocusChanged: {
        if (!activeFocus)
            open = false
    }

    // Nothing here lets a key through to the icons behind.
    Keys.onPressed: event => {
        const last = choices.length - 1
        const onList = list.activeFocus
        switch (event.key) {
        case Qt.Key_Escape:
            if (open)
                toggle()
            else
                handedBack()
            break
        case Qt.Key_Up:
            if (onList && current === 0)
                button.forceActiveFocus()
            else if (onList)
                pick(current - 1)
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
            break
        case Qt.Key_Left:
            if (onList && current === 0)
                button.forceActiveFocus()
            else if (onList)
                pick(current - 1)
            else if (open)
                toggle()
            else
                handedBack()
            break
        case Qt.Key_Right:
            if (onList)
                pick(Math.min(last, current + 1))
            else if (open)
                pick(last)
            else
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
    }

    Glass {
        objectName: "powerGlass"
        picture: corner.backdrop
        center: corner.powerAt
        radius: corner.ringRadius
    }

    Item {
        id: list

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                    || event.key === Qt.Key_Space) {
                if (!event.isAutoRepeat)
                    corner.choose(corner.choices[corner.current].key)
                event.accepted = true
            }
        }

        Repeater {
            model: corner.choices

            delegate: Rectangle {
                id: choice

                required property var modelData
                required property int index
                readonly property bool selected: corner.current === index && list.activeFocus
                // Which way it lies from the power button.
                readonly property real across: Math.sin(modelData.angle * Math.PI / 180)
                readonly property real up: Math.cos(modelData.angle * Math.PI / 180)

                objectName: "power-" + modelData.key
                visible: corner.open
                x: corner.powerAt.x + 80 * across - width / 2
                y: corner.powerAt.y - 80 * up - height / 2
                width: 54
                height: width
                radius: width / 2
                color: selected ? "#e65c74ad" : "#e6445a8c"
                border.color: selected ? "#8fc4ff" : "#80ffffff"
                border.width: selected ? 4 : 1

                Image {
                    anchors.centerIn: parent
                    source: choice.modelData.icon
                    sourceSize: Qt.size(28, 28)
                }
                // Outside the circle, further from the button.
                Text {
                    x: choice.across < 0.1 ? (parent.width - width) / 2
                       : parent.width / 2 + 33 * choice.across
                    y: (parent.height - height) / 2 - 38 * choice.up
                    text: choice.modelData.name
                    color: "white"
                    font.pixelSize: 15
                    style: Text.Outline
                    styleColor: "#90101828"
                }
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onPositionChanged: corner.pick(choice.index)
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
        pictureSize: Qt.size(36, 36)
        taps: true
        escapeHolds: false
        onPointedAtChanged: {
            if (pointedAt)
                forceActiveFocus()
        }
        onTapped: corner.toggle()
        onClicked: corner.choose("logout")
    }

    Rectangle {
        id: settings

        readonly property bool selected: activeFocus

        objectName: "app-Settings"
        x: corner.settingsAt.x - width / 2
        y: corner.settingsAt.y - height / 2
        width: 2 * corner.ringRadius
        height: width
        radius: width / 2
        color: "transparent"
        border.color: "#8fc4ff"
        border.width: selected ? 4 : 0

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
            source: "images/sliders.svg"
            sourceSize: Qt.size(36, 36)
        }
        MouseArea {
            id: pointer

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
