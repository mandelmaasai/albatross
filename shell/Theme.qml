pragma Singleton

import QtQuick

// The colours of the interface, the same as in Moleant Discover: light greys,
// white surfaces and dark grey outlines around what can be pressed.
QtObject {
    // What an app lies on, and the bars, cards and dialogs on it.
    readonly property color page: "#f5f5f4"
    readonly property color panel: "#ffffff"
    // Behind what the pointer rests on, unless it is a button.
    readonly property color hover: "#ececeb"
    // Borders between parts, and around cards.
    readonly property color line: "#e0e0e1"
    // Around small buttons, where the dark outline would be too much.
    readonly property color edge: "#c4c4c5"

    // The outline of a button, which fills with it under the pointer.
    readonly property color button: "#4b4b4b"

    readonly property color text: "#222222"
    readonly property color label: "#4b4b4b"
    readonly property color muted: "#6b6b6b"
    // Writing on a dark or coloured surface.
    readonly property color onDark: "#ffffff"

    // What is chosen, in a soft blue.
    readonly property color accent: "#2a58a8"
    readonly property color accentSoft: "#e3efff"
    // The ring around what the keyboard or gamepad is on: only one at a time.
    readonly property color focus: "#1a62e8"

    readonly property color danger: "#9e413a"
    readonly property color dangerSoft: "#f6e3e1"
    readonly property color ok: "#2f6b3a"
    readonly property color okSoft: "#e2f4e2"
    readonly property color mark: "#fdf0d5"
    readonly property color selection: "#c9dafc"

    // Behind a dialog, over the app.
    readonly property color scrim: "#80222222"
}
