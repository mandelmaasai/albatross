import QtQuick
import QtQuick.Window

// The keyboard on the screen over another program's window, such as Firefox,
// where Albatross cannot draw in its own window. With Touch keyboard on, it comes by itself
// when that program waits for writing (Typing), and the program gets the room
// above it. It takes no keys, so what is written stays where it is written; it
// is pressed with a finger or the mouse. Above the keys are Copy and Paste. A
// press in the program beside the field makes the program stop waiting for
// writing, and the keyboard goes. Only on Linux, where there are such windows.
//
// The window never changes height while it is shown or on its way: one that does
// so before the window manager has placed it breaks the layer shell's rules, and
// the window manager then ends Albatross, and with it the session. So it is
// hidden, given the keyboard's height, and shown again once it has it.
Window {
    id: shelf

    // Measured as the home screen is, which is 720 high, but never smaller.
    readonly property real unit: Math.max(1, Math.min(Screen.width / 1280, Screen.height / 720))
    property bool placed: false
    // Never over the lock, which has a keyboard of its own.
    readonly property bool wanted: Typing.outsideKind !== "" && OtherWindows.inFront
                                   && !OtherWindows.locked
    // The keyboard's height, kept when it goes so that the window keeps its size.
    // At first as high as it is with letters and the row of Copy and Paste.
    property real keysHeight: 284
    readonly property int wantedHeight: Math.round((keysHeight + 16) * unit)
    // The window has the keyboard's height: only then is it shown.
    property bool sized: false

    objectName: "keyboardWindow"
    title: "Albatross"
    width: Screen.width
    height: wantedHeight
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
    transientParent: null
    color: Theme.line
    visible: false

    // It has to be put in its place before it is first shown.
    Component.onCompleted: {
        OtherWindows.placeKeyboard(shelf)
        placed = true
        // Only once the keyboard is made and the window has its height.
        visible = Qt.binding(() => shelf.wanted && shelf.sized && loader.status === Loader.Ready)
    }
    onHeightChanged: {
        if (placed)
            OtherWindows.placeKeyboard(shelf)
        settle()
    }
    // Measured anew the next time.
    onWantedChanged: {
        if (!wanted)
            sized = false
    }

    // Shown at once when the height is right; else hidden first, then given the
    // height, and shown once the window really has it, which the system tells
    // after a moment (onHeightChanged).
    function measure() {
        if (!loader.item)
            return
        const now = loader.item.implicitHeight
        if (now !== keysHeight) {
            sized = false
            keysHeight = now
        }
        settle()
    }

    function settle() {
        sized = loader.item !== null && loader.item.implicitHeight === keysHeight
                && height === wantedHeight
    }

    Connections {
        target: loader.item

        function onImplicitHeightChanged() {
            shelf.measure()
        }
    }

    // Made only while it is wanted.
    Loader {
        id: loader

        active: shelf.wanted
        onLoaded: shelf.measure()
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
