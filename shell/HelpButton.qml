import QtQuick

// The round ? at the far right of an app's top bar, the same in every app: a list
// of help for the app, with About last. None of it is there yet, so each is grey
// with "(Later)". Down, Enter or a press opens the list.
ToolButton {
    id: help

    // The app's name, for "About Squid".
    property string app
    readonly property alias menu: list

    objectName: "helpButton"
    implicitWidth: 52
    implicitHeight: 52
    icon: "images/help.svg"
    Accessible.role: Accessible.ButtonMenu
    Accessible.name: "Help"
    Keys.onDownPressed: list.open()
    onClicked: list.visible ? list.close() : list.open()

    DropMenu {
        id: list

        objectName: "helpMenu"
        from: help
        entries: [
            { key: "start", label: "Getting started", symbol: "images/help/getting-started.svg", later: true },
            { key: "tour", label: "Take a tour", symbol: "images/help/tour.svg", later: true },
            { key: "guide", label: "User guide", symbol: "images/help/guide.svg", later: true },
            { key: "shortcuts", label: "Keyboard shortcuts", symbol: "images/help/shortcuts.svg", later: true },
            { line: true },
            { key: "about", label: "About " + help.app, symbol: "images/help/about.svg", later: true }
        ]
    }
}
