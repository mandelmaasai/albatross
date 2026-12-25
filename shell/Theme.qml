pragma Singleton

import QtQuick

// The colours of the interface: light greys, white surfaces and dark grey
// outlines around what can be pressed, with the colours of Nordic nature from
// design/brand/README.md.
QtObject {
    // The six colours of Albatross.
    readonly property color pine: "#e8c9a8"
    readonly property color aurora: "#397b70"
    readonly property color granite: "#829bb8"
    readonly property color night: "#06283b"
    readonly property color snow: "#d5e4e8"
    readonly property color forest: "#174f43"
    // Aurora Green on a dark surface, where the full colour is too dark to see.
    readonly property color auroraLight: "#7ea9a2"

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

    // What is chosen, in spruce green.
    readonly property color accent: forest
    readonly property color accentSoft: "#dce5e3"
    // The ring around what the keyboard or gamepad is on: only one at a time.
    readonly property color focus: aurora

    // Lingonberry: a button that takes something away.
    readonly property color danger: "#9e413a"
    readonly property color dangerSoft: "#f6e3e1"
    // Between: a password that is fair, but could be stronger.
    readonly property color caution: "#94651f"
    readonly property color ok: forest
    readonly property color okSoft: "#dce5e3"
    readonly property color mark: "#f6e9dc"
    // Behind Security Center: Snow, a little lighter.
    readonly property color security: "#e3edf0"
    readonly property color selection: snow

    // How high the bar at the top of an app is, and the strip above other
    // programs' windows: room for the albatross and the button beside it.
    readonly property int barHeight: 61

    // Behind a dialog, over the app.
    readonly property color scrim: "#80222222"
}
