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
    // Warm paper, a light Nordic Pine: the windows that ask for a password, with
    // hills of Nordic Pine at the bottom and a lock in Pine Bark.
    readonly property color paper: "#fbf6ef"
    readonly property color paperEdge: "#eadcc9"
    readonly property color bark: "#8c6a48"
    // Aurora Green on a dark surface, where the full colour is too dark to see.
    readonly property color auroraLight: "#7ea9a2"

    // What an app lies on, and the bars, cards and dialogs on it.
    readonly property color page: "#f5f5f4"
    // The page of Security Control, darker, with its white cards on it.
    readonly property color controlPage: "#4a4d50"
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
    readonly property color selection: snow

    // How high the bar at the top of an app is, and the strip above other
    // programs' windows: room for the albatross and the button beside it.
    readonly property int barHeight: 61

    // The corners of a box to write in, and of a card or a dialog, which also
    // has a soft shadow under it (Shadow.qml). Buttons are wholly round at the ends.
    readonly property int fieldRadius: 14
    readonly property int cardRadius: 18
    // How long something takes to change, such as a colour under the pointer.
    readonly property int quick: 200
    // How long the albatross, or Esc, is held to go back (CLAUDE.md). Only the
    // tests change it, to wait less.
    property int hold: 800
    // How many holds have closed their circle, for the tests to wait for.
    property int holdsDone: 0

    // Behind a dialog, over the app.
    readonly property color scrim: "#80222222"
}
