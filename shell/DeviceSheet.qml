pragma ComponentBehavior: Bound

import QtQuick
import "keyboards.js" as Layouts

// The window of a device in Settings, Devices (DeviceBoxes.qml), with its settings:
// which way the mouse scrolls; the keyboard on the screen and the keyboard's
// language; which game controller is connected and what its buttons do; and after
// how long the screen turns off, which locks the computer. Up and Down, Left and
// Right go between the choices; Esc or Done closes it.
Sheet {
    id: sheet

    // "mouse", "keyboard", "gamepad" or "screen".
    property string device: ""

    // Pair one under Bluetooth was pressed.
    signal pairAsked()
    // The window was closed, however that happened.
    signal closed()

    function begin(which) {
        device = which
        visible = true
        Qt.callLater(() => sheet.move(sheet, true))
    }

    function close() {
        visible = false
        closed()
    }

    function inside(item) {
        for (let up = item; up; up = up.parent) {
            if (up === sheet)
                return true
        }
        return false
    }

    // To the next choice in the window, or the one before; past the last to the
    // first, and before the first to Done.
    function move(from, forward) {
        let next = from.nextItemInFocusChain(forward)
        while (next && next !== sheet && inside(next) && !next.visible)
            next = next.nextItemInFocusChain(forward)
        if (next && next !== sheet && next !== from && inside(next))
            next.forceActiveFocus()
        else if (forward && from !== sheet)
            sheet.move(sheet, true)
        else
            done.forceActiveFocus()
    }

    objectName: "deviceSheet"
    panelWidth: 600
    panelHeight: Math.max(240, words.implicitHeight + 64 + 24 + 20 + 56)
    title: ({ mouse: "Mouse", keyboard: "Keyboard", gamepad: "Game controller",
              screen: "Screen" })[device] ?? ""
    onDismissed: close()

    ScreenSleep {
        id: probe
    }

    Column {
        id: words

        width: parent.width
        spacing: 12

        Keys.onPressed: event => {
            const forward = event.key === Qt.Key_Down || event.key === Qt.Key_Right
            if (!forward && event.key !== Qt.Key_Up && event.key !== Qt.Key_Left)
                return
            sheet.move(sheet.Window.activeFocusItem, forward)
            event.accepted = true
        }

        // The mouse.
        Toggle {
            objectName: "toggle-reverseScroll"
            visible: sheet.device === "mouse"
            width: parent.width
            text: "Scroll the other way"
            checked: Prefs.classicScroll
            onToggled: Prefs.classicScroll = !Prefs.classicScroll
        }
        Text {
            visible: sheet.device === "mouse"
            width: parent.width
            wrapMode: Text.Wrap
            text: "Turn this on if the page moves the wrong way when you scroll. It goes "
                  + "for every program, and for a touchpad too."
                  + (Scrolling.available ? "" : " This works in the installed Albatross.")
            color: Theme.muted
            font.pixelSize: 15
        }

        // The keyboard: first the touch keyboard, then, apart from it, the language.
        TouchKeyboardToggle {
            objectName: "toggle-screenKeyboard"
            visible: sheet.device === "keyboard"
            width: parent.width
            checked: Prefs.screenKeyboard
            onToggled: Prefs.screenKeyboard = !Prefs.screenKeyboard
        }
        Text {
            objectName: "touchKeyboardHelp"
            visible: sheet.device === "keyboard"
            width: parent.width
            wrapMode: Text.Wrap
            text: "A keyboard on the screen, for a touch screen. It comes up by itself when "
                  + "there is something to write, in the browser too. Turn it off here or on "
                  + "the keyboard itself."
            color: Theme.muted
            font.pixelSize: 15
        }
        // A clear line between the touch keyboard and the keyboard's language.
        Item {
            objectName: "keyboardDivider"
            visible: sheet.device === "keyboard"
            width: parent.width
            height: 28

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 2
                radius: 1
                color: Theme.line
            }
        }
        Options {
            visible: sheet.device === "keyboard"
            width: parent.width
            title: "Language of the keyboard"
            value: Prefs.keyboard || Keyboards.computer
            choices: Layouts.all.map(entry => ({ label: entry.flag + "  " + entry.name, value: entry.code }))
            onChosen: value => Prefs.keyboard = value
        }
        Text {
            visible: sheet.device === "keyboard"
            width: parent.width
            wrapMode: Text.Wrap
            text: "The sign-in screen keeps the keyboard that the computer was set up with."
            color: Theme.muted
            font.pixelSize: 15
        }

        // The game controller: nothing to set up, as SDL knows the buttons.
        Text {
            objectName: "gamepadConnected"
            visible: sheet.device === "gamepad"
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: Gamepad.connected.length === 0 ? "No game controller is connected."
                  : Gamepad.connected.map(pad => pad.name).join(" and ")
                    + (Gamepad.connected.length === 1 ? " is connected." : " are connected.")
            color: Theme.text
            font.pixelSize: 16
        }
        LinkButton {
            objectName: "gamepadPair"
            visible: sheet.device === "gamepad" && Gamepad.connected.length === 0
            text: "Pair one under Bluetooth"
            onClicked: {
                sheet.close()
                sheet.pairAsked()
            }
        }
        GamepadPicture {
            objectName: "gamepadPicture"
            visible: sheet.device === "gamepad"
            width: parent.width
            kind: Gamepad.connected.length > 0 ? Gamepad.connected[0].kind : "other"
        }
        Text {
            visible: sheet.device === "gamepad"
            width: parent.width
            wrapMode: Text.Wrap
            text: "In a game or another program the buttons are its own, except the "
                  + "middle button held."
            color: Theme.muted
            font.pixelSize: 15
        }

        // The screen.
        Options {
            visible: sheet.device === "screen"
            width: parent.width
            title: "Turn off the screen when it is not used for"
            value: Prefs.screenSleep
            choices: [{ label: "1 minute", value: 1 }, { label: "2 minutes", value: 2 },
                      { label: "5 minutes", value: 5 }, { label: "10 minutes", value: 10 },
                      { label: "30 minutes", value: 30 }, { label: "Never", value: 0 }]
            onChosen: value => Prefs.screenSleep = value
        }
        Text {
            objectName: "screenSleepHelp"
            visible: sheet.device === "screen"
            width: parent.width
            wrapMode: Text.Wrap
            text: "When it turns off, the computer is locked, and waking it asks for your "
                  + "password. A video that plays keeps it on."
                  + (probe.available ? "" : " This works in the installed Albatross.")
            color: Theme.muted
            font.pixelSize: 15
        }
    }

    BarButton {
        id: done

        objectName: "deviceDone"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        primary: true
        text: "Done"
        Keys.onUpPressed: sheet.move(done, false)
        Keys.onLeftPressed: sheet.move(done, false)
        Keys.onDownPressed: sheet.move(done, true)
        Keys.onRightPressed: sheet.move(done, true)
        onClicked: sheet.close()
    }
}
