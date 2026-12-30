import QtQuick

// The round ? at the far right of an app's top bar, the same in every app: a list
// of help for the app, with About last. What is not there yet is grey with "(Later)":
// all but Take a tour and About, in the apps that have them. Down, Enter or a press
// opens the list.
ToolButton {
    id: help

    // The app's name, for "About Squid".
    property string app
    // Whether the app has an About of its own, which it shows when chosen.
    property bool hasAbout: false
    // Whether the app has a tour (Tour.qml), which it shows when chosen.
    property bool hasTour: false
    readonly property alias menu: list

    // One that is there was chosen, such as "tour" or "about".
    signal chosen(string key)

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
            { key: "tour", label: "Take a tour", symbol: "images/help/tour.svg", later: !help.hasTour },
            { key: "guide", label: "User guide", symbol: "images/help/guide.svg", later: true },
            { key: "shortcuts", label: "Keyboard shortcuts", symbol: "images/help/shortcuts.svg", later: true },
            { line: true },
            { key: "about", label: "About " + help.app, symbol: "images/help/about.svg", later: !help.hasAbout }
        ]
        onChosen: key => help.chosen(key)
    }
}
