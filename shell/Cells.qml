pragma ComponentBehavior: Bound

import QtQuick
import "functions.js" as Functions

// Cells: a very simple spreadsheet, kept as an XLSX or a CSV file.
FocusScope {
    id: cells

    objectName: "cells"

    required property FolderModel folderModel
    // The file to open, or empty for a new one in newIn.
    property string filePath: ""
    property string newIn: ""
    property bool isNew: false

    // The chosen cell.
    property int row: 0
    property int column: 0
    property bool editing: false
    // Several cells are marked from the chosen one to this corner.
    property point extent: Qt.point(0, 0)
    readonly property rect selection: Qt.rect(Math.min(column, extent.x), Math.min(row, extent.y),
                                              Math.abs(column - extent.x), Math.abs(row - extent.y))
    readonly property bool multiple: selection.width > 0 || selection.height > 0
    readonly property int cellWidth: 120
    readonly property int cellHeight: 40

    // There is no save button, as in Inks.
    readonly property bool unwritten: sheet.modified && !sheet.blank
    // Where the spreadsheet is now, and its name, also after it was renamed: for
    // the list of open apps.
    readonly property string currentPath: sheet.path
    readonly property string documentName: sheet.name
    property string problem: ""
    property bool unreadable: false
    property var lastSaved: null
    property var afterClose: null

    // Marking cells for a function: dragging over them, or a tap on the first cell
    // and one on the last. The arrows moved since what is marked was marked:
    // Enter then begins anew there.
    property bool picking: false
    property string pickKey
    property int pickTaps: 0
    property bool pickMoved: false
    property point pickFrom: Qt.point(0, 0)
    property point pickTo: Qt.point(0, 0)
    readonly property rect picked: Qt.rect(Math.min(pickFrom.x, pickTo.x), Math.min(pickFrom.y, pickTo.y),
                                           Math.abs(pickFrom.x - pickTo.x), Math.abs(pickFrom.y - pickTo.y))
    readonly property string pickedName: pickTaps === 0 ? "" : rangeName(picked)
    // The cell that gets the function.
    property point target: Qt.point(0, 0)

    // The formatting of the chosen cell. A CSV file cannot keep any.
    readonly property var look: sheet.revision >= 0 ? sheet.format(row, column) : ({})
    readonly property bool formattable: !unreadable && sheet.fileType === "xlsx"

    signal closed()
    // The documents of the app that are open, as tabs, {key, name}, with this
    // one's key; in a window of its own (Main.qml, appsApart) the bar in two rows.
    property bool twoRows: false
    property var tabs: []
    property string tabKey: ""
    // Another tab was chosen.
    signal tabChosen(string key)
    // A topic of Settings is wanted, such as "Regional settings" from the tour.
    signal settingsWanted(string topic)

    // Search, under the gear: a column at the left that comes out while it is
    // open. It looks in what the cells show; Next chooses the next cell.
    property bool searching: false
    property var matches: []
    property int matchAt: -1
    // A short press on Esc in the search closes it; held, it goes back as ever.
    property bool escapingSearch: false

    function openSearch() {
        closeSpelling(false)
        searching = true
        finder.start()
        searchFor(finder.text)
    }

    function closeSearch() {
        if (!searching)
            return
        searching = false
        matches = []
        matchAt = -1
        grid.forceActiveFocus()
    }

    function searchFor(text) {
        matches = sheet.find(text)
        // The first from the chosen cell on, row by row.
        const after = matches.findIndex(match => match.row > row || (match.row === row && match.column >= column))
        showMatch(matches.length === 0 ? -1 : after >= 0 ? after : 0)
    }

    function stepMatch(by) {
        if (matches.length > 0)
            showMatch((Math.max(0, matchAt) + by + matches.length) % matches.length)
    }

    function showMatch(index) {
        matchAt = index
        const match = matches[index]
        if (match)
            select(match.row, match.column)
    }

    // What is written changes what is found.
    Connections {
        target: sheet
        enabled: cells.searching

        function onStateChanged() {
            Qt.callLater(cells.refreshSearch)
        }
    }

    function refreshSearch() {
        if (!searching)
            return
        const before = matchAt
        matches = sheet.find(finder.text)
        matchAt = matches.length === 0 ? -1 : Math.min(Math.max(0, before), matches.length - 1)
    }

    // Spelling, under the gear when spell check is on (src/spelling.h), in the same
    // column as Search: one misspelt word at a time, in the cells of text, from the
    // chosen cell on. The word at hand, as {row, column, start, end, word}, or {}.
    property bool spelling: false
    property var misspelt: ({})

    function openSpelling(found) {
        closeSearch()
        finishTyping()
        spelling = true
        showMisspelt(found ?? sheet.nextMisspelt(row, column, 0))
        speller.start()
    }

    // At a cell that was pressed with the right button, or held down.
    function spellAt(atRow, atColumn) {
        if (picking || unreadable)
            return
        const found = sheet.nextMisspelt(atRow, atColumn, 0)
        if (found.word && found.row === atRow && found.column === atColumn)
            openSpelling(found)
    }

    function closeSpelling(focusGrid = true) {
        if (!spelling)
            return
        spelling = false
        misspelt = ({})
        if (focusGrid)
            grid.forceActiveFocus()
    }

    function showMisspelt(found) {
        misspelt = found ?? ({})
        if (misspelt.word)
            select(misspelt.row, misspelt.column)
    }

    // Afterwards, the next misspelt word after it.
    function correctMisspelt(text) {
        const at = misspelt
        const input = sheet.input(at.row, at.column)
        sheet.set(at.row, at.column, input.substring(0, at.start) + text + input.substring(at.end))
        showMisspelt(sheet.nextMisspelt(at.row, at.column, at.start + text.length))
        speller.start()
    }

    function keepMisspelt(always) {
        const at = misspelt
        if (always)
            Spelling.addWord(at.word)
        else
            Spelling.ignore(at.word)
        showMisspelt(sheet.nextMisspelt(at.row, at.column, at.end))
        speller.start()
    }

    Shortcut {
        sequences: [StandardKey.Find]
        enabled: cells.visible && !cells.covered
        onActivated: cells.openSearch()
    }

    Connections {
        target: header.homeButton

        function onCancelled() {
            if (cells.escapingSearch) {
                cells.closeSearch()
                cells.closeSpelling()
            }
            cells.escapingSearch = false
        }
    }

    function setFormat(name, value) {
        if (formattable)
            eachSelected((top, left, bottom, right) => sheet.setFormat(top, left, bottom, right, name, value))
    }

    function toggleStyle(name) {
        setFormat(name, !look[name])
    }

    // Choosing the alignment a cell has gives the usual one back.
    function align(alignment) {
        setFormat("alignment", look.alignment === alignment ? 0 : alignment)
    }

    // After a choice in a drop-down list.
    function backToCells() {
        if (editing)
            editor.forceActiveFocus()
        else
            grid.forceActiveFocus()
    }

    function cellName(atRow, atColumn) {
        return sheet.columnName(atColumn) + (atRow + 1)
    }

    // "B2", or "B2:D5" for more than one cell.
    function rangeName(area) {
        const first = cellName(area.y, area.x)
        return area.width > 0 || area.height > 0
                ? first + ":" + cellName(area.y + area.height, area.x + area.width) : first
    }

    // The unbroken run of numbers just above the chosen cell, such as "B2:B5".
    function numbersAbove() {
        let top = row
        while (top > 0 && /^-?\d+([.,]\d+)?$/.test(sheet.display(top - 1, column)))
            --top
        return top === row ? "" : cellName(top, column) + ":" + cellName(row - 1, column)
    }

    // Whether the chosen cell has a formula.
    readonly property bool hasFunction: sheet.revision >= 0 && !multiple
                                        && sheet.input(row, column).startsWith("=")

    function openFunctions() {
        if (unreadable)
            return
        finishTyping()
        if (!multiple) {
            target = Qt.point(column, row)
            functions.start(numbersAbove(), hasFunction ? sheet.input(row, column) : "")
            return
        }
        // Marked cells are offered to the function, and the result goes after
        // them rather than over one of them: to the right of a row, else below.
        const area = selection
        let toRight = area.height === 0 && area.x + area.width + 1 < sheet.columnCount()
        let atRow = toRight ? area.y : area.y + area.height + 1
        let atColumn = toRight ? area.x + area.width + 1 : area.x
        while (sheet.input(atRow, atColumn) !== "")
            ++atRow
        target = Qt.point(atColumn, atRow)
        functions.start(rangeName(area))
    }

    // Marks the cells for a field of the function, those it has already, such
    // as the numbers above, marked from the start.
    function startPicking(key) {
        pickKey = key
        const area = Functions.areaOf(functions.values[key] ?? "")
        pickTaps = area ? 2 : 0
        if (area) {
            pickFrom = Qt.point(area.x, area.y)
            pickTo = Qt.point(area.x + area.width, area.y + area.height)
        }
        pickMoved = false
        picking = true
        functions.visible = false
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

    // OK, or Cancel. A function that needs nothing more is put in at once.
    function stopPicking(use) {
        const cells = use ? pickedName : ""
        picking = false
        select(target.y, target.x)
        functions.resume(pickKey, cells)
    }

    function insertFormula(formula) {
        functions.visible = false
        select(target.y, target.x)
        sheet.set(row, column, formula)
        grid.forceActiveFocus()
    }

    function select(toRow, toColumn) {
        finishTyping()
        sheet.reach(toRow)
        row = Math.max(0, Math.min(sheet.rowCount() - 1, toRow))
        column = Math.max(0, Math.min(sheet.columnCount() - 1, toColumn))
        extent = Qt.point(column, row)
        refresh()
        table.positionViewAtCell(Qt.point(column, row), TableView.Contain)
    }

    // Marks from the chosen cell to this one.
    function extend(toRow, toColumn) {
        finishTyping()
        sheet.reach(toRow)
        extent = Qt.point(Math.max(0, Math.min(sheet.columnCount() - 1, toColumn)),
                          Math.max(0, Math.min(sheet.rowCount() - 1, toRow)))
        table.positionViewAtCell(extent, TableView.Contain)
    }

    // The cell under a point in the table, as (column, row).
    function cellAt(point) {
        const across = Math.floor((point.x + table.contentX) / cellWidth)
        const down = Math.floor((point.y + table.contentY) / cellHeight)
        return Qt.point(Math.max(0, Math.min(sheet.columnCount() - 1, across)),
                        Math.max(0, Math.min(sheet.rowCount() - 1, down)))
    }

    // Dragging with the mouse marks cells, also while marking for a function.
    function startDrag(from) {
        const cell = cellAt(from)
        if (picking) {
            pickFrom = cell
            pickTo = cell
            pickTaps = 2
            pickMoved = false
        } else {
            select(cell.y, cell.x)
        }
        grid.forceActiveFocus()
    }

    function dragTo(point) {
        const cell = cellAt(point)
        if (picking)
            pickTo = cell
        else if (cell.x !== extent.x || cell.y !== extent.y)
            extend(cell.y, cell.x)
    }

    // Before the handle is dragged, so that it moves the lower right corner.
    function holdTopLeft() {
        finishTyping()
        const area = selection
        extent = Qt.point(area.x + area.width, area.y + area.height)
        row = area.y
        column = area.x
        refresh()
    }

    function eachSelected(action) {
        action(selection.y, selection.x, selection.y + selection.height, selection.x + selection.width)
    }

    // Starts typing in the chosen cell, either over it or in what is there.
    function edit(text) {
        if (unreadable)
            return
        table.positionViewAtCell(Qt.point(column, row), TableView.Contain)
        editor.text = text ?? sheet.input(row, column)
        editing = true
        editor.forceActiveFocus()
        editor.cursorPosition = editor.length
        // What was in the cell is marked at once; the letter typed over it is being written.
        if (text === undefined)
            cellSpelling.settle()
    }

    // Puts what has been typed, in the cell or in the line above, into the cell.
    function finishTyping() {
        if (editing) {
            editing = false
            sheet.set(row, column, editor.text)
            grid.forceActiveFocus()
        } else if (formula.activeFocus) {
            grid.forceActiveFocus()
        }
    }

    function refresh() {
        if (!formula.activeFocus)
            formula.text = sheet.input(row, column)
    }

    function writeText() {
        if (unreadable || !unwritten)
            return true
        const error = sheet.save(sheet.name)
        if (error !== "") {
            problem = error
            return false
        }
        lastSaved = new Date()
        return true
    }

    // Gives the spreadsheet a name and a kind of file, "XLSX" or "CSV". Returns
    // a message if it cannot, otherwise an empty string.
    function renameTo(name, kind) {
        if (unreadable)
            return "The spreadsheet cannot be read, so it cannot be changed."
        finishTyping()
        const old = sheet.path
        let error = ""
        if (name !== sheet.name) {
            error = sheet.save(name)
            if (error !== "")
                return error
        }
        const type = kind.toLowerCase()
        if (type !== sheet.fileType) {
            error = sheet.setFileType(type)
            if (error !== "")
                return error
        }
        if (old !== "" && old !== sheet.path)
            Deck.moved(old, sheet.path)
        problem = ""
        lastSaved = new Date()
        return ""
    }

    function askForName() {
        if (unreadable)
            return
        autosave.stop()
        finishTyping()
        writeText()
        renamer.begin(sheet.name, sheet.fileType.toUpperCase())
    }

    function save() {
        autosave.stop()
        finishTyping()
        const written = writeText()
        if (written && !unreadable)
            problem = ""
        return written
    }

    function requestClose(then) {
        afterClose = then ?? null
        if (save()) {
            finish()
            return
        }
        failed.visible = true
        keep.forceActiveFocus()
    }

    function finish() {
        const then = afterClose
        closed()
        if (then)
            then()
    }

    Component.onCompleted: {
        if (filePath === "") {
            sheet.begin(newIn)
        } else {
            problem = sheet.load(filePath)
            unreadable = problem !== ""
        }
        grid.forceActiveFocus()
        select(0, 0)
        welcome.showIfDue()
    }

    Keys.onPressed: event => {
        if (event.key !== Qt.Key_Escape)
            return
        if (!event.isAutoRepeat) {
            // While marking, Esc only gives up the marking.
            if (picking) {
                stopPicking(false)
            } else {
                // A short press also leaves one cell chosen, and closes the search.
                extent = Qt.point(column, row)
                escapingSearch = searching || spelling
                header.homeButton.startClosing()
                if (escapingSearch)
                    header.homeButton.returnTo = grid
            }
        }
        event.accepted = true
    }

    Shortcut {
        sequences: [StandardKey.Bold]
        enabled: grid.activeFocus || editor.activeFocus
        onActivated: cells.toggleStyle("bold")
    }
    Shortcut {
        sequences: [StandardKey.Italic]
        enabled: grid.activeFocus || editor.activeFocus
        onActivated: cells.toggleStyle("italic")
    }
    Shortcut {
        sequences: [StandardKey.Underline]
        enabled: grid.activeFocus || editor.activeFocus
        onActivated: cells.toggleStyle("underline")
    }

    Spreadsheet {
        id: sheet

        objectName: "spreadsheet"
        onStateChanged: {
            cells.refresh()
            if (modified && !autosave.running)
                autosave.start()
        }
    }

    Timer {
        id: autosave

        interval: 1500
        onTriggered: {
            if (cells.writeText())
                cells.problem = ""
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.page

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    readonly property bool covered: functions.visible || failed.visible || renamer.visible

    DocumentBar {
        id: header

        enabled: !cells.covered
        width: parent.width
        title: "Cells"
        icon: "images/apps/cells.png"
        scenery: "images/scenery/forest.svg"
        homeObjectName: "cellsHomeButton"
        name: sheet.name
        tour: true
        about: true
        onHelpChosen: key => {
            if (key === "tour")
                tour.begin(header.helpButton)
            else if (key === "about")
                aboutSheet.begin(header.helpButton)
        }
        next: fontChoice
        previous: grid
        // Above the toolbar, so that the open list is on top of it.
        z: 10
        onHomeClicked: cells.requestClose()
        onRenameRequested: cells.askForName()
        twoRows: cells.twoRows
        tabs: cells.tabs
        tabKey: cells.tabKey
        onTabChosen: key => cells.tabChosen(key)
        menu: [{ key: "search", label: "Search" }]
              .concat(Spelling.active ? [{ key: "spelling", label: "Spelling" }] : [])
        onMenuChosen: key => {
            if (key === "search")
                cells.openSearch()
            else if (key === "spelling")
                cells.openSpelling()
        }
    }

    component Divider: Item {
        width: 17
        height: 44

        Rectangle {
            x: 8
            y: 4
            width: 1
            height: 36
            color: Theme.line
        }
    }

    component AlignButton: ToolButton {
        property int alignment

        enabled: cells.formattable
        checked: cells.look.alignment === alignment
        onClicked: cells.align(alignment)
    }

    component StyleButton: ToolButton {
        property string style

        enabled: cells.formattable
        textFont.pixelSize: 22
        checked: cells.look[style] === true
        onClicked: cells.toggleStyle(style)
    }

    Flow {
        id: toolbar

        anchors.top: header.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 16
        anchors.topMargin: 14
        spacing: 4
        enabled: !cells.covered && !cells.picking
        z: 5

        Choice {
            id: fontChoice

            objectName: "cellFont"
            width: 180
            enabled: cells.formattable
            options: ["Arial", "Times New Roman", "Courier New"]
            value: cells.look.family
            KeyNavigation.tab: sizeChoice
            KeyNavigation.backtab: header.lastButton
            onChosen: family => {
                cells.setFormat("family", family)
                cells.backToCells()
            }
        }
        Choice {
            id: sizeChoice

            objectName: "cellSize"
            enabled: cells.formattable
            options: [10, 12, 14, 18, 24]
            value: cells.look.pointSize
            KeyNavigation.tab: boldButton
            KeyNavigation.backtab: fontChoice
            onChosen: points => {
                cells.setFormat("pointSize", points)
                cells.backToCells()
            }
        }
        Divider {}
        StyleButton {
            id: boldButton

            objectName: "cellBold"
            style: "bold"
            text: "B"
            textFont.bold: true
            KeyNavigation.tab: italicButton
            KeyNavigation.backtab: sizeChoice
        }
        StyleButton {
            id: italicButton

            objectName: "cellItalic"
            style: "italic"
            text: "I"
            textFont.italic: true
            KeyNavigation.tab: underlineButton
            KeyNavigation.backtab: boldButton
        }
        StyleButton {
            id: underlineButton

            objectName: "cellUnderline"
            style: "underline"
            text: "U"
            textFont.underline: true
            KeyNavigation.tab: colorButton
            KeyNavigation.backtab: italicButton
        }
        ColorChoice {
            id: colorButton

            objectName: "cellTextColor"
            enabled: cells.formattable
            overlay: cells
            value: cells.look.color ?? ""
            KeyNavigation.tab: fillButton
            KeyNavigation.backtab: underlineButton
            onChosen: color => {
                cells.setFormat("color", color)
                cells.backToCells()
            }
        }
        ColorChoice {
            id: fillButton

            objectName: "cellFill"
            kind: "fill"
            enabled: cells.formattable
            overlay: cells
            value: cells.look.fill ?? ""
            KeyNavigation.tab: leftButton
            KeyNavigation.backtab: colorButton
            onChosen: color => {
                cells.setFormat("fill", color)
                cells.backToCells()
            }
        }
        Divider {}
        AlignButton {
            id: leftButton

            objectName: "cellLeft"
            icon: "images/editor/align-left.svg"
            alignment: Qt.AlignLeft
            KeyNavigation.tab: centerButton
            KeyNavigation.backtab: fillButton
        }
        AlignButton {
            id: centerButton

            objectName: "cellCenter"
            icon: "images/editor/align-center.svg"
            alignment: Qt.AlignHCenter
            KeyNavigation.tab: rightButton
            KeyNavigation.backtab: leftButton
        }
        AlignButton {
            id: rightButton

            objectName: "cellRight"
            icon: "images/editor/align-right.svg"
            alignment: Qt.AlignRight
            KeyNavigation.tab: functionsButton
            KeyNavigation.backtab: centerButton
        }
        Divider {}
        ToolButton {
            id: functionsButton

            objectName: "functionsButton"
            text: "fx"
            checked: cells.hasFunction
            textFont.pixelSize: 20
            textFont.italic: true
            textFont.bold: true
            KeyNavigation.tab: undoButton
            KeyNavigation.backtab: rightButton
            onClicked: cells.openFunctions()
        }
        Divider {}
        ToolButton {
            id: undoButton

            objectName: "undoCell"
            icon: "images/editor/undo.svg"
            enabled: sheet.canUndo
            KeyNavigation.tab: redoButton
            KeyNavigation.backtab: functionsButton
            onClicked: {
                cells.finishTyping()
                sheet.undo()
            }
        }
        ToolButton {
            id: redoButton

            objectName: "redoCell"
            icon: "images/editor/redo.svg"
            enabled: sheet.canRedo
            KeyNavigation.tab: formula
            KeyNavigation.backtab: undoButton
            onClicked: {
                cells.finishTyping()
                sheet.redo()
            }
        }
    }

    // The chosen cell and what is in it.
    Item {
        id: line

        anchors.top: toolbar.bottom
        anchors.topMargin: 14
        width: parent.width
        height: 46
        enabled: !cells.covered

        // The chosen cell, or the cells marked, in a field of its own.
        Rectangle {
            id: nameBox

            x: 16
            width: Math.max(104, nameText.implicitWidth + 32)
            height: parent.height
            radius: Theme.fieldRadius
            color: Theme.panel
            border.color: Theme.line
            border.width: 1

            Text {
                id: nameText

                objectName: "cellName"
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                text: sheet.revision >= 0 ? cells.rangeName(cells.selection) : ""
                color: Theme.text
                font.pixelSize: 17
                font.bold: true
            }
        }
        // What is in the chosen cell, after fx: a function or what was typed.
        Rectangle {
            x: nameBox.x + nameBox.width + 12
            width: parent.width - x - 16
            height: parent.height
            radius: Theme.fieldRadius
            color: Theme.panel
            border.color: formula.activeFocus ? Theme.focus : Theme.line
            border.width: formula.activeFocus ? 3 : 1

            Text {
                id: fxSign

                width: 52
                anchors.verticalCenter: parent.verticalCenter
                horizontalAlignment: Text.AlignHCenter
                text: "fx"
                color: Theme.label
                font.pixelSize: 19
                font.italic: true
                font.bold: true
            }
            Rectangle {
                x: fxSign.width
                y: 8
                width: 1
                height: parent.height - 16
                color: Theme.line
            }

            TextInput {
                id: formula

                objectName: "formulaField"
                anchors.fill: parent
                anchors.leftMargin: fxSign.width + 14
                anchors.rightMargin: 14
                verticalAlignment: TextInput.AlignVCenter
                clip: true
                color: Theme.text
                selectionColor: Theme.selection
                selectedTextColor: Theme.text
                selectByMouse: true
                font.pixelSize: 17
                activeFocusOnTab: true
                KeyNavigation.tab: grid
                KeyNavigation.backtab: redoButton
                onEditingFinished: sheet.set(cells.row, cells.column, text)
                onAccepted: grid.forceActiveFocus()
                Keys.onEscapePressed: event => {
                    if (!event.isAutoRepeat) {
                        text = sheet.input(cells.row, cells.column)
                        grid.forceActiveFocus()
                    }
                }
            }
        }
    }

    // Takes the place of the line above while cells are being marked.
    Rectangle {
        anchors.fill: line
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        radius: Theme.fieldRadius
        color: Theme.mark
        visible: cells.picking

        Text {
            objectName: "pickedRange"
            anchors.left: parent.left
            anchors.right: pickButtons.left
            anchors.margins: 14
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideRight
            text: cells.pickTaps === 0 ? "Drag over the cells, then press OK"
                                       : "Marked: " + cells.pickedName
            color: Theme.text
            font.pixelSize: 17
            font.bold: cells.pickTaps > 0
        }
        Row {
            id: pickButtons

            anchors.right: parent.right
            anchors.rightMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            ToolButton {
                objectName: "pickCancel"
                primary: true
                text: "Cancel"
                implicitHeight: 40
                onClicked: cells.stopPicking(false)
            }
            ToolButton {
                objectName: "pickDone"
                primary: true
                text: "OK"
                implicitHeight: 40
                enabled: cells.pickTaps > 0
                onClicked: cells.stopPicking(true)
            }
        }
    }

    SearchPanel {
        id: finder

        anchors.top: line.bottom
        anchors.topMargin: 14
        anchors.bottom: statusBar.top
        anchors.left: parent.left
        anchors.leftMargin: 16
        visible: cells.searching
        enabled: !cells.covered
        width: visible ? Math.min(280, Math.max(250, cells.width * 0.22)) : 0
        count: cells.matches.length
        current: cells.matchAt
        onSearched: text => cells.searchFor(text)
        onStepped: by => cells.stepMatch(by)
        onCloseRequested: cells.closeSearch()
    }

    SpellingPanel {
        id: speller

        anchors.top: finder.top
        anchors.bottom: finder.bottom
        anchors.left: parent.left
        anchors.leftMargin: 16
        visible: cells.spelling
        enabled: !cells.covered
        width: visible ? Math.min(280, Math.max(250, cells.width * 0.22)) : 0
        word: cells.misspelt.word ?? ""
        suggestions: cells.misspelt.word ? Spelling.suggest(cells.misspelt.word) : []
        onReplaced: text => cells.correctMisspelt(text)
        onAdded: cells.keepMisspelt(true)
        onIgnored: cells.keepMisspelt(false)
        onSkipped: {
            cells.showMisspelt(sheet.nextMisspelt(cells.misspelt.row, cells.misspelt.column, cells.misspelt.end))
            speller.start()
        }
        onCloseRequested: cells.closeSpelling()
    }

    Item {
        id: grid

        objectName: "cellGrid"
        anchors.top: line.bottom
        anchors.topMargin: 14
        anchors.bottom: statusBar.top
        anchors.left: cells.searching ? finder.right : cells.spelling ? speller.right : parent.left
        anchors.right: parent.right
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        activeFocusOnTab: true
        enabled: !cells.covered

        readonly property int numberWidth: 56

        Keys.onPressed: event => {
            if (cells.picking) {
                // Enter marks the first cell, then the last, then uses them.
                const arrow = [Qt.Key_Left, Qt.Key_Right, Qt.Key_Up, Qt.Key_Down].includes(event.key)
                if (arrow)
                    cells.pickMoved = true
                if (event.key === Qt.Key_Left)
                    cells.select(cells.row, cells.column - 1)
                else if (event.key === Qt.Key_Right)
                    cells.select(cells.row, cells.column + 1)
                else if (event.key === Qt.Key_Up)
                    cells.select(cells.row - 1, cells.column)
                else if (event.key === Qt.Key_Down)
                    cells.select(cells.row + 1, cells.column)
                else if (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter)
                    return
                else if (!event.isAutoRepeat) {
                    if (cells.pickTaps === 2 && !cells.pickMoved)
                        cells.stopPicking(true)
                    else
                        cells.pickCell(cells.row, cells.column)
                }
                event.accepted = true
                return
            }
            const shift = event.modifiers & Qt.ShiftModifier
            if (event.key === Qt.Key_F3 && shift) {
                cells.openFunctions()
            } else if (shift && event.key === Qt.Key_Left) {
                cells.extend(cells.extent.y, cells.extent.x - 1)
            } else if (shift && event.key === Qt.Key_Right) {
                cells.extend(cells.extent.y, cells.extent.x + 1)
            } else if (shift && event.key === Qt.Key_Up) {
                cells.extend(cells.extent.y - 1, cells.extent.x)
            } else if (shift && event.key === Qt.Key_Down) {
                cells.extend(cells.extent.y + 1, cells.extent.x)
            } else if (event.matches(StandardKey.Undo)) {
                sheet.undo()
            } else if (event.matches(StandardKey.Redo)) {
                sheet.redo()
            } else if (event.matches(StandardKey.Copy)) {
                cells.eachSelected((top, left, bottom, right) => sheet.copy(top, left, bottom, right))
            } else if (event.matches(StandardKey.Paste)) {
                sheet.paste(cells.selection.y, cells.selection.x)
            } else if (event.key === Qt.Key_Left) {
                cells.select(cells.row, cells.column - 1)
            } else if (event.key === Qt.Key_Right || event.key === Qt.Key_Tab) {
                cells.select(cells.row, cells.column + 1)
            } else if (event.key === Qt.Key_Backtab) {
                // Out of the grid from the first column.
                if (cells.column === 0)
                    formula.forceActiveFocus()
                else
                    cells.select(cells.row, cells.column - 1)
            } else if (event.key === Qt.Key_Up) {
                cells.select(cells.row - 1, cells.column)
            } else if (event.key === Qt.Key_Down) {
                cells.select(cells.row + 1, cells.column)
            } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                       || event.key === Qt.Key_F2) {
                if (!event.isAutoRepeat)
                    cells.edit()
            } else if (event.key === Qt.Key_Delete || event.key === Qt.Key_Backspace) {
                cells.eachSelected((top, left, bottom, right) => sheet.clear(top, left, bottom, right))
            } else if (event.text.length === 1 && event.text >= " "
                       && !(event.modifiers & (Qt.ControlModifier | Qt.MetaModifier))) {
                cells.edit(event.text)
            } else {
                return
            }
            event.accepted = true
        }

        Rectangle {
            width: grid.numberWidth
            height: cells.cellHeight
            color: Theme.hover
            border.color: Theme.gridLine
        }

        // The letters above the columns.
        ListView {
            x: grid.numberWidth
            width: table.width
            height: cells.cellHeight
            orientation: ListView.Horizontal
            interactive: false
            clip: true
            model: Math.max(0, table.columns)
            contentX: table.contentX

            delegate: Rectangle {
                required property int index

                readonly property bool chosen: index >= cells.selection.x
                                               && index <= cells.selection.x + cells.selection.width

                width: cells.cellWidth
                height: cells.cellHeight
                color: chosen ? Theme.headerChosen : Theme.hover
                border.color: Theme.gridLine

                Text {
                    anchors.centerIn: parent
                    text: sheet.columnName(parent.index)
                    color: parent.chosen ? Theme.text : Theme.label
                    font.pixelSize: 15
                    font.weight: parent.chosen ? Font.Bold : Font.DemiBold
                }
            }
        }

        // The numbers beside the rows.
        ListView {
            y: cells.cellHeight
            width: grid.numberWidth
            height: table.height
            interactive: false
            clip: true
            model: Math.max(0, table.rows)
            contentY: table.contentY

            delegate: Rectangle {
                required property int index

                readonly property bool chosen: index >= cells.selection.y
                                               && index <= cells.selection.y + cells.selection.height

                width: grid.numberWidth
                height: cells.cellHeight
                color: chosen ? Theme.headerChosen : Theme.hover
                border.color: Theme.gridLine

                Text {
                    anchors.centerIn: parent
                    text: parent.index + 1
                    color: parent.chosen ? Theme.text : Theme.label
                    font.pixelSize: 15
                    font.weight: parent.chosen ? Font.Bold : Font.DemiBold
                }
            }
        }

        TableView {
            id: table

            x: grid.numberWidth
            y: cells.cellHeight
            width: grid.width - x
            height: grid.height - y
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            keyNavigationEnabled: false
            pointerNavigationEnabled: false
            model: sheet

            delegate: Rectangle {
                id: cell

                required property int row
                required property int column
                required property string display
                required property string input
                required property bool isNumber
                required property bool isError
                required property bool bold
                required property bool italic
                required property bool underline
                required property int alignment
                required property int pointSize
                required property string family
                required property string textColor
                required property string fillColor
                readonly property bool chosen: row === cells.row && column === cells.column
                readonly property bool inSelection: cells.multiple && !cells.picking
                        && column >= cells.selection.x && column <= cells.selection.x + cells.selection.width
                        && row >= cells.selection.y && row <= cells.selection.y + cells.selection.height
                readonly property bool marked: cells.picking && cells.pickTaps > 0
                        && column >= cells.picked.x && column <= cells.picked.x + cells.picked.width
                        && row >= cells.picked.y && row <= cells.picked.y + cells.picked.height

                objectName: "cell-" + sheet.columnName(column) + (row + 1)
                implicitWidth: cells.cellWidth
                implicitHeight: cells.cellHeight
                // The misspelt words in a cell of text, each {start, end}, which get a
                // wavy line; not in numbers or formulas (Spreadsheet::spellChecked).
                readonly property var spellMarks: Spelling.active && !isNumber && !isError
                        && input !== "" && input === display && !input.startsWith("=")
                        ? Spelling.misspeltIn(input) : []

                color: marked ? Theme.mark : inSelection || chosen ? Theme.accentSoft
                       : fillColor !== "" ? fillColor : Theme.panel
                border.color: Theme.gridLine

                Text {
                    id: label

                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: Text.AlignVCenter
                    horizontalAlignment: cell.alignment !== 0 ? cell.alignment
                            : cell.isNumber ? Text.AlignRight : Text.AlignLeft
                    elide: Text.ElideRight
                    text: cell.display
                    color: cell.isError ? Theme.danger : cell.textColor !== "" ? cell.textColor : Theme.text
                    font.family: cell.family
                    font.pixelSize: Math.round(cell.pointSize * 4 / 3)
                    font.bold: cell.bold
                    font.italic: cell.italic
                    font.underline: cell.underline
                }
                // A red wavy line under each misspelt word that is seen, measured from
                // where the text begins in the cell.
                Repeater {
                    model: cell.spellMarks

                    delegate: Image {
                        id: wave

                        required property var modelData
                        readonly property real shift: label.horizontalAlignment === Text.AlignRight
                                ? label.width - label.contentWidth
                                : label.horizontalAlignment === Text.AlignHCenter
                                  ? (label.width - label.contentWidth) / 2 : 0

                        objectName: "spellCell-" + sheet.columnName(cell.column) + (cell.row + 1)
                                    + "-" + modelData.start
                        // Not where the text is cut short.
                        visible: label.truncated ? x + width <= label.x + label.width - 12 : true
                        x: label.x + shift + before.advanceWidth
                        y: label.y + (label.height + label.contentHeight) / 2 - 3
                        width: word.advanceWidth
                        height: 4
                        source: "images/spell-wave.svg"
                        sourceSize: Qt.size(6, 4)
                        fillMode: Image.Tile
                        horizontalAlignment: Image.AlignLeft

                        TextMetrics {
                            id: before

                            font: label.font
                            text: cell.input.substring(0, wave.modelData.start)
                        }
                        TextMetrics {
                            id: word

                            font: label.font
                            text: cell.input.substring(wave.modelData.start, wave.modelData.end)
                        }
                    }
                }
                Rectangle {
                    anchors.fill: parent
                    visible: cell.chosen
                    color: "transparent"
                    border.color: Theme.focus
                    border.width: grid.activeFocus || cells.editing ? 3 : 1
                }
                // A misspelt word pressed with the right button, or the cell held down,
                // opens Spelling there.
                TapHandler {
                    acceptedButtons: Qt.RightButton
                    onTapped: cells.spellAt(cell.row, cell.column)
                }
                // Choose with one tap, type after another.
                TapHandler {
                    id: tap

                    onLongPressed: cells.spellAt(cell.row, cell.column)

                    onTapped: {
                        if (cells.picking) {
                            cells.pickCell(cell.row, cell.column)
                            return
                        }
                        if (tap.point.modifiers & Qt.ShiftModifier) {
                            cells.extend(cell.row, cell.column)
                            grid.forceActiveFocus()
                            return
                        }
                        if (cell.chosen && !cells.editing && !cells.multiple) {
                            cells.edit()
                            return
                        }
                        cells.select(cell.row, cell.column)
                        grid.forceActiveFocus()
                    }
                }
            }
        }

        // Over the table, without blocking it: dragging with a mouse marks
        // cells, and the dot in the corner does the same for a finger.
        Item {
            id: marking

            x: table.x
            y: table.y
            width: table.width
            height: table.height
            clip: true

            DragHandler {
                target: null
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                grabPermissions: PointerHandler.CanTakeOverFromAnything
                enabled: !cells.editing
                onActiveChanged: {
                    if (active)
                        cells.startDrag(centroid.pressPosition)
                }
                onCentroidChanged: {
                    if (active)
                        cells.dragTo(centroid.position)
                }
            }

            Rectangle {
                x: cells.selection.x * cells.cellWidth - table.contentX
                y: cells.selection.y * cells.cellHeight - table.contentY
                width: (cells.selection.width + 1) * cells.cellWidth
                height: (cells.selection.height + 1) * cells.cellHeight
                visible: cells.multiple && !cells.picking
                color: "transparent"
                border.color: Theme.focus
                border.width: 2
            }

            Item {
                objectName: "selectionHandle"
                x: (cells.selection.x + cells.selection.width + 1) * cells.cellWidth
                   - table.contentX - width / 2
                y: (cells.selection.y + cells.selection.height + 1) * cells.cellHeight
                   - table.contentY - height / 2
                width: 32
                height: 32
                visible: !cells.editing && !cells.picking

                Rectangle {
                    anchors.centerIn: parent
                    width: 14
                    height: 14
                    radius: 7
                    color: Theme.focus
                    border.color: Theme.panel
                    border.width: 2
                }
                MouseArea {
                    anchors.fill: parent
                    // The table must not scroll instead.
                    preventStealing: true
                    onPressed: cells.holdTopLeft()
                    onPositionChanged: mouse => cells.dragTo(mapToItem(marking, mouse.x, mouse.y))
                }
            }
        }

        // Where a cell is typed in, on top of it.
        Item {
            x: table.x
            y: table.y
            width: table.width
            height: table.height
            clip: true

            Rectangle {
                x: cells.column * cells.cellWidth - table.contentX
                y: cells.row * cells.cellHeight - table.contentY
                width: Math.max(cells.cellWidth, editor.contentWidth + 24)
                height: cells.cellHeight
                visible: cells.editing
                color: Theme.panel
                border.color: Theme.focus
                border.width: 3

                TextInput {
                    id: editor

                    objectName: "cellEditor"
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: TextInput.AlignVCenter
                    clip: true
                    color: Theme.text
                    selectionColor: Theme.selection
                    selectedTextColor: Theme.text
                    selectByMouse: true
                    font.family: cells.look.family
                    font.pixelSize: Math.round(cells.look.pointSize * 4 / 3)
                    font.bold: cells.look.bold
                    font.italic: cells.look.italic
                    font.underline: cells.look.underline

                    onActiveFocusChanged: {
                        if (!activeFocus && cells.editing)
                            cells.finishTyping()
                    }

                    SpellLines {
                        id: cellSpelling

                        field: editor
                        visible: cells.editing && !editor.text.startsWith("=")
                    }

                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Escape) {
                            // Leaves the cell as it was.
                            if (!event.isAutoRepeat) {
                                cells.editing = false
                                grid.forceActiveFocus()
                            }
                        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                                   || event.key === Qt.Key_Down) {
                            cells.select(cells.row + 1, cells.column)
                        } else if (event.key === Qt.Key_Up) {
                            cells.select(cells.row - 1, cells.column)
                        } else if (event.key === Qt.Key_Tab) {
                            cells.select(cells.row, cells.column + 1)
                        } else if (event.key === Qt.Key_Backtab) {
                            cells.select(cells.row, cells.column - 1)
                        } else {
                            return
                        }
                        event.accepted = true
                    }
                }
            }
        }

        // The sheet has round outer corners and a soft edge, as the cards do.
        CornerCaps {
            radius: 12
            color: Theme.page
        }
        Rectangle {
            anchors.fill: parent
            radius: 12
            color: "transparent"
            border.color: Theme.line
        }
    }

    Item {
        id: statusBar

        anchors.bottom: parent.bottom
        width: parent.width
        height: 44

        Text {
            x: 24
            anchors.verticalCenter: parent.verticalCenter
            objectName: "cellHint"
            text: sheet.notice !== "" ? sheet.notice
                  : sheet.fileType === "csv" ? "CSV keeps no formatting. Change it to XLSX with the pencil to format cells"
                  : "Press fx for a function, or start a cell with = as in =A1+A2"
            color: Theme.label
            font.pixelSize: 15
        }
        Text {
            objectName: "saveStatus"
            anchors.right: parent.right
            anchors.rightMargin: 24
            anchors.verticalCenter: parent.verticalCenter
            text: cells.problem !== "" ? cells.problem
                  : cells.unwritten ? "Saving…"
                  : cells.lastSaved ? "Saved " + cells.lastSaved.toLocaleString(Qt.locale("en_GB"), "d MMM HH:mm")
                                    : "Saved automatically"
            color: cells.problem !== "" ? Theme.danger : Theme.label
            font.pixelSize: 15
        }
    }

    FunctionWindow {
        id: functions

        onDismissed: {
            functions.visible = false
            grid.forceActiveFocus()
        }
        onInserted: formula => cells.insertFormula(formula)
        onPickRequested: key => cells.startPicking(key)
    }

    // Only shown if writing the file fails, so that nothing is lost unnoticed.
    Sheet {
        id: failed

        title: "The spreadsheet could not be saved"
        panelHeight: 210
        onDismissed: {
            failed.visible = false
            grid.forceActiveFocus()
        }

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: cells.problem
            color: Theme.muted
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: discard

                text: "Close without saving"
                KeyNavigation.tab: keep
                KeyNavigation.backtab: keep
                onClicked: cells.finish()
            }
            BarButton {
                id: keep

                text: "Keep editing"
                KeyNavigation.tab: discard
                KeyNavigation.backtab: discard
                onClicked: {
                    failed.visible = false
                    grid.forceActiveFocus()
                }
            }
        }
    }

    RenameSheet {
        id: renamer

        noun: "spreadsheet"
        root: cells.folderModel.documentsPath
        folder: sheet.path === "" ? root : cells.folderModel.parentOf(sheet.path)
        kinds: ["XLSX", "CSV"]
        losses: ({CSV: sheet.formatted
                  ? "CSV keeps no formatting. Fonts, bold, italic, underline and alignment are removed, and the XLSX file is moved to the trash."
                  : ""})
        onChosen: (name, kind) => {
            const error = cells.renameTo(name, kind)
            if (error !== "")
                problem = error
            else
                visible = false
        }
        onVisibleChanged: {
            if (!visible)
                grid.forceActiveFocus()
        }
    }

    // Take a tour, under the ?: cells and functions, formatting, search and spelling,
    // and the kinds of file.
    Tour {
        id: tour

        objectName: "cellsTour"
        steps: [
            { target: null, title: "Cells", pictures: ["images/apps/cells.png"],
              text: "A spreadsheet for budgets, lists and sums, with what you need most. "
                    + "Your work is saved automatically." },
            { target: line, title: "Cells and formulas",
              text: "The chosen cell is named here, with what it holds. Write a number or text, "
                    + "or start with = to calculate, as in =A1+A2." },
            { target: functionsButton, title: "Functions", sample: sampleSum,
              text: "fx lists functions such as SUM, AVERAGE and IF. Choose one, then drag over "
                    + "the cells it should use." },
            { target: [fontChoice, rightButton], title: "Formatting",
              text: "Font, size, bold, colours and alignment for the chosen cells. XLSX files "
                    + "keep the formatting; CSV files keep only what the cells hold." },
            { target: header.menuButton, title: "Search and spelling", sample: sampleSpelling,
              link: "Add a spell check language",
              follow: () => cells.settingsWanted("Regional settings"),
              text: "Under the gear. Search finds what the cells show. Spelling goes through "
                    + "words that may be misspelt: they have a wavy line, and a right-click or a "
                    + "long press on one shows suggestions." },
            { target: header.renameButton, title: "Kind of file",
              text: "The pencil changes the name and the kind of file. CSV is only what the "
                    + "cells hold, and opens in any program." },
            { target: header.helpButton, title: "Help",
              text: "Take this tour again from here whenever you like." }
        ]
    }

    // A made-up sum in the tour, as the cells look.
    Component {
        id: sampleSum

        Grid {
            columns: 2
            spacing: -1

            Repeater {
                model: ["Rent", "650", "Food", "320", "Travel", "85", "Total", "1055"]

                delegate: Rectangle {
                    id: sampleCell

                    required property string modelData
                    required property int index

                    readonly property bool total: index >= 6

                    width: index % 2 === 0 ? 120 : 150
                    height: 34
                    color: total && index % 2 === 1 ? Theme.accentSoft : Theme.panel
                    border.color: total && index % 2 === 1 ? Theme.accent : Theme.gridLine
                    border.width: total && index % 2 === 1 ? 2 : 1

                    Text {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: sampleCell.index % 2 === 1 ? Text.AlignRight : Text.AlignLeft
                        text: sampleCell.modelData
                        color: Theme.text
                        font.pixelSize: 16
                        font.bold: sampleCell.total
                    }
                }
            }
        }
    }

    // A made-up cell in the tour, with a word marked as misspelt.
    Component {
        id: sampleSpelling

        Row {
            spacing: 5

            Text {
                text: "Monthly"
                color: Theme.text
                font.pixelSize: 18
            }
            Text {
                id: wrongWord

                text: "bugdet"
                color: Theme.text
                font.pixelSize: 18

                Image {
                    y: wrongWord.baselineOffset + 3
                    width: wrongWord.width
                    height: 4
                    source: "images/spell-wave.svg"
                    sourceSize: Qt.size(6, 4)
                    fillMode: Image.Tile
                    horizontalAlignment: Image.AlignLeft
                }
            }
        }
    }

    // About Cells, from the ?.
    AboutSheet {
        id: aboutSheet

        app: "Cells"
        picture: "images/welcome/cells-about.jpg"
        text: "A spreadsheet for budgets, lists and sums. It opens and saves Excel "
              + "workbooks (XLSX) and CSV files, and saves your work automatically."
    }

    // As Cells is started, until it is turned off.
    Welcome {
        id: welcome

        objectName: "cellsWelcome"
        picture: "images/welcome/cells.jpg"
        app: "cells"
        onTourWanted: tour.begin(grid)
        onDismissed: grid.forceActiveFocus()
    }
}
