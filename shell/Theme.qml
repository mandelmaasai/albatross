pragma Singleton

import QtQuick

// The colours of the interface: warm light surfaces, white cards, dark green
// bars at the top and the colours of Nordic forest from design/brand/README.md.
QtObject {
    // The colours of Albatross.
    readonly property color forest: "#2e5d4b"
    // Called Pine in the design; here Fir, as Nordic Pine is the logo's colour.
    readonly property color fir: "#3f7a63"
    // Called Moss in the design; here Lichen, as Moss is one of the ten colours.
    readonly property color lichen: "#8baa8f"
    readonly property color sand: "#e7ddc8"
    readonly property color wood: "#d8b794"
    // What is pressed to go on, and what the keyboard or gamepad is on.
    readonly property color action: "#2e7d61"
    // Light green: what is chosen in a list, and the ring on a dark surface.
    readonly property color mint: "#a7d6c1"

    // The colours of the logo, which stays as it is: Nordic Pine and Winter
    // Night. Winter Night is also the login and lock screens behind it.
    readonly property color pine: "#e8c9a8"
    readonly property color night: "#06283b"
    // Warm paper, a light Nordic Pine: the windows that ask for a password, with
    // hills of Nordic Pine at the bottom and a lock in Pine Bark.
    readonly property color paper: "#fbf6ef"
    readonly property color paperEdge: "#eadcc9"
    readonly property color bark: "#8c6a48"

    // What an app lies on, and the bars, cards and dialogs on it.
    readonly property color page: "#f8f6f2"
    // The page of Security Control, darker, with its white cards on it.
    readonly property color controlPage: "#46504b"
    readonly property color panel: "#ffffff"
    // The bar at the top of an app, and the strip above other programs' windows.
    readonly property color bar: forest
    // Behind what the pointer rests on, unless it is a button.
    readonly property color hover: "#f0ece6"
    // Borders between parts, and around cards.
    readonly property color line: "#d9d2c6"
    // The lines between the cells of a spreadsheet, fainter than the borders.
    readonly property color gridLine: "#e8e3da"
    // Behind the letter and the number of the chosen cell's column and row.
    readonly property color headerChosen: "#cde6d8"
    // Around small buttons, where the dark outline would be too much.
    readonly property color edge: "#c2b9ab"

    // The outline of a button, which fills with it under the pointer.
    readonly property color button: "#4a524d"

    readonly property color text: "#1f2a24"
    readonly property color label: "#46504a"
    readonly property color muted: "#5e6862"
    // Writing on a dark or coloured surface.
    readonly property color onDark: "#ffffff"

    // What is chosen, in Forest.
    readonly property color accent: forest
    readonly property color accentSoft: "#dcede5"
    // The ring around what the keyboard or gamepad is on: only one at a time.
    // The design's light green is too faint for it on light surfaces (1.5 to 1),
    // so it is the green of the buttons there, and the light green on dark.
    readonly property color focus: action
    readonly property color focusOnDark: mint

    // A button that takes something away.
    readonly property color danger: "#c23b3b"
    readonly property color dangerSoft: "#fbedeb"
    // Between: a password that is fair, but could be stronger. Darker than the
    // design's orange, which cannot be read as writing (3.2 to 1).
    readonly property color caution: "#a15c07"
    readonly property color ok: forest
    readonly property color okSoft: accentSoft
    readonly property color mark: "#f3ede1"
    readonly property color selection: mint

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
    readonly property color scrim: "#801f2a24"
}
