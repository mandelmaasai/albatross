import QtQuick
import QtQuick.Window

// With the screens extended (Settings, Display), the background on a screen that
// Albatross's own window is not on, under the programs there. Installed on Linux.
Window {
    id: backdrop

    property url source

    objectName: "backdrop"
    title: "Albatross"
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
    transientParent: null
    color: Theme.granite
    visible: false

    // In the journal: whether it is shown, and where.
    onVisibleChanged: console.info("Screens: background on", screen ? screen.name : "no screen",
                                   visible ? "shown" : "hidden")
    onScreenChanged: console.info("Screens: background moved to", screen ? screen.name : "no screen",
                                  "at", x + "," + y)

    // It has to be put in its place before it is first shown.
    Component.onCompleted: {
        OtherWindows.placeBackdrop(backdrop)
        visible = true
        // In the journal, to see how windows go between screens.
        console.info("Screens: background on", screen ? screen.name : "no screen", width + "×" + height)
    }

    Image {
        anchors.fill: parent
        source: backdrop.source
        // Made at the size of the screen, not larger.
        sourceSize: Qt.size(Math.ceil(backdrop.width * Screen.devicePixelRatio),
                            Math.ceil(backdrop.height * Screen.devicePixelRatio))
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
}
