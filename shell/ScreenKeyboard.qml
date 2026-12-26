pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import "keyboards.js" as Layouts

// A keyboard on the screen, for those without one: pressed with a finger or the
// mouse, or walked with the arrows and pressed with Enter. It only tells what
// was pressed, and whoever shows it does the writing. A finger or the mouse
// leaves the keyboard focus where it is, so the writing place keeps it. A press
// beside it puts it away, which whoever shows it sees to; Esc does too.
//
// On a screen wider than high it is low: three rows of letters and a row with
// Space and Auto, which makes it come by itself where there is something to
// write, and the numbers in a block of their own to the right. On a screen
// higher than wide the numbers are a row above the letters, and Auto is in the
// top right corner. "?123" changes the letters for signs. A field for numbers
// gets a smaller keyboard with only those.
//
// For a field in Albatross's own window there is a row above the keys with
// Copy, Paste and On Deck, as the row of suggestions on a telephone: Paste when
// something has been copied, the other two when something is chosen. The row is
// there only when one of them is. Up from the keys reaches them. There is no
// Cut: ⌫ takes away what is chosen. Select, when there is writing, makes the
// arrows choose, as Shift and the arrows do, for a controller; Enter on it, Esc
// or Copy ends that.
FocusScope {
    id: board

    // The system's name for the layout.
    property string layout: "us"
    // What is written: "letters", or only numbers: "digits", "decimal" (with a
    // point) or "phone" (with a plus). See Typing.kindOf().
    property string kind: "letters"
    // The largest it may be.
    property real room: 800
    // The screen is higher than it is wide.
    property bool upright: Window.height > Window.width
    // Whether Auto is offered. Not on the sign-in screen, which keeps nobody's
    // settings.
    property bool autoChoice: true
    // The next letter is a capital.
    property bool shifted: false
    // Signs instead of letters.
    property bool signs: false
    // The row of Copy, Paste and On Deck, and which of them can be used.
    property bool tools: false
    property bool canCopy: false
    property bool canPaste: false
    // Whether On Deck is among them.
    property bool deckChoice: true
    // Whether there is writing to choose from, and whether the arrows choose.
    property bool canChoose: false
    property bool choosing: false
    // The highlighted key, while the keyboard has the focus. Row -1 is the row
    // above the keys: Copy, Paste, On Deck, and Auto in the corner, where they are.
    property int row: 0
    property int column: 0

    readonly property bool numbers: kind !== "" && kind !== "letters"
    readonly property bool auto: autoChoice && Prefs.autoKeyboard
    // Low, with the numbers to the right.
    readonly property bool wide: !upright && !numbers

    signal typed(string text)
    signal erased()
    signal entered()
    // Esc.
    signal closed()
    // Up from the top row.
    signal leftUpwards()
    signal copyAsked()
    signal pasteAsked()
    signal deckAsked()
    // An arrow while choosing.
    signal chooseMoved(int key)

    readonly property var letters: Layouts.find(layout).rows
    // By row, each key as {key, label, units, joins, pad}: how wide it is, in
    // keys, over how many gaps between keys it reaches, and whether it is in the
    // block of numbers to the right. Those come last in their row.
    readonly property var keys: {
        const plain = text => Array.from(text).map(one => ({ key: one, label: one, units: 1 }))
        const special = (key, label, units, joins) => ({ key: key, label: label, units: units,
                                                         joins: joins ?? 0 })
        const padded = entries => entries.map(entry => Object.assign({ pad: true }, entry))
        if (numbers) {
            const last = kind === "decimal" ? plain(".").concat(plain("0"))
                       : kind === "phone" ? plain("+").concat(plain("0"))
                       : [special("0", "0", 2, 1)]
            return [
                plain("123"),
                plain("456"),
                plain("789"),
                last.concat([special("back", "⌫", 1)]),
                [special("enter", "Enter", 3, 2)]
            ]
        }
        const change = signs ? special("letters", "ABC", 2.4) : special("signs", "?123", 2.4)
        if (upright) {
            return signs ? [
                plain("1234567890").concat([special("back", "⌫", 1.6)]),
                plain("@#$€£%&*()"),
                plain("-_+=/\\:;\"'").concat([special("enter", "Enter", 1.8)]),
                plain("!?<>[]{}|~^"),
                [change, special("space", "Space", 6)]
            ] : [
                plain(letters[0]).concat([special("back", "⌫", 1.6)]),
                plain(letters[1]),
                plain(letters[2]).concat([special("enter", "Enter", 1.8)]),
                [special("shift", "Shift", 1.8)].concat(plain(letters[3]), plain(",.-")),
                [change, special("space", "Space", 6)]
            ]
        }
        // The letters of the row of numbers, such as ß, go after the top row.
        const extra = letters[0].replace(/[0-9]/g, "")
        const bottom = [change, special("space", "Space", 6)]
                .concat(autoChoice ? [special("auto", "Auto", 2.4)] : [])
        const rows = signs ? [
            plain("@#$€£%&*()").concat([special("back", "⌫", 1.6)]),
            plain("-_+=/\\:;\"'").concat([special("enter", "Enter", 1.8)]),
            plain("!?<>[]{}|~^"),
            bottom
        ] : [
            plain(letters[1] + extra).concat([special("back", "⌫", 1.6)]),
            plain(letters[2]).concat([special("enter", "Enter", 1.8)]),
            [special("shift", "Shift", 1.8)].concat(plain(letters[3]), plain(",.-")),
            bottom
        ]
        const pad = [plain("123"), plain("456"), plain("789"), [special("0", "0", 3, 2)]]
        return rows.map((entries, i) => entries.concat(padded(pad[i])))
    }
    // Above the keys, from the left: those of Copy, Paste, On Deck and Select that
    // can be used, and in the corner Auto, where it is not among the keys.
    readonly property var heads: (tools ? [canCopy ? "copy" : "", canPaste ? "paste" : "",
                                           canCopy && deckChoice ? "deck" : "",
                                           canChoose || choosing ? "select" : ""].filter(key => key !== "") : [])
                                 .concat(autoChoice && !wide ? ["auto"] : [])
    // The row above the keys is there only when it has something, so that the
    // keyboard stays low. Once something has been copied, Paste is always there.
    readonly property bool topRow: heads.length > 0

    readonly property int gap: 6
    // Between the letters and the numbers.
    readonly property int apart: 24
    readonly property int keyHeight: 48

    function lettersOf(entries) {
        return entries.filter(entry => !entry.pad)
    }

    function padOf(entries) {
        return entries.filter(entry => !!entry.pad)
    }

    // A key's width, and a row's: units of this many pixels, and gaps.
    function unitsOf(entries) {
        return entries.reduce((sum, entry) => sum + entry.units, 0)
    }

    function gapsOf(entries) {
        return entries.length === 0 ? 0
               : (entries.length - 1 + entries.reduce((sum, entry) => sum + (entry.joins ?? 0), 0))
                 * gap
    }

    // As wide as the widest rows need, or as there is room for. The keys for
    // numbers alone are larger, as they are fewer.
    readonly property real unit: {
        let fits = numbers ? 72 : 56
        const pads = keys.map(padOf).filter(entries => entries.length > 0)
        for (const entries of keys.map(lettersOf)) {
            if (pads.length === 0) {
                fits = Math.min(fits, (room - 20 - gapsOf(entries)) / unitsOf(entries))
                continue
            }
            for (const pad of pads) {
                fits = Math.min(fits, (room - 20 - apart - gapsOf(entries) - gapsOf(pad))
                                      / (unitsOf(entries) + unitsOf(pad)))
            }
        }
        return Math.floor(fits)
    }

    function widthOfKey(entry) {
        return entry.units * unit + (entry.joins ?? 0) * gap
    }

    function widthOf(entries) {
        return entries.length === 0 ? 0 : unitsOf(entries) * unit + gapsOf(entries)
    }

    readonly property real lettersWidth: Math.max(...keys.map(entries => widthOf(lettersOf(entries))))
    readonly property real padWidth: Math.max(...keys.map(entries => widthOf(padOf(entries))))

    // Where the middle of a key is, from the left of the keys.
    function middleOf(entries, at) {
        const entry = entries[at]
        const part = entry.pad ? padOf(entries) : lettersOf(entries)
        let left = entry.pad ? lettersWidth + apart + (padWidth - widthOf(part)) / 2
                             : (lettersWidth - widthOf(part)) / 2
        for (const before of part.slice(0, part.indexOf(entry)))
            left += widthOfKey(before) + gap
        return left + widthOfKey(entry) / 2
    }

    // To the key in the row above or below that lies closest. Above the top row
    // is Auto, when it is in the corner.
    function step(direction) {
        const next = row + direction
        if (next >= keys.length)
            return false
        if (next < 0) {
            if (heads.length === 0)
                return false
            row = -1
            column = 0
            return true
        }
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

    function pressHead(key) {
        switch (key) {
        case "auto": toggleAuto(); break
        case "copy": choosing = false; copyAsked(); break
        case "paste": pasteAsked(); break
        case "deck": deckAsked(); break
        case "select": choose(!choosing); break
        }
    }

    // While choosing, the highlight stays on Select; after, it goes to Copy, if
    // something was chosen.
    function choose(on) {
        choosing = on
        if (!on && heads.includes("copy") && row < 0)
            column = heads.indexOf("copy")
    }

    function press(entry) {
        switch (entry.key) {
        case "shift": shifted = !shifted; break
        case "signs": signs = true; shifted = false; break
        case "letters": signs = false; break
        case "auto": toggleAuto(); break
        case "back": erased(); break
        case "enter": entered(); break
        case "space": typed(" "); break
        default:
            typed(shown(entry))
            shifted = false
        }
    }

    // Saying so when it is turned on, as nothing is seen to happen then.
    function toggleAuto() {
        Prefs.autoKeyboard = !Prefs.autoKeyboard
        if (Prefs.autoKeyboard) {
            Notices.post({ source: "", title: "Keyboard",
                           text: "It will now come up by itself when there is something to write." })
        }
    }

    // Starts at the first letter, or at 1.
    function begin() {
        row = upright && !numbers ? 1 : 0
        column = 0
        forceActiveFocus()
    }

    // When the keys change, the highlight stays on one that is there.
    function settle() {
        if (row >= keys.length)
            row = keys.length - 1
        if (row < 0 && heads.length === 0)
            row = 0
        column = Math.max(0, Math.min(column, (row < 0 ? heads.length : keys[row].length) - 1))
    }

    onLayoutChanged: {
        row = 0
        column = 0
    }
    onKindChanged: {
        signs = false
        shifted = false
        row = 0
        column = 0
    }
    onKeysChanged: settle()
    onHeadsChanged: {
        if (choosing && row < 0)
            column = heads.indexOf("select")
        settle()
    }
    onToolsChanged: choosing = choosing && tools

    implicitWidth: Math.max(lettersWidth + (padWidth > 0 ? apart + padWidth : 0),
                            (corner.visible ? corner.width : 0)
                            + (toolRow.width > 0 ? toolRow.width + gap : 0)) + 20
    implicitHeight: (topRow ? keyHeight + gap : 0)
                    + keys.length * keyHeight + (keys.length - 1) * gap + 20

    Keys.onPressed: event => {
        if (choosing) {
            switch (event.key) {
            case Qt.Key_Left:
            case Qt.Key_Right:
            case Qt.Key_Up:
            case Qt.Key_Down:
                chooseMoved(event.key)
                event.accepted = true
                return
            case Qt.Key_Escape:
                if (!event.isAutoRepeat)
                    choose(false)
                event.accepted = true
                return
            }
        }
        switch (event.key) {
        case Qt.Key_Left:
            column = Math.max(0, column - 1)
            break
        case Qt.Key_Right:
            column = Math.min((row < 0 ? heads.length : keys[row].length) - 1, column + 1)
            break
        case Qt.Key_Up:
            if (row < 0 || !step(-1))
                leftUpwards()
            break
        case Qt.Key_Down:
            if (row < 0) {
                // From Auto in the corner to the right end, else to the left.
                column = heads[column] === "auto" ? keys[0].length - 1 : 0
                row = 0
            } else {
                step(1)
            }
            break
        case Qt.Key_Return:
        case Qt.Key_Enter:
            if (!event.isAutoRepeat) {
                if (row < 0)
                    pressHead(heads[column])
                else
                    press(keys[row][column])
            }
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

    // The same switch as in Settings, small.
    component Switch: Rectangle {
        property bool on: false

        width: 46
        height: 26
        radius: 13
        color: on ? Theme.accent : Theme.edge

        Rectangle {
            x: parent.on ? parent.width - width - 3 : 3
            y: 3
            width: 20
            height: 20
            radius: 10
            color: Theme.panel
        }
    }

    // Auto in the top right corner, on a screen higher than wide.
    Rectangle {
        id: corner

        readonly property bool selected: board.activeFocus && board.row === -1
                                         && board.heads[board.column] === "auto"

        objectName: "keyboardAuto"
        visible: board.heads.includes("auto")
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 10
        width: autoRow.implicitWidth + 36
        height: board.keyHeight
        radius: height / 2
        color: autoArea.containsMouse ? Theme.hover : Theme.panel
        border.color: selected ? Theme.focus : Theme.button
        border.width: selected ? 4 : 2

        Row {
            id: autoRow

            anchors.centerIn: parent
            spacing: 10

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "Auto"
                color: Theme.button
                font.weight: Font.Medium
                font.pixelSize: 18
            }
            Switch {
                anchors.verticalCenter: parent.verticalCenter
                on: board.auto
            }
        }
        MouseArea {
            id: autoArea

            anchors.fill: parent
            hoverEnabled: true
            onClicked: board.toggleAuto()
        }
    }

    // Copy, Paste, On Deck and Select, from the top left, as round as Auto.
    Row {
        id: toolRow

        objectName: "keyboardTools"
        visible: board.tools
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 10
        spacing: board.gap

        Repeater {
            model: board.heads.filter(key => key !== "auto")

            delegate: Rectangle {
                id: tool

                required property string modelData
                readonly property bool selected: board.activeFocus && board.row === -1
                                                 && board.heads[board.column] === modelData

                // Select is filled while the arrows choose.
                readonly property bool on: modelData === "select" && board.choosing

                objectName: "keyboardTool-" + modelData
                width: toolText.implicitWidth + 36
                height: board.keyHeight
                radius: height / 2
                color: on ? Theme.button
                       : toolArea.pressed ? Theme.accentSoft : toolArea.containsMouse ? Theme.hover : Theme.panel
                border.color: selected ? Theme.focus : Theme.button
                border.width: selected ? 4 : 2

                Text {
                    id: toolText

                    anchors.centerIn: parent
                    text: tool.modelData === "copy" ? "Copy"
                          : tool.modelData === "paste" ? "Paste"
                          : tool.modelData === "select" ? "Select" : "On Deck"
                    color: tool.on ? Theme.panel : Theme.button
                    font.weight: Font.Medium
                    font.pixelSize: 18
                }
                MouseArea {
                    id: toolArea

                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: board.pressHead(tool.modelData)
                }
            }
        }
    }

    // The letters, and the numbers to the right of them.
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 10
        spacing: board.apart

        Repeater {
            model: board.padWidth > 0 ? [false, true] : [false]

            delegate: Column {
                id: block

                required property bool modelData

                width: modelData ? board.padWidth : board.lettersWidth
                spacing: board.gap

                Repeater {
                    model: board.keys

                    delegate: Row {
                        id: line

                        required property int index
                        required property var modelData
                        // Where this block's keys start in the row.
                        readonly property int first: block.modelData ? board.lettersOf(modelData).length : 0

                        anchors.horizontalCenter: parent ? parent.horizontalCenter : undefined
                        spacing: board.gap

                        Repeater {
                            model: block.modelData ? board.padOf(line.modelData)
                                                   : board.lettersOf(line.modelData)

                            delegate: Rectangle {
                                id: cap

                                required property int index
                                required property var modelData
                                readonly property int at: line.first + index
                                readonly property bool selected: board.activeFocus
                                                                 && board.row === line.index
                                                                 && board.column === at
                                readonly property bool held: modelData.key === "shift" && board.shifted

                                objectName: "key-" + modelData.key
                                width: board.widthOfKey(modelData)
                                height: board.keyHeight
                                radius: 8
                                color: area.pressed || held ? Theme.accentSoft : Theme.panel
                                border.color: selected ? Theme.focus : held ? Theme.accent : Theme.edge
                                border.width: selected ? 4 : held ? 2 : 1

                                Row {
                                    anchors.centerIn: parent
                                    spacing: 10

                                    Text {
                                        anchors.verticalCenter: parent.verticalCenter
                                        textFormat: Text.PlainText
                                        text: board.shown(cap.modelData)
                                        color: Theme.text
                                        font.pixelSize: cap.modelData.label.length === 1
                                                        ? (board.numbers ? 24 : 20) : 16
                                    }
                                    Switch {
                                        anchors.verticalCenter: parent.verticalCenter
                                        visible: cap.modelData.key === "auto"
                                        on: board.auto
                                    }
                                }
                                MouseArea {
                                    id: area

                                    anchors.fill: parent
                                    onClicked: {
                                        board.row = line.index
                                        board.column = cap.at
                                        board.press(cap.modelData)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
