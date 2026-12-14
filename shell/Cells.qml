pragma ComponentBehavior: Bound

import QtQuick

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
    property string problem: ""
    property bool unreadable: false
    property var lastSaved: null
    property var afterClose: null

    // Marking cells for a function: a tap on the first cell and one on the last.
    property bool picking: false
    property string pickKey
    property int pickTaps: 0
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
    signal folderRequested(string path)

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

    function chooseFileType(type) {
        finishTyping()
        if (type === "csv" && sheet.formatted) {
            losing.visible = true
            keepXlsx.forceActiveFocus()
            return
        }
        setFileType(type)
    }

    function setFileType(type) {
        losing.visible = false
        grid.forceActiveFocus()
        if (unreadable || !save())
            return
        const old = sheet.path
        const error = sheet.setFileType(type)
        problem = error
        if (sheet.path === old)
            return
        Deck.moved(old, sheet.path)
        lastSaved = new Date()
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

    function openFunctions() {
        if (unreadable)
            return
        finishTyping()
        if (!multiple) {
            target = Qt.point(column, row)
            functions.start(numbersAbove())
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

    function startPicking(key) {
        pickKey = key
        pickTaps = 0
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
        grid.forceActiveFocus()
    }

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

    function rename() {
        if (unreadable || header.nameField.text === sheet.name)
            return true
        const old = sheet.path
        const error = sheet.save(header.nameField.text)
        problem = error
        if (error !== "")
            return false
        if (old !== "")
            Deck.moved(old, sheet.path)
        header.nameField.text = sheet.name
        lastSaved = new Date()
        return true
    }

    function save() {
        autosave.stop()
        finishTyping()
        const named = rename()
        const written = writeText()
        if (named && written && !unreadable)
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

    function showFolder(path) {
        if (save())
            folderRequested(path)
    }

    Component.onCompleted: {
        if (filePath === "") {
            sheet.begin(newIn)
        } else {
            problem = sheet.load(filePath)
            unreadable = problem !== ""
        }
        header.nameField.text = sheet.name
        grid.forceActiveFocus()
        select(0, 0)
    }

    Keys.onPressed: event => {
        if (event.key !== Qt.Key_Escape)
            return
        if (!event.isAutoRepeat) {
            // While marking, Esc only gives up the marking.
            if (picking) {
                stopPicking(false)
            } else {
                // A short press also leaves one cell chosen.
                extent = Qt.point(column, row)
                header.homeButton.startClosing()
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
            if (cells.writeText() && header.nameField.text === sheet.name)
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

    readonly property bool covered: functions.visible || failed.visible || losing.visible

    DocumentBar {
        id: header

        enabled: !cells.covered
        width: parent.width
        title: "Cells"
        icon: "images/apps/cells.svg"
        homeObjectName: "cellsHomeButton"
        root: cells.folderModel.documentsPath
        folder: sheet.path === "" ? root : cells.folderModel.parentOf(sheet.path)
        next: fileChoice
        previous: grid
        // Above the toolbar, so that the open list is on top of it.
        z: 10
        // The kind of file the spreadsheet is kept as.
        trailing: Choice {
            id: fileChoice

            objectName: "fileType"
            width: 110
            enabled: !cells.unreadable
            options: ["XLSX", "CSV"]
            value: sheet.fileType.toUpperCase()
            KeyNavigation.tab: fontChoice
            KeyNavigation.backtab: header.nameField
            onChosen: type => cells.chooseFileType(type.toLowerCase())
        }
        onHomeClicked: cells.requestClose()
        onFolderChosen: folderPath => cells.showFolder(folderPath)
        onNameDone: cells.rename()
        onNameAccepted: {
            if (cells.rename())
                grid.forceActiveFocus()
        }
    }

    component Divider: Item {
        width: 13
        height: 44

        Rectangle {
            x: 6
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
        anchors.margins: 12
        anchors.topMargin: 8
        spacing: 2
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
            KeyNavigation.backtab: fileChoice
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
            KeyNavigation.tab: leftButton
            KeyNavigation.backtab: italicButton
        }
        Divider {}
        AlignButton {
            id: leftButton

            objectName: "cellLeft"
            icon: "images/editor/align-left.svg"
            alignment: Qt.AlignLeft
            KeyNavigation.tab: centerButton
            KeyNavigation.backtab: underlineButton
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
        anchors.topMargin: 8
        width: parent.width
        height: 48
        enabled: !cells.covered

        Text {
            objectName: "cellName"
            x: 12
            width: 84
            anchors.verticalCenter: parent.verticalCenter
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: sheet.revision >= 0 ? cells.rangeName(cells.selection) : ""
            color: Theme.text
            font.pixelSize: 16
            font.bold: true
        }
        Rectangle {
            x: 104
            width: parent.width - x - 12
            height: parent.height
            radius: 8
            color: Theme.panel
            border.color: formula.activeFocus ? Theme.focus : Theme.edge
            border.width: formula.activeFocus ? 3 : 1

            TextInput {
                id: formula

                objectName: "formulaField"
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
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
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        radius: 8
        color: Theme.mark
        visible: cells.picking

        Text {
            objectName: "pickedRange"
            anchors.left: parent.left
            anchors.right: pickButtons.left
            anchors.margins: 14
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideRight
            text: cells.pickTaps === 0 ? "Tap the first cell, then the last one"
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
                text: "Use these"
                implicitHeight: 40
                enabled: cells.pickTaps > 0
                onClicked: cells.stopPicking(true)
            }
        }
    }

    Item {
        id: grid

        objectName: "cellGrid"
        anchors.top: line.bottom
        anchors.topMargin: 8
        anchors.bottom: statusBar.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        activeFocusOnTab: true
        enabled: !cells.covered

        readonly property int numberWidth: 56

        Keys.onPressed: event => {
            if (cells.picking) {
                // Enter marks the first cell, then the last, then uses them.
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
                    if (cells.pickTaps === 2)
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

                width: cells.cellWidth
                height: cells.cellHeight
                color: index >= cells.selection.x && index <= cells.selection.x + cells.selection.width
                       ? Theme.selection : Theme.hover
                border.color: Theme.line

                Text {
                    anchors.centerIn: parent
                    text: sheet.columnName(parent.index)
                    color: Theme.label
                    font.pixelSize: 15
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

                width: grid.numberWidth
                height: cells.cellHeight
                color: index >= cells.selection.y && index <= cells.selection.y + cells.selection.height
                       ? Theme.selection : Theme.hover
                border.color: Theme.line

                Text {
                    anchors.centerIn: parent
                    text: parent.index + 1
                    color: Theme.label
                    font.pixelSize: 15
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
                required property bool isNumber
                required property bool isError
                required property bool bold
                required property bool italic
                required property bool underline
                required property int alignment
                required property int pointSize
                required property string family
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
                color: marked ? Theme.mark : inSelection || chosen ? Theme.accentSoft : Theme.panel
                border.color: Theme.line

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: Text.AlignVCenter
                    horizontalAlignment: cell.alignment !== 0 ? cell.alignment
                            : cell.isNumber ? Text.AlignRight : Text.AlignLeft
                    elide: Text.ElideRight
                    text: cell.display
                    color: cell.isError ? Theme.danger : Theme.text
                    font.family: cell.family
                    font.pixelSize: Math.round(cell.pointSize * 4 / 3)
                    font.bold: cell.bold
                    font.italic: cell.italic
                    font.underline: cell.underline
                }
                Rectangle {
                    anchors.fill: parent
                    visible: cell.chosen
                    color: "transparent"
                    border.color: Theme.focus
                    border.width: grid.activeFocus || cells.editing ? 3 : 1
                }
                // Choose with one tap, type after another.
                TapHandler {
                    id: tap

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
                  : sheet.fileType === "csv" ? "CSV keeps no formatting. Choose XLSX to format cells"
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

    // Asked before formatting is thrown away.
    Sheet {
        id: losing

        objectName: "csvWarning"
        title: "CSV cannot keep formatting"
        panelHeight: 230
        onDismissed: {
            losing.visible = false
            grid.forceActiveFocus()
        }

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Fonts, bold, italic, underline and alignment are removed. "
                  + "The XLSX file is kept in Diggy's trash."
            color: Theme.muted
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: keepXlsx

                objectName: "keepXlsx"
                text: "Keep XLSX"
                KeyNavigation.tab: saveCsv
                KeyNavigation.backtab: saveCsv
                onClicked: {
                    losing.visible = false
                    grid.forceActiveFocus()
                }
            }
            BarButton {
                id: saveCsv

                objectName: "saveCsv"
                text: "Change to CSV"
                KeyNavigation.tab: keepXlsx
                KeyNavigation.backtab: keepXlsx
                onClicked: cells.setFileType("csv")
            }
        }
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
}
