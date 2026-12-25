import QtQuick
import QtQuick.Window

// The keyboard on the screen over another program's window, such as Firefox,
// where Albatross cannot draw in its own window. With Auto on, it comes by itself
// when that program waits for writing (Typing), and the program gets the room
// above it. It takes no keys, so what is written stays where it is written; it
// is pressed with a finger or the mouse. Above the keys are Copy and Paste. A press in the program beside the field
// makes the program stop waiting for writing, and the keyboard goes. Only on
// Linux, where there are such windows.
Window {
    id: shelf

    // Measured as the home screen is, which is 720 high, but never smaller.
    readonly property real unit: Math.max(1, Math.min(Screen.width / 1280, Screen.height / 720))
    property bool placed: false
    // Never over the lock, which has a keyboard of its own.
    readonly property bool wanted: Typing.outsideKind !== "" && OtherWindows.inFront
                                   && !OtherWindows.locked

    objectName: "keyboardWindow"
    title: "Albatross"
    width: Screen.width
    // Before the keyboard is made, as high as it is with letters.
    height: Math.round(((loader.item?.implicitHeight ?? 230) + 16) * unit)
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
    transientParent: null
    color: Theme.line
    visible: false

    // It has to be put in its place before it is first shown.
    Component.onCompleted: {
        OtherWindows.placeKeyboard(shelf)
        placed = true
        // Only once the keyboard is made, so that its height is known.
        visible = Qt.binding(() => shelf.wanted && loader.status === Loader.Ready)
    }
    onHeightChanged: {
        if (placed)
            OtherWindows.placeKeyboard(shelf)
    }

    // Made only while it is wanted.
    Loader {
        id: loader

        active: shelf.wanted
        x: (shelf.width - width) / 2
        y: 8 * shelf.unit
        scale: shelf.unit
        transformOrigin: Item.Top

        sourceComponent: ScreenKeyboard {
            objectName: "keyboardOutside"
            kind: Typing.outsideKind || "letters"
            layout: Prefs.keyboard || Keyboards.computer
            room: shelf.width / shelf.unit - 16
            width: implicitWidth
            height: implicitHeight
            onTyped: text => Typing.typeOutside(text)
            onErased: Typing.eraseOutside()
            onEntered: Typing.enterOutside()
            // Copy and Paste, as Ctrl+C and Ctrl+V. What is chosen in the program
            // is not told, so Copy is always there; Paste once something is copied.
            tools: kind === "letters"
            canCopy: true
            canPaste: Typing.copied
            deckChoice: false
            onCopyAsked: Typing.copyOutside()
            onPasteAsked: Typing.pasteOutside()
        }
    }
}
