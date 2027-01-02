.pragma library

// The keys of each app, for Keyboard shortcuts under the ? (ShortcutsSheet.qml). Only
// keys that the app really has: when one is added or changed there, it is changed here.
// Several keys pressed together are in one list; "or" stands between two ways.
const everywhere = [
    { keys: [["↑"], ["↓"], ["←"], ["→"]], text: "Move" },
    { keys: [["Enter"]], text: "Choose" },
    { keys: [["Tab"]], text: "Next button" },
    { keys: [["Esc"]], text: "Close a window or a menu" },
    { keys: [["Hold Esc"]], text: "Leave the app" },
    { keys: [["Alt", "Tab"]], text: "Open apps" }
]

const documents = [
    { keys: [["Ctrl", "C"]], text: "Copy" },
    { keys: [["Ctrl", "V"]], text: "Paste" },
    { keys: [["Ctrl", "Z"]], text: "Undo" },
    { keys: [["Ctrl", "Shift", "Z"]], text: "Redo" },
    { keys: [["Ctrl", "B"]], text: "Bold" },
    { keys: [["Ctrl", "I"]], text: "Italic" },
    { keys: [["Ctrl", "U"]], text: "Underline" },
    { keys: [["Ctrl", "F"]], text: "Search" }
]

const apps = {
    "Files and folders": [
        { keys: [["Enter"]], text: "Open" },
        { keys: [["Backspace"]], text: "The folder above" },
        { keys: [["Space"]], text: "Select a file, or choices for a folder" },
        { keys: [["Shift", "↑ ↓"]], text: "Select several" },
        { keys: [["Ctrl", "A"]], text: "Select all" },
        { keys: [["F2"]], text: "Rename" },
        { keys: [["Delete"]], text: "Remove" },
        { keys: [["Ctrl", "F"]], text: "Search" }
    ],
    "Inks": documents.concat([
        { keys: [["Ctrl", "X"]], text: "Cut" },
        { keys: [["Ctrl", "Alt", "1"]], text: "Title 1, and so on to 4" },
        { keys: [["Ctrl", "Alt", "0"]], text: "Normal text" },
        { keys: [["Ctrl", "Shift", "D"]], text: "Add to On Deck" }
    ]),
    "Cells": [
        { keys: [["Enter"], ["F2"]], text: "Change the cell" },
        { keys: [["Shift", "↑ ↓ ← →"]], text: "Choose several cells" },
        { keys: [["Shift", "F3"]], text: "Functions" },
        { keys: [["Delete"]], text: "Empty the cells" }
    ].concat(documents),
    "On Deck": [
        { keys: [["Enter"]], text: "Open a task" },
        { keys: [["Space"]], text: "Tick off a task" },
        { keys: [["Delete"]], text: "Remove a task" }
    ],
    "Emails": [
        { keys: [["Enter"]], text: "Open an email" },
        { keys: [["←"]], text: "Back to the list, from the buttons" },
        { keys: [["↓"]], text: "From an account's tab to its email" }
    ],
    "Squid": [
        { keys: [["Enter"]], text: "Send, in WhatsApp" },
        { keys: [["↓"]], text: "From a chat's tab to its messages" }
    ],
    "Settings": [
        { keys: [["↑"], ["↓"]], text: "Go through the topics" },
        { keys: [["→"]], text: "Into the page" },
        { keys: [["←"]], text: "Back to the topics" }
    ]
}

// The same with a controller, by the buttons' names in GamepadPicture.qml.
const controller = [
    { button: "move", text: "Move" },
    { button: "choose", text: "Choose" },
    { button: "back", text: "Close a window or a menu" },
    { button: "hold", text: "Leave the app" },
    { button: "home", text: "Open apps" }
]

// The signs on the buttons, by the kind of controller that is connected.
const signs = {
    xbox: { choose: "A", back: "B", home: "Xbox" },
    playstation: { choose: "✕", back: "○", home: "PS" },
    nintendo: { choose: "B", back: "A", home: "Home" },
    other: { choose: "Lower button", back: "Right button", home: "Middle button" }
}

function of(app) {
    return apps[app] ?? []
}

function buttons(kind) {
    const names = signs[kind] ?? signs.other
    return controller.map(row => ({
        sign: row.button === "move" ? "Left stick" : row.button === "hold" ? "Hold " + names.back
                                                                          : names[row.button],
        text: row.text }))
}
