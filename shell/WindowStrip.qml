import QtQuick
import QtQuick.Window

// Above other programs' windows, such as Firefox, which have no albatross button
// of their own: a strip as high as the bar of an app, with the same buttons. The
// albatross is held to close the window in front.
//
// With the screens extended (Settings, Display) each screen has one, over the
// window on top there; else there is one, over the window in front.
Window {
    id: strip

    // Measured as the home screen is, which is 720 high, but never smaller.
    readonly property real unit: Math.max(1, Math.min(Screen.width / 1280, Screen.height / 720))
    property bool placed: false
    // The screen it is for, by name, when each screen has one; else empty.
    property string output: ""
    // The window under it, on that screen: as in OtherWindows.list, or empty. Worked out
    // again when the windows change: the list and the one in front are used in the answer,
    // since a property only read and not used may be left out when the QML is compiled.
    readonly property var below: {
        const windows = OtherWindows.list
        const inFront = OtherWindows.inFront
        return output === "" || !windows || inFront === undefined ? ({})
               : OtherWindows.frontOn(output)
    }
    // There is a window of another program under it.
    readonly property bool wanted: output === "" ? OtherWindows.inFront : below.id !== undefined
    // That window is the one that has the keys.
    readonly property bool keys: output === "" ? OtherWindows.inFront : below.front === true
    // The program in front is playing sound.
    property bool playing: false
    // How far the middle button of a game controller has been held, 0 to 1.
    property real homeProgress: 0

    // The button beside the albatross was pressed.
    signal switchAsked()

    objectName: "strip"
    title: "Albatross"
    width: Screen.width
    height: Math.round(Theme.barHeight * unit)
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
    transientParent: null
    color: Theme.panel
    visible: false

    // In the journal, to see how windows go between screens.
    onVisibleChanged: console.info("Screens: strip for", output || "the screen in use", "on",
                                   screen ? screen.name : "no screen", visible ? "shown" : "hidden")
    onScreenChanged: console.info("Screens: strip for", output || "the screen in use", "moved to",
                                  screen ? screen.name : "no screen", "at", x + "," + y)

    // It has to be put in its place before it is first shown.
    Component.onCompleted: {
        OtherWindows.placeStrip(strip)
        placed = true
        visible = Qt.binding(() => strip.wanted)
        console.info("Screens: strip made for", output || "the screen in use", "on",
                     screen ? screen.name : "no screen")
    }
    onHeightChanged: {
        if (placed)
            OtherWindows.placeStrip(strip)
    }

    Item {
        width: strip.width / strip.unit
        height: Theme.barHeight
        scale: strip.unit
        transformOrigin: Item.TopLeft

        HomeButton {
            id: button

            objectName: "stripButton"
            x: 8
            anchors.verticalCenter: parent.verticalCenter
            onClicked: {
                if (strip.output === "")
                    OtherWindows.close()
                else
                    OtherWindows.closeWindow(strip.below.id)
            }
        }

        // Esc held while the other program is in front closes it too, with the
        // circle closing here. The program still gets the key, so a short press
        // does there what it always does.
        Connections {
            target: EscapeKey

            // Not behind the lock, where the program in front is not to be touched.
            function onPressed() {
                if (strip.keys && !OtherWindows.locked && !button.closing)
                    button.start()
            }

            function onReleased() {
                if (button.closing)
                    button.stop()
            }
        }

        // The middle button of a game controller held while the other program, such
        // as a game, is in front: Albatross's list of open apps, after the same 0.8
        // seconds as Esc, shown along the strip. A short press is left to the game,
        // which gets it as well: Xbox games in the browser open their own menu with
        // it. In Albatross's own apps a press is enough (Main.qml).
        Connections {
            target: Gamepad

            function onHomePressed() {
                if (strip.keys && !OtherWindows.locked)
                    homeHold.restart()
            }

            function onHomeReleased() {
                homeHold.stop()
                strip.homeProgress = 0
            }
        }

        NumberAnimation {
            id: homeHold

            target: strip
            property: "homeProgress"
            from: 0
            to: 1
            duration: Theme.hold
            onFinished: {
                if (strip.homeProgress < 1)
                    return
                strip.homeProgress = 0
                ++Theme.holdsDone
                strip.switchAsked()
            }
        }

        SwitchButton {
            id: switcher

            objectName: "stripSwitch"
            // As far from the albatross as in the bar of an app.
            x: 70
            anchors.verticalCenter: parent.verticalCenter
            onClicked: strip.switchAsked()
        }

        VolumeControl {
            id: volume

            objectName: "stripVolume"
            anchors.left: switcher.right
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            visible: (strip.playing && strip.keys) || dragging
        }

        Text {
            objectName: "stripTitle"
            anchors.left: volume.visible ? volume.right : switcher.right
            anchors.right: parent.right
            anchors.margins: 16
            anchors.verticalCenter: parent.verticalCenter
            text: button.closing ? "Keep holding to close"
                  : strip.homeProgress > 0 ? "Keep holding for open apps"
                  : strip.output === "" ? OtherWindows.title : strip.below.title ?? ""
            // A web page chooses its title, which must not be read as anything else.
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: Theme.text
            font.pixelSize: 20
        }

        // The same line as under the bar of an app.
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 2
            color: Theme.line
        }

        // The thumb covers the button and its circle, so how far it has come is
        // also shown along the strip.
        Rectangle {
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            width: parent.width * Math.max(button.progress, strip.homeProgress)
            height: 5
            color: Theme.aurora
        }
    }
}
