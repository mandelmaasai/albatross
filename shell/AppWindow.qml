import QtQuick
import QtQuick.Window

// An app of Albatross's own in a window of its own, so that it can be on any
// screen, as on a Mac or a PC (decisions.md, "Each app in a window of its own").
// The app's view is made in Albatross's main window, as always, and moved into
// this one (Main.qml, placeApart); it goes back when the window is no longer
// wanted. The window manager knows it by its title, "Albatross: " and the app.
// Without an app it only holds the list of open apps on a screen where Albatross
// has no window (Main.qml, showSwitcher).
Window {
    id: apart

    // The app, as Main.qml knows it ("settings", "files" for Diggy, Inks and Cells).
    property string key: ""
    // The app's Loader, moved here.
    property Item held: null
    // Over the whole screen, as the main window, when Albatross is the system.
    property bool fills: false
    // The screen it was asked to come on, by name.
    property string madeOn: ""
    // qmllint disable missing-property
    readonly property Item view: held ? held.item : null
    // qmllint enable missing-property

    // It came in front, or went back.
    signal came()

    objectName: key !== "" ? "appWindow-" + key : "hostWindow"
    title: "Albatross: " + (key !== "" ? key : "list")
    color: Theme.paper

    // In the journal, to see how windows go between screens.
    onScreenChanged: console.info("Screens:", title, "is on", screen ? screen.name : "no screen")

    Component.onCompleted: {
        console.info("Screens:", title, "asked on", madeOn || "no screen")
        if (fills)
            showFullScreen()
        else
            show()
        Typing.watch(apart)
    }

    // qmllint disable missing-property
    onActiveChanged: {
        if (!active)
            return
        // The keys go where they were in it (the app, or the list of open apps
        // over it), or else to the app.
        if (held && held.item && (!activeFocusItem || activeFocusItem === contentItem))
            held.item.forceActiveFocus()
        came()
    }
    // qmllint enable missing-property
}
