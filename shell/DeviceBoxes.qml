pragma ComponentBehavior: Bound

import QtQuick
import "keyboards.js" as Layouts

// The devices in Settings, Devices, as four large boxes, two and two: Mouse,
// Keyboard, Game controller and Screen. Each shows how it is set, so that it is
// seen without opening it, as the keyboard's language with its flag. Pressing one
// opens a window with its settings (DeviceSheet.qml). The game controller is
// greyed while none is connected, but can still be opened, to pair one. Left and
// Right go along a row, Up and Down between the rows and out of the boxes.
Grid {
    id: grid

    // Where Up and Down lead out of the boxes, and the page they lie in.
    property Item page: null

    // A box was pressed: "mouse", "keyboard", "gamepad" or "screen".
    signal chosen(string device)

    // What does not change, so that the boxes are not made anew (and the
    // highlight lost) when a setting does.
    readonly property var devices: [
        { key: "mouse", title: "Mouse", picture: "images/settings/mouse.svg" },
        { key: "keyboard", title: "Keyboard", picture: "images/settings/keyboard.svg" },
        { key: "gamepad", title: "Game controller", picture: "images/settings/controls.svg" },
        { key: "screen", title: "Screen", picture: "images/settings/screen.svg" }
    ]

    readonly property var layout: Layouts.find(Prefs.keyboard || Keyboards.computer)

    // How it is set, in a few words.
    function stateOf(key) {
        if (key === "mouse")
            return Prefs.classicScroll ? "Scrolls the other way" : "Scrolls the usual way"
        if (key === "keyboard")
            return layout.flag + "  " + layout.name
        if (key === "gamepad")
            return Gamepad.connected.length === 0 ? "None connected"
                 : Gamepad.connected.length === 1 ? Gamepad.connected[0].name
                 : Gamepad.connected.length + " connected"
        return Prefs.screenSleep === 0 ? "Never turns off"
             : Prefs.screenSleep === 1 ? "Turns off after 1 minute"
             : "Turns off after " + Prefs.screenSleep + " minutes"
    }

    // A line more under it, where there is something to add.
    function moreOf(key) {
        if (key === "keyboard")
            return Prefs.screenKeyboard ? "Also on the screen" : ""
        if (key === "screen")
            return Prefs.screenSleep === 0 ? "" : "Then it is locked"
        return ""
    }

    function focusDevice(key) {
        const at = devices.findIndex(entry => entry.key === key)
        boxes.itemAt(Math.max(0, at)).forceActiveFocus()
    }

    // Out of the boxes, to the choice before or after them on the page.
    function leave(forward) {
        const from = boxes.itemAt(forward ? boxes.count - 1 : 0)
        const next = from.nextItemInFocusChain(forward)
        for (let item = next; item; item = item.parent) {
            if (item === grid.page) {
                next.forceActiveFocus()
                return
            }
        }
    }

    columns: 2
    spacing: 12

    Repeater {
        id: boxes

        model: grid.devices

        delegate: Rectangle {
            id: box

            required property var modelData
            required property int index
            // Found by the search on the home screen (SettingsView's titled()).
            readonly property string title: modelData.title
            readonly property bool off: modelData.key === "gamepad" && Gamepad.connected.length === 0
            readonly property string more: grid.moreOf(modelData.key)

            function go(step) {
                const next = boxes.itemAt(index + step)
                if (next)
                    next.forceActiveFocus()
                else
                    grid.leave(step > 0)
            }

            objectName: "device-" + modelData.key
            width: (grid.width - grid.spacing) / 2
            height: 132
            radius: 14
            color: box.off ? Theme.page : area.containsMouse ? Theme.hover : Theme.panel
            border.color: box.activeFocus ? Theme.focus : Theme.line
            border.width: box.activeFocus ? 4 : 2
            activeFocusOnTab: true

            Keys.onLeftPressed: event => {
                if (index % 2 === 1)
                    go(-1)
                else
                    event.accepted = false
            }
            Keys.onRightPressed: if (index % 2 === 0) go(1)
            Keys.onUpPressed: go(index >= 2 ? -2 : -boxes.count)
            Keys.onDownPressed: go(index + 2 < boxes.count ? 2 : boxes.count)
            Keys.onPressed: event => {
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                        || event.key === Qt.Key_Space) {
                    if (!event.isAutoRepeat)
                        grid.chosen(box.modelData.key)
                    event.accepted = true
                }
            }

            Item {
                anchors.fill: parent
                opacity: box.off ? 0.5 : 1

                Image {
                    x: 16
                    y: 16
                    width: 40
                    height: 40
                    source: box.modelData.picture
                    sourceSize: Qt.size(80, 80)
                }
                Text {
                    x: 68
                    y: 24
                    width: parent.width - x - 16
                    elide: Text.ElideRight
                    text: box.modelData.title
                    color: Theme.text
                    font.pixelSize: 19
                    font.bold: true
                }
                // How it is set, the most seen.
                Column {
                    x: 16
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 14
                    width: parent.width - 32
                    spacing: 2

                    Text {
                        objectName: "deviceState-" + box.modelData.key
                        width: parent.width
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: grid.stateOf(box.modelData.key)
                        color: box.off ? Theme.muted : Theme.accent
                        font.pixelSize: 17
                        font.weight: Font.Medium
                    }
                    Text {
                        visible: box.more !== ""
                        width: parent.width
                        elide: Text.ElideRight
                        text: box.more
                        color: Theme.muted
                        font.pixelSize: 14
                    }
                }
            }
            MouseArea {
                id: area

                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    box.forceActiveFocus()
                    grid.chosen(box.modelData.key)
                }
            }
        }
    }
}
