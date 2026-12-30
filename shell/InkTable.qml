pragma ComponentBehavior: Bound

import QtQuick
import "functions.js" as Functions

// A table in a document in Inks. It works like Cells, with the same functions,
// and lies over a paragraph of its own (Document, inkobjects.h), so that text is
// above it or below it. It is dragged to between other paragraphs.
FocusScope {
    id: table

    // Its paragraph in the document.
    property int anchor: -1
    // How far from the left edge of the sheet, and how far it is being dragged
    // from its paragraph; let go of, it goes between the paragraphs there.
    property real relX: 0
    property real relY: 0
    // The widest the table may be put, from the left edge of the sheet.
    property real room: 900
    property int rows: 3
    property int columns: 3
    // The width of each column, where it is not the usual one.
    property var columnWidths: []
    // What the cells hold when the table is made, each as {row, column, text}.
    property var start: []
    // Which table in the document, for the names that the tests look for.
    property int number: 0

    readonly property int cellWidth: 110
    readonly property int cellHeight: 36
    // The text of a cell is shown larger than usual if it was given a large size.
    readonly property int textRoom: 16
    readonly property int narrowest: 50
    readonly property int widest: 400
    readonly property int mostRows: 99
    readonly property int mostColumns: 26
    // The toolbar is above the table, unless it would not fit there.
    property bool toolsBelow: false

    // The chosen cell, and the corner that several are marked to.
    property int row: 0
    property int column: 0
    property point extent: Qt.point(0, 0)
    property bool editing: false
    readonly property rect selection: Qt.rect(Math.min(column, extent.x), Math.min(row, extent.y),
                                              Math.abs(column - extent.x), Math.abs(row - extent.y))
    readonly property bool multiple: selection.width > 0 || selection.height > 0

    // The formatting of the chosen cell, as bold, italic, underline, alignment,
    // pointSize and family. Not the titles: a cell has none.
    readonly property var look: sheet.revision >= 0 ? sheet.format(row, column) : ({})
    // Told by the page: the toolbar is set on this table, though the keyboard may be
    // in a list of the toolbar for a moment, and a brush is waiting for cells.
    property bool holding: false
    property bool painting: false
    readonly property bool holdsCells: true

    // Marking cells for a function, as in Cells.
    property bool picking: false
    property string pickKey
    property int pickTaps: 0
    // The arrows moved since what is marked was marked: Enter then begins anew there.
    property bool pickMoved: false
    property point pickFrom: Qt.point(0, 0)
    property point pickTo: Qt.point(0, 0)
    readonly property rect picked: Qt.rect(Math.min(pickFrom.x, pickTo.x), Math.min(pickFrom.y, pickTo.y),
                                           Math.abs(pickFrom.x - pickTo.x), Math.abs(pickFrom.y - pickTo.y))
    readonly property string pickedName: pickTaps === 0 ? "" : rangeName(picked)
    // The cell that gets the function.
    property point target: Qt.point(0, 0)

    // What the cells hold changed, or the table was moved or given another size.
    signal edited()
    // The place or the size changed, which the page must have room for.
    signal moved()
    signal functionsRequested(string likely, string current)
    signal sizeRequested()
    // The cells that were marked, or empty if nothing was.
    signal picks(string key, string cells)
    signal removeRequested()
    // To the paragraph above (-1) or below (1), or to where it was let go of.
    signal stepped(int by)
    signal dropped()
    // Cells were chosen with the pointer, or with Enter, while the brush waited.
    signal chosen()

    // Where each row begins, and one more for the end. A row is higher if a cell
    // in it has a large size.
    readonly property var rowTops: {
        const tops = [0]
        if (sheet.revision < 0)
            return tops
        for (let r = 0; r < rows; ++r) {
            let high = cellHeight
            for (let c = 0; c < columns; ++c) {
                const size = sheet.format(r, c).pointSize
                high = Math.max(high, Math.ceil(size * 4 / 3) + textRoom)
            }
            tops.push(tops[r] + high)
        }
        return tops
    }

    width: colX(columns) + 1
    height: rowTops[rows] + 1
    onRelXChanged: moved()
    onRelYChanged: moved()
    onHeightChanged: moved()

    function colWidth(index) {
        return columnWidths[index] ?? cellWidth
    }

    function rowTop(index) {
        return rowTops[Math.min(index, rowTops.length - 1)]
    }

    function rowHeight(index) {
        return rowTop(index + 1) - rowTop(index)
    }

    // Sets how the text looks in the cells that are marked.
    function setFormat(name, value) {
        eachSelected((top, left, bottom, right) => sheet.setFormat(top, left, bottom, right, name, value))
    }

    function toggleStyle(name) {
        setFormat(name, !look[name])
    }

    // Where a column begins, from the left edge of the table.
    function colX(index) {
        let at = 0
        for (let i = 0; i < index; ++i)
            at += colWidth(i)
        return at
    }

    function setWidth(index, wanted) {
        const list = []
        for (let i = 0; i < Math.max(columnWidths.length, index + 1); ++i)
            list.push(colWidth(i))
        list[index] = Math.round(Math.max(narrowest, Math.min(widest, wanted)))
        columnWidths = list
    }

    // Whether the chosen cell has a function.
    readonly property bool hasFunction: sheet.revision >= 0 && !multiple && !editing
                                        && sheet.input(row, column).startsWith("=")

    // Gives the table the size that is nearest to a width and a height in pixels,
    // as when its corner is dragged. What was in cells that go away is kept until
    // let go of, so that the corner can be dragged back.
    function resizeTo(wide, high) {
        let count = 0
        let across = 0
        while (count < mostColumns) {
            const here = colWidth(count)
            if (across + here / 2 > wide)
                break
            across += here
            ++count
        }
        columns = Math.max(1, count)
        let down = 0
        let lines = 0
        while (lines < mostRows) {
            // Rows that are not there yet have the usual height.
            const here = lines < rowTops.length - 1 ? rowHeight(lines) : cellHeight
            if (down + here / 2 > high)
                break
            down += here
            ++lines
        }
        rows = Math.max(1, lines)
    }

    // Empties the cells that lie outside the table, after it was made smaller.
    function trim() {
        if (rows < sheet.rowCount())
            sheet.clear(rows, 0, sheet.rowCount() - 1, sheet.columnCount() - 1)
        if (columns < sheet.columnCount())
            sheet.clear(0, columns, sheet.rowCount() - 1, sheet.columnCount() - 1)
        select(Math.min(row, rows - 1), Math.min(column, columns - 1))
    }

    // From the window where rows and columns are written.
    function resize(newRows, newColumns) {
        finishTyping()
        rows = Math.max(1, Math.min(mostRows, newRows))
        columns = Math.max(1, Math.min(mostColumns, newColumns))
        trim()
        edited()
    }

    // What is saved: the place, the size and what was typed.
    function snapshot() {
        return {
            anchor: anchor,
            x: relX,
            rows: rows,
            columns: columns,
            widths: Array.from({length: columns}, (unused, index) => colWidth(index)),
            cells: sheet.contents().filter(cell => cell.row < rows && cell.column < columns)
        }
    }

    function takeFocus() {
        select(0, 0)
        grid.forceActiveFocus()
    }

    function focusGrid() {
        grid.forceActiveFocus()
    }

    function cellName(atRow, atColumn) {
        return sheet.columnName(atColumn) + (atRow + 1)
    }

    function rangeName(area) {
        const first = cellName(area.y, area.x)
        return area.width > 0 || area.height > 0
                ? first + ":" + cellName(area.y + area.height, area.x + area.width) : first
    }

    // The unbroken run of numbers just above the chosen cell.
    function numbersAbove() {
        let top = row
        while (top > 0 && /^-?\d+([.,]\d+)?$/.test(sheet.display(top - 1, column)))
            --top
        return top === row ? "" : cellName(top, column) + ":" + cellName(row - 1, column)
    }

    function select(toRow, toColumn) {
        finishTyping()
        row = Math.max(0, Math.min(rows - 1, toRow))
        column = Math.max(0, Math.min(columns - 1, toColumn))
        extent = Qt.point(column, row)
    }

    function extend(toRow, toColumn) {
        finishTyping()
        extent = Qt.point(Math.max(0, Math.min(columns - 1, toColumn)),
                          Math.max(0, Math.min(rows - 1, toRow)))
    }

    function eachSelected(action) {
        action(selection.y, selection.x, selection.y + selection.height, selection.x + selection.width)
    }

    function edit(text) {
        editor.text = text ?? sheet.input(row, column)
        editing = true
        editor.forceActiveFocus()
        editor.cursorPosition = editor.length
    }

    function finishTyping() {
        if (editing) {
            editing = false
            sheet.set(row, column, editor.text)
            grid.forceActiveFocus()
        }
    }

    // The table grows when a result is to go beyond it.
    function reach(atRow, atColumn) {
        rows = Math.max(rows, Math.min(mostRows, atRow + 1))
        columns = Math.max(columns, Math.min(mostColumns, atColumn + 1))
    }

    function openFunctions() {
        finishTyping()
        if (!multiple) {
            target = Qt.point(column, row)
            functionsRequested(numbersAbove(), hasFunction ? sheet.input(row, column) : "")
            return
        }
        // Marked cells are offered to the function, and the result goes after
        // them: to the right of a row, else below.
        const area = selection
        const toRight = area.height === 0 && area.x + area.width + 1 < mostColumns
        let atRow = toRight ? area.y : area.y + area.height + 1
        const atColumn = toRight ? area.x + area.width + 1 : area.x
        while (sheet.input(atRow, atColumn) !== "")
            ++atRow
        reach(atRow, atColumn)
        target = Qt.point(atColumn, atRow)
        functionsRequested(rangeName(area), "")
    }

    // Marks the cells for a field of the function, those it has already, such as
    // the numbers above, marked from the start.
    function startPicking(key, cells) {
        pickKey = key
        const area = Functions.areaOf(cells ?? "")
        pickTaps = area ? 2 : 0
        if (area) {
            pickFrom = Qt.point(area.x, area.y)
            pickTo = Qt.point(area.x + area.width, area.y + area.height)
        }
        pickMoved = false
        picking = true
        grid.forceActiveFocus()
    }

    function pickCell(atRow, atColumn) {
        select(atRow, atColumn)
        if (pickTaps !== 1)
            pickFrom = Qt.point(atColumn, atRow)
        pickTo = Qt.point(atColumn, atRow)
        pickTaps = pickTaps === 1 ? 2 : 1
        pickMoved = false
        grid.forceActiveFocus()
    }

    function stopPicking(use) {
        const cells = use ? pickedName : ""
        picking = false
        select(target.y, target.x)
        picks(pickKey, cells)
    }

    function insertFormula(formula) {
        select(target.y, target.x)
        sheet.set(row, column, formula)
        grid.forceActiveFocus()
    }

    // Moves the table, but not out of the sheet.
    function moveTo(atX, atY) {
        relX = Math.max(0, Math.min(Math.max(0, room - width), atX))
        relY = atY
    }

    Component.onCompleted: {
        sheet.fill(start)
        ready = true
    }

    // What the cells hold, for the tests.
    readonly property alias spreadsheet: sheet
    // Set when the cells have been filled, so that filling is not an edit.
    property bool ready: false

    Spreadsheet {
        id: sheet

        objectName: "tableSheet-" + table.number
        onStateChanged: {
            if (table.ready)
                table.edited()
        }
    }

    // Those that let go of the keys: the table is left with Tab or the mouse.
    Item {
        id: grid

        objectName: "table-" + table.number
        anchors.fill: parent
        activeFocusOnTab: true

        Keys.onPressed: event => {
            if (table.picking) {
                // Enter marks the first cell, then the last, then uses them.
                if (event.key === Qt.Key_Escape) {
                    if (!event.isAutoRepeat)
                        table.stopPicking(false)
                } else if (event.key === Qt.Key_Left) {
                    table.pickMoved = true
                    table.select(table.row, table.column - 1)
                } else if (event.key === Qt.Key_Right) {
                    table.pickMoved = true
                    table.select(table.row, table.column + 1)
                } else if (event.key === Qt.Key_Up) {
                    table.pickMoved = true
                    table.select(table.row - 1, table.column)
                } else if (event.key === Qt.Key_Down) {
                    table.pickMoved = true
                    table.select(table.row + 1, table.column)
                } else if (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter) {
                    return
                } else if (!event.isAutoRepeat) {
                    if (table.pickTaps === 2 && !table.pickMoved)
                        table.stopPicking(true)
                    else
                        table.pickCell(table.row, table.column)
                }
                event.accepted = true
                return
            }
            const shift = event.modifiers & Qt.ShiftModifier
            if (event.key === Qt.Key_F3 && shift) {
                table.openFunctions()
            } else if ((event.modifiers & Qt.AltModifier)
                       && (event.key === Qt.Key_Left || event.key === Qt.Key_Right)) {
                // Wider or narrower column, for those without a mouse.
                table.setWidth(table.column, table.colWidth(table.column)
                               + (event.key === Qt.Key_Left ? -10 : 10))
                table.edited()
            } else if (shift && event.key === Qt.Key_Left) {
                table.extend(table.extent.y, table.extent.x - 1)
            } else if (shift && event.key === Qt.Key_Right) {
                table.extend(table.extent.y, table.extent.x + 1)
            } else if (shift && event.key === Qt.Key_Up) {
                table.extend(table.extent.y - 1, table.extent.x)
            } else if (shift && event.key === Qt.Key_Down) {
                table.extend(table.extent.y + 1, table.extent.x)
            } else if (event.matches(StandardKey.Bold)) {
                table.toggleStyle("bold")
            } else if (event.matches(StandardKey.Italic)) {
                table.toggleStyle("italic")
            } else if (event.matches(StandardKey.Underline)) {
                table.toggleStyle("underline")
            } else if (event.matches(StandardKey.Undo)) {
                sheet.undo()
            } else if (event.matches(StandardKey.Redo)) {
                sheet.redo()
            } else if (event.matches(StandardKey.Copy)) {
                table.eachSelected((top, left, bottom, right) => sheet.copy(top, left, bottom, right))
            } else if (event.matches(StandardKey.Paste)) {
                sheet.paste(table.selection.y, table.selection.x)
            } else if (event.key === Qt.Key_Left) {
                table.select(table.row, table.column - 1)
            } else if (event.key === Qt.Key_Right) {
                table.select(table.row, table.column + 1)
            } else if (event.key === Qt.Key_Up) {
                table.select(table.row - 1, table.column)
            } else if (event.key === Qt.Key_Down) {
                table.select(table.row + 1, table.column)
            } else if (event.key === Qt.Key_Tab) {
                // From the last cell on, Tab leaves the table.
                if (table.column < table.columns - 1)
                    table.select(table.row, table.column + 1)
                else if (table.row < table.rows - 1)
                    table.select(table.row + 1, 0)
                else
                    return
            } else if (event.key === Qt.Key_Backtab) {
                if (table.column > 0)
                    table.select(table.row, table.column - 1)
                else if (table.row > 0)
                    table.select(table.row - 1, table.columns - 1)
                else
                    return
            } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                       || event.key === Qt.Key_F2) {
                if (!event.isAutoRepeat) {
                    // With the brush, Enter gives the marked cells the look.
                    if (table.painting && event.key !== Qt.Key_F2)
                        table.chosen()
                    else
                        table.edit()
                }
            } else if (event.key === Qt.Key_Delete || event.key === Qt.Key_Backspace) {
                table.eachSelected((top, left, bottom, right) => sheet.clear(top, left, bottom, right))
            } else if (event.text.length === 1 && event.text >= " "
                       && !(event.modifiers & (Qt.ControlModifier | Qt.MetaModifier))) {
                table.edit(event.text)
            } else {
                return
            }
            event.accepted = true
        }

        Repeater {
            model: table.rows * table.columns

            delegate: Rectangle {
                id: cell

                required property int index
                readonly property int row: Math.floor(index / table.columns)
                readonly property int column: index % table.columns
                // Reading the revision makes it ask again after every edit.
                readonly property string shown: sheet.revision >= 0 ? sheet.display(row, column) : ""
                readonly property bool chosen: row === table.row && column === table.column
                readonly property bool inSelection: table.multiple && !table.picking
                        && column >= table.selection.x && column <= table.selection.x + table.selection.width
                        && row >= table.selection.y && row <= table.selection.y + table.selection.height
                readonly property bool marked: table.picking && table.pickTaps > 0
                        && column >= table.picked.x && column <= table.picked.x + table.picked.width
                        && row >= table.picked.y && row <= table.picked.y + table.picked.height

                objectName: "tableCell-" + table.number + "-" + sheet.columnName(column) + (row + 1)
                x: table.colX(column)
                readonly property var look: sheet.revision >= 0 ? sheet.format(row, column) : ({})

                y: table.rowTop(row)
                width: table.colWidth(column) + 1
                height: table.rowHeight(row) + 1
                color: marked ? Theme.mark : (inSelection || chosen) && (table.activeFocus || table.holding)
                       ? Theme.accentSoft : cell.look.fill ? cell.look.fill : Theme.panel
                border.color: Theme.edge

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: Text.AlignVCenter
                    horizontalAlignment: cell.look.alignment !== 0 ? cell.look.alignment
                            : /^-?\d+([.,]\d+)?$/.test(cell.shown) ? Text.AlignRight : Text.AlignLeft
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: cell.shown
                    color: cell.shown.startsWith("#") && cell.shown === cell.shown.toUpperCase()
                           && cell.shown.length > 2 ? Theme.danger : cell.look.color ? cell.look.color : Theme.text
                    font.family: cell.look.family
                    font.pixelSize: Math.round(cell.look.pointSize * 4 / 3)
                    font.bold: cell.look.bold
                    font.italic: cell.look.italic
                    font.underline: cell.look.underline
                }
                Rectangle {
                    anchors.fill: parent
                    visible: cell.chosen && (table.activeFocus || table.holding)
                    color: "transparent"
                    border.color: Theme.focus
                    border.width: grid.activeFocus || table.editing ? 3 : 1
                }
                // Choose with one tap, type after another.
                TapHandler {
                    id: tap

                    onTapped: {
                        if (table.picking) {
                            table.pickCell(cell.row, cell.column)
                            return
                        }
                        if (tap.point.modifiers & Qt.ShiftModifier) {
                            table.extend(cell.row, cell.column)
                            grid.forceActiveFocus()
                            if (table.painting)
                                table.chosen()
                            return
                        }
                        // The brush gives the look to the cell that is tapped.
                        if (table.painting) {
                            table.select(cell.row, cell.column)
                            grid.forceActiveFocus()
                            table.chosen()
                            return
                        }
                        if (cell.chosen && table.activeFocus && !table.editing && !table.multiple) {
                            table.edit()
                            return
                        }
                        table.select(cell.row, cell.column)
                        grid.forceActiveFocus()
                    }
                }
            }
        }

        // Where a cell is typed in, on top of it.
        Rectangle {
            x: table.colX(table.column)
            y: table.rowTop(table.row)
            width: Math.max(table.colWidth(table.column) + 1, editor.contentWidth + 24)
            height: table.rowHeight(table.row) + 1
            visible: table.editing
            color: Theme.panel
            border.color: Theme.focus
            border.width: 3

            TextInput {
                id: editor

                objectName: "tableEditor-" + table.number
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                verticalAlignment: TextInput.AlignVCenter
                clip: true
                color: Theme.text
                selectionColor: Theme.selection
                selectedTextColor: Theme.text
                selectByMouse: true
                font.family: table.look.family
                font.pixelSize: Math.round(table.look.pointSize * 4 / 3)
                font.bold: table.look.bold
                font.italic: table.look.italic
                font.underline: table.look.underline

                onActiveFocusChanged: {
                    if (!activeFocus && table.editing)
                        table.finishTyping()
                }

                Keys.onPressed: event => {
                    if (event.key === Qt.Key_Escape) {
                        // Leaves the cell as it was.
                        if (!event.isAutoRepeat) {
                            table.editing = false
                            grid.forceActiveFocus()
                        }
                    } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                               || event.key === Qt.Key_Down) {
                        table.select(table.row + 1, table.column)
                    } else if (event.key === Qt.Key_Up) {
                        table.select(table.row - 1, table.column)
                    } else if (event.key === Qt.Key_Tab) {
                        table.select(table.row, table.column + 1)
                    } else if (event.key === Qt.Key_Backtab) {
                        table.select(table.row, table.column - 1)
                    } else {
                        return
                    }
                    event.accepted = true
                }
            }
        }
    }

    // The letters that the functions use above the columns. The edge between two
    // is dragged to change the width.
    Item {
        visible: table.activeFocus
        y: -20

        Repeater {
            model: table.columns

            delegate: Item {
                id: heading

                required property int index

                x: table.colX(index)
                width: table.colWidth(index)
                height: 20

                Text {
                    anchors.fill: parent
                    horizontalAlignment: Text.AlignHCenter
                    text: sheet.columnName(heading.index)
                    color: heading.index >= table.selection.x
                           && heading.index <= table.selection.x + table.selection.width
                           ? Theme.focus : Theme.muted
                    font.pixelSize: 14
                    font.bold: true
                }
                Item {
                    id: grip

                    objectName: "tableGrip-" + table.number + "-" + heading.index
                    x: parent.width - width / 2
                    width: 18
                    height: 24
                    z: 3

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 3
                        height: 16
                        radius: 1.5
                        color: gripHover.hovered ? Theme.focus : Theme.edge
                    }
                    HoverHandler {
                        id: gripHover

                        cursorShape: Qt.SizeHorCursor
                    }
                    DragHandler {
                        property real from

                        target: null
                        yAxis.enabled: false
                        onActiveChanged: {
                            if (active) {
                                table.finishTyping()
                                from = table.colWidth(heading.index)
                            } else {
                                table.edited()
                            }
                        }
                        onTranslationChanged: {
                            if (active)
                                table.setWidth(heading.index, from + translation.x)
                        }
                    }
                }
            }
        }
    }
    Column {
        visible: table.activeFocus
        x: -26
        Repeater {
            model: table.rows

            delegate: Text {
                required property int index

                width: 22
                height: table.rowHeight(index)
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
                text: index + 1
                color: index >= table.selection.y && index <= table.selection.y + table.selection.height
                       ? Theme.focus : Theme.muted
                font.pixelSize: 14
                font.bold: true
            }
        }
    }

    // The corner that is dragged to give the table more or fewer rows and columns.
    Rectangle {
        objectName: "tableCorner-" + table.number
        x: table.width - width / 2 - 2
        y: table.height - height / 2 - 2
        width: 26
        height: 26
        radius: 13
        visible: table.activeFocus && !table.picking
        color: Theme.panel
        border.color: Theme.focus
        border.width: 3
        z: 3

        Rectangle {
            anchors.centerIn: parent
            width: 8
            height: 8
            radius: 1
            color: Theme.focus
        }
        HoverHandler {
            cursorShape: Qt.SizeFDiagCursor
        }
        DragHandler {
            property real fromWidth
            property real fromHeight

            target: null
            onActiveChanged: {
                if (active) {
                    table.finishTyping()
                    fromWidth = table.width
                    fromHeight = table.height
                } else {
                    table.trim()
                    table.edited()
                }
            }
            onTranslationChanged: {
                if (active)
                    table.resizeTo(fromWidth + translation.x, fromHeight + translation.y)
            }
        }
    }

    // The buttons of the chosen table. After the cells, so that Tab comes here
    // from the last one.
    Row {
        id: tools

        // Beside the table where the page has room for them, so that they cover no text;
        // otherwise above it, or below it at the top of what is seen.
        readonly property bool beside: table.relX + table.width + 16 + width <= table.room + 40
        visible: table.activeFocus && !table.picking
        x: beside ? table.width + 16 : 0
        y: beside ? 0 : table.toolsBelow ? table.height + 8 : -tools.height - 24
        spacing: 2
        z: 2

        ToolButton {
            id: moveButton

            objectName: "tableMove-" + table.number
            icon: "images/editor/move.svg"
            // Left and right move it, Shift and an arrow far; up and down past a paragraph.
            Keys.onPressed: event => {
                const step = event.modifiers & Qt.ShiftModifier ? 48 : 12
                if (event.key === Qt.Key_Left) {
                    table.moveTo(table.relX - step, table.relY)
                } else if (event.key === Qt.Key_Right) {
                    table.moveTo(table.relX + step, table.relY)
                } else if (event.key === Qt.Key_Up || event.key === Qt.Key_Down) {
                    table.stepped(event.key === Qt.Key_Up ? -1 : 1)
                    event.accepted = true
                    return
                } else {
                    return
                }
                table.edited()
                event.accepted = true
            }

            handle: true
            ground: table.parent
            property real fromX
            property real fromY
            onDragStarted: {
                table.finishTyping()
                fromX = table.relX
                fromY = table.relY
            }
            onDragged: (across, down) => table.moveTo(fromX + across, fromY + down)
            onDragEnded: {
                table.dropped()
                table.edited()
            }
        }
        ToolButton {
            objectName: "tableFunctions-" + table.number
            text: "fx"
            // Coloured when the chosen cell has a function.
            checked: table.hasFunction
            textFont.pixelSize: 20
            textFont.italic: true
            textFont.bold: true
            onClicked: table.openFunctions()
        }
        ToolButton {
            objectName: "tableSize-" + table.number
            text: "Size"
            textFont.pixelSize: 15
            implicitWidth: 76
            onClicked: {
                table.finishTyping()
                table.sizeRequested()
            }
        }
        ToolButton {
            objectName: "tableRemove-" + table.number
            icon: "images/editor/close.svg"
            onClicked: table.removeRequested()
        }
    }

    // Takes the place of the buttons while cells are being marked.
    Rectangle {
        y: table.toolsBelow ? table.height + 8 : -height - 24
        width: Math.max(table.width, 420)
        height: 52
        radius: 8
        color: Theme.mark
        visible: table.picking
        z: 2

        Text {
            objectName: "tablePicked-" + table.number
            anchors.left: parent.left
            anchors.right: pickButtons.left
            anchors.margins: 14
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideRight
            text: table.pickTaps === 0 ? "Tap the first cell, then the last one"
                                       : "Marked: " + table.pickedName
            color: Theme.text
            font.pixelSize: 16
            font.bold: table.pickTaps > 0
        }
        Row {
            id: pickButtons

            anchors.right: parent.right
            anchors.rightMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            ToolButton {
                objectName: "tablePickCancel-" + table.number
                primary: true
                text: "Cancel"
                implicitHeight: 40
                onClicked: table.stopPicking(false)
            }
            ToolButton {
                objectName: "tablePickDone-" + table.number
                primary: true
                text: "OK"
                implicitHeight: 40
                enabled: table.pickTaps > 0
                onClicked: table.stopPicking(true)
            }
        }
    }
}
