import QtQuick

// The terminal: a shell, under the bar with the albatross. Esc is also a key
// that programs in a terminal need, so a short press goes to them and only a
// held one closes.
Rectangle {
    id: view

    // What to run instead of a shell. Empty is a shell.
    property string command: ""

    signal homeClicked()

    color: "#141516"

    AppBar {
        id: bar

        width: parent.width
        title: "Terminal"
        icon: "images/apps/terminal.svg"
        homeObjectName: "terminalHome"
        onHomeClicked: view.homeClicked()
    }

    Terminal {
        id: terminal

        // The keyboard on the screen writes here too (Typing.kindOf).
        property string screenKeyboard: available ? "letters" : ""

        objectName: "terminal"
        anchors.top: bar.bottom
        anchors.bottom: parent.bottom
        width: parent.width
        onFinished: view.homeClicked()
        onActiveFocusChanged: {
            if (!activeFocus)
                bar.homeButton.stop()
        }

        Keys.onPressed: event => {
            if (event.key !== Qt.Key_Escape)
                return
            if (!event.isAutoRepeat)
                bar.homeButton.start()
            event.accepted = true
        }
        Keys.onReleased: event => {
            if (event.key !== Qt.Key_Escape || event.isAutoRepeat)
                return
            const brief = bar.homeButton.closing && bar.homeButton.progress < 0.25
            bar.homeButton.stop()
            if (brief)
                terminal.sendEscape()
            event.accepted = true
        }
    }

    Text {
        anchors.centerIn: parent
        visible: !terminal.available
        text: "Albatross was built without libvterm, which the terminal needs."
        color: "#c8d3ea"
        font.pixelSize: 18
    }

    // Back from another app, the keys go to the terminal again.
    onVisibleChanged: {
        if (visible)
            terminal.forceActiveFocus()
    }

    Component.onCompleted: {
        terminal.start(view.command)
        terminal.forceActiveFocus()
    }
}
