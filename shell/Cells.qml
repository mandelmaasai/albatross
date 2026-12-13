pragma ComponentBehavior: Bound

import QtQuick

// Cells: a very simple spreadsheet, kept as a CSV file.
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
    readonly property string pickedName: pickTaps === 0 ? ""
            : cellName(picked.y, picked.x) + (picked.width > 0 || picked.height > 0
                    ? ":" + cellName(picked.y + picked.height, picked.x + picked.width) : "")
    // The cell that gets the function.
    property point target: Qt.point(0, 0)

    signal closed()
    signal folderRequested(string path)

    function cellName(atRow, atColumn) {
        return sheet.columnName(atColumn) + (atRow + 1)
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
        target = Qt.point(column, row)
        functions.start(numbersAbove())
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
        refresh()
        table.positionViewAtCell(Qt.point(column, row), TableView.Contain)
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
            if (picking)
                stopPicking(false)
            else
                header.homeButton.startClosing()
        }
        event.accepted = true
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
        color: "#f3f6fe"

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    DocumentBar {
        id: header

        width: parent.width
        title: "Cells"
        icon: "images/apps/cells.svg"
        homeObjectName: "cellsHomeButton"
        root: cells.folderModel.documentsPath
        folder: sheet.path === "" ? root : cells.folderModel.parentOf(sheet.path)
        next: functionsButton
        previous: grid
        onHomeClicked: cells.requestClose()
        onFolderChosen: folderPath => cells.showFolder(folderPath)
        onNameDone: cells.rename()
        onNameAccepted: {
            if (cells.rename())
                grid.forceActiveFocus()
        }
    }

    // The chosen cell and what is in it, then undo and redo.
    Item {
        id: line

        anchors.top: header.bottom
        anchors.topMargin: 8
        width: parent.width
        height: 48

        Text {
            x: 12
            width: 56
            anchors.verticalCenter: parent.verticalCenter
            horizontalAlignment: Text.AlignHCenter
            text: sheet.columnName(cells.column) + (cells.row + 1)
            color: "#10182e"
            font.pixelSize: 17
            font.bold: true
        }
        ToolButton {
            id: functionsButton

            objectName: "functionsButton"
            x: 76
            anchors.verticalCenter: parent.verticalCenter
            text: "fx"
            textFont.pixelSize: 20
            textFont.italic: true
            textFont.bold: true
            KeyNavigation.tab: formula
            KeyNavigation.backtab: header.nameField
            onClicked: cells.openFunctions()
        }
        Rectangle {
            x: 128
            width: parent.width - x - 112
            height: parent.height
            radius: 8
            color: "white"
            border.color: formula.activeFocus ? "#1a62e8" : "#ccd5ea"
            border.width: formula.activeFocus ? 3 : 1

            TextInput {
                id: formula

                objectName: "formulaField"
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                verticalAlignment: TextInput.AlignVCenter
                clip: true
                color: "#10182e"
                selectionColor: "#b9d0fb"
                selectedTextColor: "#10182e"
                selectByMouse: true
                font.pixelSize: 17
                activeFocusOnTab: true
                KeyNavigation.tab: grid
                KeyNavigation.backtab: functionsButton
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
        Row {
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4

            ToolButton {
                objectName: "undoCell"
                icon: "images/editor/undo.svg"
                enabled: sheet.canUndo
                onClicked: {
                    cells.finishTyping()
                    sheet.undo()
                }
            }
            ToolButton {
                objectName: "redoCell"
                icon: "images/editor/redo.svg"
                enabled: sheet.canRedo
                onClicked: {
                    cells.finishTyping()
                    sheet.redo()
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
        color: "#ffe3a3"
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
            color: "#10182e"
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
            if (event.key === Qt.Key_F3 && (event.modifiers & Qt.ShiftModifier)) {
                cells.openFunctions()
            } else if (event.matches(StandardKey.Undo)) {
                sheet.undo()
            } else if (event.matches(StandardKey.Redo)) {
                sheet.redo()
            } else if (event.matches(StandardKey.Copy)) {
                sheet.copy(cells.row, cells.column)
            } else if (event.matches(StandardKey.Paste)) {
                sheet.paste(cells.row, cells.column)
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
                sheet.set(cells.row, cells.column, "")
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
            color: "#e4e9f6"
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
                color: index === cells.column ? "#cbd9fb" : "#e4e9f6"
                border.color: "#ccd5ea"

                Text {
                    anchors.centerIn: parent
                    text: sheet.columnName(parent.index)
                    color: "#4a5578"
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
                color: index === cells.row ? "#cbd9fb" : "#e4e9f6"
                border.color: "#ccd5ea"

                Text {
                    anchors.centerIn: parent
                    text: parent.index + 1
                    color: "#4a5578"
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
                readonly property bool chosen: row === cells.row && column === cells.column
                readonly property bool marked: cells.picking && cells.pickTaps > 0
                        && column >= cells.picked.x && column <= cells.picked.x + cells.picked.width
                        && row >= cells.picked.y && row <= cells.picked.y + cells.picked.height

                objectName: "cell-" + sheet.columnName(column) + (row + 1)
                implicitWidth: cells.cellWidth
                implicitHeight: cells.cellHeight
                color: marked ? "#ffe3a3" : chosen ? "#e8effe" : "white"
                border.color: "#dbe2f3"

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: Text.AlignVCenter
                    horizontalAlignment: cell.isNumber ? Text.AlignRight : Text.AlignLeft
                    elide: Text.ElideRight
                    text: cell.display
                    color: cell.isError ? "#b3261e" : "#10182e"
                    font.pixelSize: 16
                }
                Rectangle {
                    anchors.fill: parent
                    visible: cell.chosen
                    color: "transparent"
                    border.color: "#1a62e8"
                    border.width: grid.activeFocus || cells.editing ? 3 : 1
                }
                // Choose with one tap, type after another.
                TapHandler {
                    onTapped: {
                        if (cells.picking) {
                            cells.pickCell(cell.row, cell.column)
                            return
                        }
                        if (cell.chosen && !cells.editing) {
                            cells.edit()
                            return
                        }
                        cells.select(cell.row, cell.column)
                        grid.forceActiveFocus()
                    }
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
                color: "white"
                border.color: "#1a62e8"
                border.width: 3

                TextInput {
                    id: editor

                    objectName: "cellEditor"
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: TextInput.AlignVCenter
                    clip: true
                    color: "#10182e"
                    selectionColor: "#b9d0fb"
                    selectedTextColor: "#10182e"
                    selectByMouse: true
                    font.pixelSize: 16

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
            text: "Press fx for a function, or start a cell with = as in =A1+A2"
            color: "#4a5578"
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
            color: cells.problem !== "" ? "#b3261e" : "#4a5578"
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
            color: "#c8d3ea"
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
