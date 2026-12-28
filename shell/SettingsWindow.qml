import QtQuick
import QtQuick.Window

// Settings in a window of its own, to try what every app in a window of its own
// would be like (docs/later.md, 38). Only when OtherWindows.settingsApart is on;
// else Settings is drawn in Albatross's main window, as the other apps are.
// The window manager knows it by its title, and it can be moved to another
// screen on its own, while the home screen stays where it is.
Window {
    id: apart

    // Over the whole screen, as the main window, when Albatross is the system.
    property bool fills: false
    readonly property var view: loader.item

    signal loaded()

    objectName: "settingsWindow"
    title: "Settings"
    color: Theme.paper

    // In the journal, to see how windows go between screens.
    onScreenChanged: console.info("Screens: Settings is on", screen ? screen.name : "no screen")

    Component.onCompleted: {
        if (fills)
            showFullScreen()
        else
            show()
        console.info("Screens: Settings window made on", screen ? screen.name : "no screen")
    }

    Loader {
        id: loader

        anchors.fill: parent
        focus: true
        source: "SettingsView.qml"
        // qmllint disable missing-property
        onLoaded: {
            item.forceActiveFocus()
            apart.loaded()
        }
        // qmllint enable missing-property
    }

    // qmllint disable missing-property
    onActiveChanged: {
        if (active && loader.item)
            loader.item.forceActiveFocus()
    }
    // qmllint enable missing-property
}
