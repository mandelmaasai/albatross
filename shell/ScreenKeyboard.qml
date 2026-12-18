pragma ComponentBehavior: Bound

import QtQuick
import "keyboards.js" as Layouts

// A keyboard on the screen, for those without one: pressed with a finger or the
// mouse, or walked with the arrows and pressed with Enter. It only tells what
// was pressed, and whoever shows it does the writing. A finger or the mouse
// leaves the keyboard focus where it is, so the writing place keeps it.
FocusScope {
    id: board

    // The system's name for the layout.
    property string layout: "us"
    // The largest it may be.
    property real room: 800
    // The next letter is a capital.
    property bool shifted: false
    // The highlighted key, while the keyboard has the focus.
    property int row: 1
    property int column: 0

    signal typed(string text)
    signal erased()
    signal entered()
    // The close key, or Esc.
    signal closed()
    // Up from the top row.
    signal leftUpwards()

    readonly property var letters: Layouts.find(layout).rows
    // By row, each key as {key, label, units}: how wide it is, in letter keys.
    readonly property var keys: {
        const plain = text => Array.from(text).map(one => ({ key: one, label: one, units: 1 }))
        const special = (key, label, units) => ({ key: key, label: label, units: units })
        return [
            plain(letters[0]).concat([special("back", "⌫", 1.6)]),
            plain(letters[1]),
            plain(letters[2]).concat([special("enter", "Enter", 1.8)]),
            [special("shift", "Shift", 1.8)].concat(plain(letters[3]), plain(",.-")),
            [special("close", "✕  Close", 2.4), special("space", "Space", 6)]
        ]
    }

    readonly property int gap: 6
    readonly property int keyHeight: 48
    // As wide as the widest row needs, or as there is room for.
    readonly property real unit: {
        let fits = 56
        for (const entries of keys) {
            const units = entries.reduce((sum, entry) => sum + entry.units, 0)
            fits = Math.min(fits, (room - 2 * 10 - (entries.length - 1) * gap) / units)
        }
        return Math.floor(fits)
    }

    function widthOf(entries) {
        return entries.reduce((sum, entry) => sum + entry.units * unit, 0)
               + (entries.length - 1) * gap
    }

    // Where the middle of a key is, from the middle of its row.
    function middleOf(entries, at) {
        let left = -widthOf(entries) / 2
        for (let i = 0; i < at; ++i)
            left += entries[i].units * unit + gap
        return left + entries[at].units * unit / 2
    }

    // To the key in the row above or below that lies closest.
    function step(direction) {
        const next = row + direction
        if (next < 0 || next >= keys.length)
            return false
        const from = middleOf(keys[row], column)
        let best = 0
        for (let i = 1; i < keys[next].length; ++i) {
            if (Math.abs(middleOf(keys[next], i) - from)
                    < Math.abs(middleOf(keys[next], best) - from)) {
                best = i
            }
        }
        row = next
        column = best
        return true
    }

    function shown(entry) {
        return shifted && entry.label.length === 1 ? entry.label.toUpperCase() : entry.label
    }

    function press(entry) {
        switch (entry.key) {
        case "shift": shifted = !shifted; break
        case "back": erased(); break
        case "enter": entered(); break
        case "close": closed(); break
        case "space": typed(" "); break
        default:
            typed(shown(entry))
            shifted = false
        }
    }

    // Starts at the first letter.
    function begin() {
        row = 1
        column = 0
        forceActiveFocus()
    }

    onLayoutChanged: {
        row = 1
        column = 0
    }

    implicitWidth: Math.max(...keys.map(widthOf)) + 20
    implicitHeight: keys.length * keyHeight + (keys.length - 1) * gap + 20

    Keys.onPressed: event => {
        switch (event.key) {
        case Qt.Key_Left: column = Math.max(0, column - 1); break
        case Qt.Key_Right: column = Math.min(keys[row].length - 1, column + 1); break
        case Qt.Key_Up:
            if (!step(-1))
                leftUpwards()
            break
        case Qt.Key_Down: step(1); break
        case Qt.Key_Return:
        case Qt.Key_Enter:
            if (!event.isAutoRepeat)
                press(keys[row][column])
            break
        case Qt.Key_Escape:
            if (!event.isAutoRepeat)
                closed()
            break
        case Qt.Key_Backspace: erased(); break
        default:
            // Somebody with a real keyboard just types on.
            if (event.text === "" || event.text < " ")
                return
            typed(event.text)
        }
        event.accepted = true
    }

    Rectangle {
        anchors.fill: parent
        radius: 14
        color: Theme.page
        border.color: Theme.edge
    }
    // Between the keys, a click is not one beside the keyboard.
    MouseArea {
        anchors.fill: parent
    }

    Column {
        anchors.centerIn: parent
        spacing: board.gap

        Repeater {
            model: board.keys

            delegate: Row {
                id: line

                required property int index
                required property var modelData

                anchors.horizontalCenter: parent.horizontalCenter
                spacing: board.gap

                Repeater {
                    model: line.modelData

                    delegate: Rectangle {
                        id: cap

                        required property int index
                        required property var modelData
                        readonly property bool selected: board.activeFocus && board.row === line.index
                                                         && board.column === index
                        readonly property bool held: modelData.key === "shift" && board.shifted

                        objectName: "key-" + modelData.key
                        width: modelData.units * board.unit
                        height: board.keyHeight
                        radius: 8
                        color: area.pressed || held ? Theme.accentSoft : Theme.panel
                        border.color: selected ? Theme.focus : held ? Theme.accent : Theme.edge
                        border.width: selected ? 4 : held ? 2 : 1

                        Text {
                            anchors.centerIn: parent
                            textFormat: Text.PlainText
                            text: board.shown(cap.modelData)
                            color: Theme.text
                            font.pixelSize: cap.modelData.label.length === 1 ? 20 : 16
                        }
                        MouseArea {
                            id: area

                            anchors.fill: parent
                            onClicked: {
                                board.row = line.index
                                board.column = cap.index
                                board.press(cap.modelData)
                            }
                        }
                    }
                }
            }
        }
    }
}
