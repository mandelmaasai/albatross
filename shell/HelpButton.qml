pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// The round ? at the far right of an app's top bar, the same in every app: a list of
// help for the app, with About last. Only what the app has is in it. The user guide and
// the keyboard shortcuts are the same everywhere, so they are shown from here, over the
// whole window; the rest is up to the app. Down, Enter or a press opens the list.
ToolButton {
    id: help

    // The app's name, for "About Squid".
    property string app
    // Whether the app has an About, a tour (Tour.qml) or a list for getting started
    // (GettingStarted.qml), which it shows when chosen.
    property bool hasAbout: false
    property bool hasTour: false
    property bool hasStart: false
    readonly property alias menu: list
    // The guide or the shortcuts are shown: a web page in the app steps aside for them.
    readonly property bool showing: pages.active

    // One that is the app's own was chosen: "start", "tour" or "about".
    signal chosen(string key)

    // Shows the "guide" or the "shortcuts".
    function show(key) {
        pages.kind = key
        pages.active = true
    }

    objectName: "helpButton"
    implicitWidth: 52
    implicitHeight: 52
    icon: "images/help.svg"
    Accessible.role: Accessible.ButtonMenu
    Accessible.name: "Help"
    Keys.onDownPressed: list.open()
    onClicked: list.visible ? list.close() : list.open()
    // The app was left, as with Ctrl+W.
    onVisibleChanged: {
        if (!visible)
            pages.active = false
    }

    DropMenu {
        id: list

        objectName: "helpMenu"
        from: help
        entries: [
            { key: "start", label: "Getting started", symbol: "images/help/getting-started.svg", shown: help.hasStart },
            { key: "tour", label: "Take a tour", symbol: "images/help/tour.svg", shown: help.hasTour },
            { key: "guide", label: "User guide", symbol: "images/help/guide.svg" },
            { key: "shortcuts", label: "Keyboard shortcuts", symbol: "images/help/shortcuts.svg" },
            { line: true, shown: help.hasAbout },
            { key: "about", label: "About " + help.app, symbol: "images/help/about.svg", shown: help.hasAbout }
        ].filter(entry => entry.shown !== false)
        onChosen: key => key === "guide" || key === "shortcuts" ? help.show(key) : help.chosen(key)
    }

    // Made when it is opened, and gone when it is closed.
    Loader {
        id: pages

        property string kind: "guide"

        function close() {
            Qt.callLater(() => {
                pages.active = false
                help.forceActiveFocus()
            })
        }

        active: false
        sourceComponent: kind === "guide" ? guide : shortcuts
        // qmllint disable missing-property
        onLoaded: item.begin()
        // qmllint enable missing-property
    }
    Component {
        id: guide

        GuideSheet {
            parent: help.Window.contentItem
            z: 900
            app: help.app
            onClosed: pages.close()
        }
    }
    Component {
        id: shortcuts

        ShortcutsSheet {
            parent: help.Window.contentItem
            z: 900
            app: help.app
            onClosed: pages.close()
        }
    }
}
