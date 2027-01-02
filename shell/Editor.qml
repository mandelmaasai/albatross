pragma ComponentBehavior: Bound

import QtQuick
import "assistants.js" as AssistantList

// Inks: a very simple word processor.
FocusScope {
    id: writer

    objectName: "writer"

    required property FolderModel folderModel
    // The document to open, or empty for a new one in newIn.
    property string filePath: ""
    property string newIn: ""
    // A document that was just created has never been written in.
    property bool isNew: false

    // There is no save button: the text is written a moment after it changes,
    // and once more on the way out.
    readonly property bool unwritten: doc.modified && !doc.blank
    // Where the document is now, and its name, also after it was renamed: for
    // the list of open apps.
    readonly property string currentPath: doc.path
    readonly property string documentName: doc.name
    property string problem: ""
    // A file that could not be read must never be written over.
    property bool unreadable: false
    property var lastSaved: null
    // What to do once the document has been closed.
    property var afterClose: null

    readonly property var styleNames: ["Normal", "Title 1", "Title 2", "Title 3", "Title 4"]
    // The headings, for the table of content, each as {level, text, position}.
    // Reading the revision makes the list ask again after every edit.
    readonly property var contents: doc.revision >= 0 ? doc.headings() : []
    // The style of the paragraph at the cursor, 0 for Normal.
    readonly property int level: doc.revision >= 0 ? doc.headingLevel(editor.cursorPosition) : 0
    // The heading that the cursor is under, or -1 before the first.
    readonly property int here: {
        let found = -1
        for (let i = 0; i < contents.length; ++i) {
            if (contents[i].position <= editor.cursorPosition)
                found = i
        }
        return found
    }

    // The tables, each as {anchor, x, rows, columns, cells}, over paragraphs of their
    // own in the text (Document). The tables themselves are made from this when a
    // document is opened and when one is added or removed. Changes in them go the
    // other way, to the document.
    property var tableList: []
    // The pictures, each as {anchor, x, width, height, source}, in the same way.
    property var pictureList: []
    property bool focusNewPicture: false
    // The table that has the keyboard, or null.
    property Item activeTable: null
    // The table that the formatting buttons are for: the one that had the keyboard
    // last, until the text is entered again. It keeps it while a list of the toolbar
    // has the keyboard. A cell has no titles and no lists.
    property Item cellTable: null
    // The brush: what it took, and whether it waits for something to give it to.
    property bool painting: false
    property var brush: ({})
    // The table that the function window is open for.
    property Item functionTable: null
    // The table whose size is being asked for.
    property Item sizeTable: null
    // The table or picture to be removed, once that has been confirmed.
    property Item doomed: null
    property bool doomedPicture: false
    // Set while the tables are handing their state to the document.
    property bool handingOver: false
    property bool focusNewTable: false
    // Shown for a moment after a task was made from the text.
    property bool addedToDeck: false
    readonly property bool hasSelection: editor.selectionStart !== editor.selectionEnd
    // The AI assistants whose app is there and whose Ask is on (AssistantSheet.qml).
    readonly property var askers: AssistantList.list.filter(
            one => Prefs[one.ask] && Packages.installed.some(app => app.id === one.package))
    // The text last asked about, {key, question, start, end, text, copied}, until its
    // answer is put in place or passed by; copied is what had been copied before.
    property var asked: null
    // Meanwhile Ask has the column at the left (AskPanel.qml), unless search or
    // spelling has it.
    readonly property bool asking: asked !== null && !searching && !spelling
    // An answer has been copied that can be put in place of it.
    property bool answerReady: false
    // A TXT file has no formatting, so the buttons for it are not shown.
    readonly property bool plain: doc.plain

    // Everything but plain text is shown in pages, as A4 sheets with a small space
    // between them. The page is 794 pixels wide, as a page of 21 cm is on a screen, and
    // the margin is 2 cm, as it is in the DOCX file. A narrow window makes the page
    // narrower and the margins with it.
    readonly property bool paged: !plain
    readonly property real pageWidth: Math.min(794, page.width - 24)
    readonly property real pageHeight: pageWidth * 297 / 210
    readonly property real pageMargin: pageWidth * 20 / 210
    readonly property real pageGap: 16
    // Where the text begins on the sheet, where a new table or picture is put.
    readonly property real textLeft: paged ? pageMargin : editor.x - sheet.x
    // How many pages the text needs, with the tables and the pictures in it.
    readonly property int pageCount: paged
            ? Math.max(1, Math.ceil((editor.contentHeight - 1) / pageHeight))
            : 0
    // The page that each title is on, in the order of the table of content. Asking where
    // the title is must be repeated when the text has been laid out again.
    readonly property var contentPages: {
        const layout = doc.revision + editor.contentHeight + editor.width + pageHeight
        return layout < 0 ? [] : contents.map(heading =>
                Math.floor(editor.positionToRectangle(heading.position).y / pageHeight) + 1)
    }
    // What the document is told, so that it can keep lines from crossing the end of a page.
    readonly property real layoutPageHeight: paged ? pageHeight : 0
    onLayoutPageHeightChanged: doc.setPageHeight(layoutPageHeight)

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
    // A question for an AI assistant, to be handed to its app.
    signal askWanted(string key, string question)

    // Search, under the gear: in the left column in place of the table of
    // contents while it is open. Every match is marked in the text (doc.search),
    // the one at hand more strongly.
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

    function closeSearch(focusText = true) {
        if (!searching)
            return
        searching = false
        matches = []
        matchAt = -1
        doc.search("")
        if (focusText)
            editor.forceActiveFocus()
    }

    // The misspelt words in what is seen of the page, each {start, end}, which get a
    // wavy line. Looked for again when the text, the languages or the view change.
    property var spellMarks: []
    // Where somebody is writing a word, which is marked only once the cursor has left
    // it; -1 when nobody is.
    property int writingAt: -1

    function markSpelling() {
        if (!Spelling.active || !writer.visible) {
            if (spellMarks.length > 0)
                spellMarks = []
            return
        }
        const top = page.contentY - editor.y
        const from = editor.positionAt(0, Math.max(0, top))
        const to = editor.positionAt(editor.width, top + page.height)
        spellMarks = doc.misspeltBetween(from, to, writingAt)
    }

    // After a change of the text: written where the cursor is, or not.
    function noteWriting() {
        const at = editor.cursorPosition
        writingAt = editor.activeFocus && editor.selectionStart === editor.selectionEnd
                && doc.editedAround(at) ? at : -1
    }

    Timer {
        id: spellLater

        interval: 150
        onTriggered: writer.markSpelling()
    }

    Connections {
        target: Spelling

        function onChanged() {
            spellLater.restart()
        }
    }
    Connections {
        target: doc

        function onContentChanged() {
            spellLater.restart()
            Qt.callLater(writer.noteWriting)
        }
    }
    Connections {
        target: page

        function onContentYChanged() {
            spellLater.restart()
        }
        function onHeightChanged() {
            spellLater.restart()
        }
    }
    Connections {
        target: editor

        function onWidthChanged() {
            spellLater.restart()
        }
        function onContentHeightChanged() {
            spellLater.restart()
        }
        // The word that was being written is marked once the cursor has left it.
        function onCursorPositionChanged() {
            const at = editor.cursorPosition
            if (writer.writingAt >= 0 && !Spelling.inOneWord(editor.getText(Math.min(at, writer.writingAt),
                                                                            Math.max(at, writer.writingAt)))) {
                writer.writingAt = -1
                spellLater.restart()
            }
        }
    }
    onVisibleChanged: spellLater.restart()

    // Spelling, under the gear when spell check is on (src/spelling.h), in the same
    // column: one misspelt word at a time, from where one is writing.
    property bool spelling: false
    // The word at hand, as {start, end, word}, or {} when nothing is misspelt.
    property var misspelt: ({})

    function openSpelling(at) {
        closeSearch(false)
        spelling = true
        showMisspelt(at !== undefined ? at : doc.nextMisspelt(editor.selectionStart))
        speller.start()
    }

    // At a word that was pressed with the right button, or held down.
    function spellAt(position) {
        const found = doc.misspeltAt(position)
        if (found.word)
            openSpelling(found)
    }

    function closeSpelling(focusText = true) {
        if (!spelling)
            return
        spelling = false
        misspelt = ({})
        doc.markCurrent(-1, -1)
        if (focusText)
            editor.forceActiveFocus()
    }

    function showMisspelt(found) {
        misspelt = found ?? ({})
        if (!misspelt.word) {
            doc.markCurrent(-1, -1)
            return
        }
        doc.markCurrent(misspelt.start, misspelt.end)
        editor.select(misspelt.start, misspelt.end)
        page.reveal(editor.positionToRectangle(misspelt.start))
    }

    // Afterwards, the next misspelt word after it.
    function correctMisspelt(text) {
        const start = misspelt.start
        doc.replaceText(start, misspelt.end, text)
        showMisspelt(doc.nextMisspelt(start + text.length))
        speller.start()
    }

    function keepMisspelt(always) {
        const end = misspelt.end
        if (always)
            Spelling.addWord(misspelt.word)
        else
            Spelling.ignore(misspelt.word)
        showMisspelt(doc.nextMisspelt(end))
        speller.start()
    }

    function searchFor(text) {
        matches = doc.search(text)
        // The first match from where one is writing, or from the match at hand
        // as more is written in the search.
        const from = editor.selectionStart
        const after = matches.findIndex(match => match.start >= from)
        showMatch(matches.length === 0 ? -1 : after >= 0 ? after : 0)
    }

    function stepMatch(by) {
        if (matches.length > 0)
            showMatch((Math.max(0, matchAt) + by + matches.length) % matches.length)
    }

    function showMatch(index) {
        matchAt = index
        const match = matches[index]
        if (!match) {
            doc.markCurrent(-1, -1)
            return
        }
        doc.markCurrent(match.start, match.end)
        // The cursor goes there too, so that the text is where it was found when the search closes.
        editor.select(match.start, match.end)
        page.reveal(editor.positionToRectangle(match.start))
    }

    // What is written changes where the matches are.
    Connections {
        target: doc
        enabled: writer.searching

        function onContentChanged() {
            Qt.callLater(writer.refreshSearch)
        }
    }

    function refreshSearch() {
        if (!searching)
            return
        const before = matchAt
        matches = doc.search(finder.text)
        matchAt = matches.length === 0 ? -1 : Math.min(Math.max(0, before), matches.length - 1)
        const match = matches[matchAt]
        doc.markCurrent(match ? match.start : -1, match ? match.end : -1)
    }

    Shortcut {
        sequences: [StandardKey.Find]
        enabled: writer.visible
        onActivated: writer.openSearch()
    }

    Connections {
        target: header.homeButton

        function onCancelled() {
            if (writer.escapingSearch) {
                writer.closeSearch()
                writer.closeSpelling()
            }
            writer.escapingSearch = false
        }
    }

    // Writes the text under the name the document has now.
    function writeText() {
        if (unreadable || !unwritten)
            return true
        const error = doc.save(doc.name)
        if (error !== "") {
            problem = error
            return false
        }
        lastSaved = new Date()
        return true
    }

    // Gives the document a name and a kind of file: "DOCX" or "TXT". Returns
    // a message if it cannot, otherwise an empty string.
    function renameTo(name, kind) {
        if (unreadable)
            return "The document cannot be read, so it cannot be changed."
        const old = doc.path
        const error = doc.saveAs(name, kind.toLowerCase())
        if (error !== "")
            return error
        if (old !== "" && old !== doc.path)
            Deck.moved(old, doc.path)
        problem = ""
        lastSaved = new Date()
        return ""
    }

    function askForName() {
        if (unreadable)
            return
        // What is typed is written first, so that nothing is lost on the way.
        autosave.stop()
        writeText()
        renamer.begin(doc.name, doc.kind.toUpperCase())
    }

    // Writes everything. False only if the text could not be written.
    function save() {
        autosave.stop()
        const written = writeText()
        if (written && !unreadable)
            problem = ""
        return written
    }

    // Closes the document. It only stays open if it cannot be written.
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

    // The formatting at the cursor, including what is chosen for the next text.
    function current(name) {
        if (cellTable)
            return cellTable.look[name]
        // Reading the revision makes bindings ask again after every edit.
        const chosen = doc.revision >= 0 && editor.selectionStart === editor.selectionEnd
                     && doc.pendingPosition === editor.cursorPosition
        const waiting = chosen ? doc.pending[name] : undefined
        if (name === "color")
            return waiting ?? doc.colorAt(editor.selectionStart === editor.selectionEnd
                                          ? editor.cursorPosition : editor.selectionStart + 1)
        return waiting ?? editor.cursorSelection.font[name]
    }

    // Whether the cursor is at the end of its line.
    function atEndOfLine() {
        const next = editor.getText(editor.cursorPosition, editor.cursorPosition + 1)
        return next === "" || next === "\n" || next === "\u2029"
    }

    function inList(numbered) {
        return doc.revision >= 0 && doc.inList(editor.cursorPosition, numbered)
    }

    function setFormat(name, value) {
        if (cellTable) {
            cellTable.setFormat(name, value)
            return
        }
        if (plain)
            return
        doc.format(editor.selectionStart, editor.selectionEnd, name, value)
    }

    // The keyboard goes back to where the text is typed, after a choice in a list.
    function backToText() {
        if (cellTable)
            cellTable.focusGrid()
        else
            editor.forceActiveFocus()
    }

    // How the text at the cursor is placed: Qt.AlignLeft, AlignHCenter, AlignRight or AlignJustify.
    readonly property int currentAlignment: {
        // Reading the revision and the place makes it ask again after an edit and a move.
        const value = cellTable ? (cellTable.look.alignment || Qt.AlignLeft)
                                : doc.revision >= 0 && editor.cursorPosition >= 0
                                  ? editor.cursorSelection.alignment : Qt.AlignLeft
        return value & Qt.AlignJustify ? Qt.AlignJustify : value & Qt.AlignHCenter ? Qt.AlignHCenter
               : value & Qt.AlignRight ? Qt.AlignRight : Qt.AlignLeft
    }

    // The brush takes the look of what the cursor is in: the title, the letters
    // and how it is placed. Then it gives that to what is chosen next.
    function startBrush() {
        if (painting) {
            painting = false
            return
        }
        brush = {
            level: cellTable ? -1 : level,
            alignment: currentAlignment,
            family: current("family"),
            pointSize: current("pointSize"),
            bold: current("bold") === true,
            italic: current("italic") === true,
            underline: current("underline") === true,
            color: current("color") ?? "",
            fill: cellTable ? (cellTable.look.fill ?? "") : ""
        }
        painting = true
    }

    // Gives the chosen text the look that the brush took.
    function paintText() {
        if (!painting || cellTable || !hasSelection || plain)
            return
        const start = editor.selectionStart
        const end = editor.selectionEnd
        if (brush.level >= 0)
            doc.setHeading(start, end, brush.level)
        doc.setAlignment(start, end, brush.alignment)
        for (const name of ["family", "pointSize", "bold", "italic", "underline", "color"])
            doc.format(start, end, name, brush[name])
        painting = false
    }

    // The same for the chosen cells of a table, which have no titles.
    function paintCells(table) {
        if (!painting)
            return
        for (const name of ["alignment", "family", "pointSize", "bold", "italic", "underline", "color", "fill"])
            table.setFormat(name, brush[name])
        painting = false
    }

    function toggleStyle(style) {
        setFormat(style, !current(style))
    }

    function align(alignment) {
        if (cellTable) {
            cellTable.setFormat("alignment", alignment)
            return
        }
        if (plain)
            return
        doc.setAlignment(editor.selectionStart, editor.selectionEnd, alignment)
    }

    function setStyle(level) {
        if (plain)
            return
        doc.setHeading(editor.selectionStart, editor.selectionEnd, level)
        editor.forceActiveFocus()
    }

    // Moves to a heading, which then lies near the top.
    function goToHeading(index) {
        const heading = contents[index]
        if (!heading)
            return
        editor.cursorPosition = heading.position
        const top = editor.y + editor.positionToRectangle(heading.position).y - 24
        page.contentY = Math.max(0, Math.min(top, page.contentHeight - page.height))
        editor.forceActiveFocus()
    }

    // Makes the tables from what the document holds.
    function showTables() {
        tableList = doc.tables
        Qt.callLater(collectTables)
    }

    // Hands what the tables hold to the document, which saves it.
    function collectTables() {
        const list = []
        for (let i = 0; i < tables.count; ++i) {
            const item = tables.itemAt(i)
            if (item)
                list.push(item.snapshot())
        }
        handingOver = true
        doc.tables = list
        handingOver = false
        return list
    }

    // A table below the paragraph that the cursor is in, or in place of an empty line.
    function addTable() {
        if (!doc.tablesAllowed)
            return
        const made = collectTables()
        const anchor = doc.addObject(editor.cursorPosition, 1)
        if (anchor < 0)
            return
        made.push({anchor: anchor, x: writer.textLeft, rows: 3, columns: 3, cells: []})
        focusNewTable = true
        handingOver = true
        doc.tables = made
        handingOver = false
        tableList = made
    }

    function removeTable(item) {
        doomed = item
        doomedPicture = false
        removeSheet.visible = true
        keepTable.forceActiveFocus()
    }

    // The table or picture keeps its place in the list but loses its paragraph,
    // so Ctrl+Z brings it back; one without a paragraph is not shown or saved.
    function confirmRemoveTable() {
        if (doomed)
            doc.removeObject(doomed.anchor)
        removeSheet.visible = false
        doomed = null
        editor.forceActiveFocus()
    }

    function showPictures() {
        pictureList = doc.images
    }

    function collectPictures() {
        const list = []
        for (let i = 0; i < pictures.count; ++i) {
            const item = pictures.itemAt(i)
            if (item)
                list.push(item.snapshot())
        }
        handingOver = true
        doc.images = list
        handingOver = false
        return list
    }

    // A picture from a file, below the line that the cursor is on.
    function addPicture(path) {
        if (plain)
            return
        // An old HTML document keeps pictures in the text.
        if (!doc.tablesAllowed) {
            problem = doc.insertImage(editor.cursorPosition, path)
            return
        }
        const made = doc.pictureFrom(path)
        if (made.error) {
            problem = made.error
            return
        }
        problem = ""
        const list = collectPictures()
        const anchor = doc.addObject(editor.cursorPosition, 2)
        if (anchor < 0)
            return
        list.push({anchor: anchor, x: writer.textLeft, width: made.width, height: made.height,
                   source: made.source})
        focusNewPicture = true
        handingOver = true
        doc.images = list
        handingOver = false
        pictureList = list
    }

    function removePicture(item) {
        doomed = item
        doomedPicture = true
        removeSheet.visible = true
        keepTable.forceActiveFocus()
    }

    // A table or a picture that was dragged goes between the paragraphs nearest its
    // top edge, and is back where it should be at once.
    function dropObject(item) {
        const top = item.y - editor.y + 8
        const at = editor.positionAt(editor.width / 2, top)
        const line = editor.positionToRectangle(at)
        item.relY = 0
        doc.moveObject(item.anchor, at, top < line.y + line.height / 2)
    }

    // The table or picture over a paragraph, as an item, or null.
    function objectItem(anchor) {
        for (const repeater of [tables, pictures]) {
            for (let i = 0; i < repeater.count; ++i) {
                const item = repeater.itemAt(i)
                if (item && item.anchor === anchor)
                    return item
            }
        }
        return null
    }

    // Where the cursor was last, to know which way it was going.
    property int lastCursor: 0

    function openFunctions(item, likely, current) {
        functionTable = item
        functions.start(likely, current)
    }

    // Asks for the number of rows and columns of a table.
    function askForSize(item) {
        sizeTable = item
        rowsRow.field.text = item.rows
        columnsRow.field.text = item.columns
        sizeSheet.visible = true
        rowsRow.field.forceActiveFocus()
        rowsRow.field.selectAll()
    }

    function applySize() {
        const rows = parseInt(rowsRow.field.text)
        const columns = parseInt(columnsRow.field.text)
        if (isNaN(rows) || isNaN(columns))
            return
        sizeSheet.visible = false
        sizeTable.resize(rows, columns)
        sizeTable.focusGrid()
    }

    // Asks what there is to do, with the chosen text as the suggestion.
    function askForDeck() {
        if (!hasSelection)
            return
        const wanted = editor.selectedText.replace(/\s+/g, " ").trim().substring(0, 200)
        deckSheet.ask(wanted)
    }

    // Ask an AI assistant about the chosen text: what to do with it comes first.
    function askAbout() {
        if (!hasSelection || askers.length === 0)
            return
        askSheet.askers = askers
        askSheet.begin()
    }

    // Plain text, with the paragraphs as lines.
    function plainText(text) {
        return text.replace(/\u2029/g, "\n")
    }

    // The question goes with the chosen text after it. Inks remembers the text, to
    // offer to put the answer in its place when it is copied.
    function sendAsk(key, question) {
        const start = editor.selectionStart
        const end = editor.selectionEnd
        const text = plainText(editor.selectedText)
        asked = { key: key, question: question, start: start, end: end, text: text,
                  copied: Assistants.copied }
        answerReady = false
        askWanted(key, question + "\n\n" + text)
    }

    // What was asked, short: the name of a ready choice, or the question written.
    function askedShort() {
        if (!asked)
            return ""
        const task = AssistantList.tasks.find(one => one.question === asked.question)
        return task ? task.label : asked.question
    }

    // Something new was copied: if the text asked about is still there as it was,
    // its answer can be put in its place.
    function lookAtCopied() {
        if (!asked)
            return
        const copied = Assistants.copied.trim()
        if (copied === "" || copied === asked.copied.trim() || copied === asked.text.trim())
            return
        // Copied from this document, not an answer.
        if (plainText(editor.getText(0, editor.length)).includes(copied))
            return
        if (plainText(editor.getText(asked.start, asked.end)) !== asked.text) {
            asked = null
            return
        }
        answerReady = true
        askPanel.start()
    }

    function putAnswer() {
        if (!asked || !answerReady)
            return
        // With its lists, bold and colours (Document::putAnswer).
        const length = doc.putAnswer(asked.start, asked.end)
        if (length >= 0)
            editor.select(asked.start, asked.start + length)
        asked = null
        answerReady = false
        editor.forceActiveFocus()
    }

    function passAnswer() {
        asked = null
        answerReady = false
        editor.forceActiveFocus()
    }

    Connections {
        target: Assistants

        function onCopiedChanged() {
            writer.lookAtCopied()
        }
    }

    function toggleList(numbered) {
        if (plain)
            return
        doc.toggleList(editor.selectionStart, editor.selectionEnd, numbered)
    }

    function askForLink() {
        if (plain)
            return
        linkField.text = ""
        linkError.text = ""
        linkSheet.visible = true
        linkField.forceActiveFocus()
    }

    function addLink() {
        const error = doc.insertLink(editor.selectionStart, editor.selectionEnd, linkField.text)
        if (error !== "") {
            linkError.text = error
            return
        }
        closeSheet(linkSheet)
    }

    function closeSheet(sheet) {
        sheet.visible = false
        editor.forceActiveFocus()
    }

    Component.onCompleted: {
        doc.setPageHeight(layoutPageHeight)
        if (filePath === "") {
            doc.begin(newIn)
        } else {
            problem = doc.load(filePath)
            unreadable = problem !== ""
        }
        if (filePath !== "" && problem === "" && !isNew && doc.notice === "")
            lastSaved = folderModel.modifiedAt(filePath)
        showTables()
        showPictures()
        editor.cursorPosition = 0
        editor.forceActiveFocus()
        welcome.showIfDue()
    }

    Keys.onPressed: event => {
        if (event.key !== Qt.Key_Escape)
            return
        if (!event.isAutoRepeat) {
            // A short press leaves a table for the text, or else closes the search.
            const inTable = activeTable !== null
            escapingSearch = !inTable && (searching || spelling)
            header.homeButton.startClosing()
            if (inTable || escapingSearch)
                header.homeButton.returnTo = editor
        }
        event.accepted = true
    }

    Connections {
        target: doc

        // A document was opened, or begun.
        function onTablesChanged() {
            if (!writer.handingOver)
                writer.showTables()
        }

        function onImagesChanged() {
            if (!writer.handingOver)
                writer.showPictures()
        }
    }

    Document {
        id: doc

        objectName: "document"
        textDocument: editor.textDocument
        // Not restarted by every key, so that steady typing is saved too.
        onContentChanged: {
            if (!autosave.running)
                autosave.start()
        }
    }

    Timer {
        id: paintTimer

        interval: 400
        onTriggered: {
            if (pressing.active)
                restart()
            else
                writer.paintText()
        }
    }

    Timer {
        id: autosave

        interval: 1500
        onTriggered: {
            if (writer.writeText())
                writer.problem = ""
        }
    }

    Shortcut {
        sequences: [StandardKey.Save]
        // Not while another app is in front of this one.
        enabled: writer.visible
        onActivated: writer.save()
    }
    // As in Word: Ctrl+Alt and a number.
    Repeater {
        model: 5

        delegate: Item {
            id: styleKey

            required property int index

            Shortcut {
                sequence: "Ctrl+Alt+" + styleKey.index
                enabled: editor.activeFocus
                onActivated: writer.setStyle(styleKey.index)
            }
        }
    }
    Shortcut {
        sequence: "Ctrl+Shift+D"
        enabled: editor.activeFocus
        onActivated: writer.askForDeck()
    }
    Shortcut {
        sequences: [StandardKey.Bold]
        enabled: editor.activeFocus
        onActivated: writer.toggleStyle("bold")
    }
    Shortcut {
        sequences: [StandardKey.Italic]
        enabled: editor.activeFocus
        onActivated: writer.toggleStyle("italic")
    }
    Shortcut {
        sequences: [StandardKey.Underline]
        enabled: editor.activeFocus
        onActivated: writer.toggleStyle("underline")
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.page

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    DocumentBar {
        id: header

        width: parent.width
        title: "Inks"
        icon: "images/apps/inks.png"
        scenery: "images/scenery/lake.svg"
        homeObjectName: "writerHomeButton"
        name: doc.name
        tour: true
        about: true
        onHelpChosen: key => {
            if (key === "tour")
                tour.begin(header.helpButton)
            else if (key === "about")
                aboutSheet.begin(header.helpButton)
        }
        next: writer.plain ? undoButton : styleChoice
        previous: deckButton
        onHomeClicked: writer.requestClose()
        onRenameRequested: writer.askForName()
        menu: [{ key: "search", label: "Search" }]
              .concat(Spelling.active ? [{ key: "spelling", label: "Spelling" }] : [])
        onMenuChosen: key => {
            if (key === "search")
                writer.openSearch()
            else if (key === "spelling")
                writer.openSpelling()
        }
        // Above the toolbar, so that the gear's list is on top of it.
        z: 10
        twoRows: writer.twoRows
        tabs: writer.tabs
        tabKey: writer.tabKey
        onTabChosen: key => writer.tabChosen(key)
    }

    component Divider: Item {
        width: 15
        height: 44

        Rectangle {
            x: 7
            y: 4
            width: 1
            height: 36
            color: Theme.line
        }
    }

    Flow {
        id: toolbar

        anchors.top: header.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 16
        anchors.topMargin: 14
        spacing: 3
        z: 5

        Choice {
            id: styleChoice
            visible: !writer.plain

            objectName: "styleChoice"
            // The cells of a table have no titles.
            enabled: !writer.cellTable
            width: 112
            options: writer.styleNames
            value: writer.cellTable ? "" : writer.styleNames[writer.level]
            // Only DOCX keeps the numbering.
            tickLabel: doc.tablesAllowed ? "Numbering" : ""
            ticked: doc.numbered
            onTickToggled: {
                doc.numbered = !doc.numbered
                editor.forceActiveFocus()
            }
            KeyNavigation.tab: fontChoice
            KeyNavigation.backtab: header.lastButton
            onChosen: name => writer.setStyle(writer.styleNames.indexOf(name))
        }
        Choice {
            id: fontChoice

            visible: !writer.plain
            width: 164
            options: ["Arial", "Times New Roman", "Courier New"]
            value: writer.current("family")
            KeyNavigation.tab: sizeChoice
            KeyNavigation.backtab: styleChoice
            onChosen: family => {
                writer.setFormat("family", family)
                writer.backToText()
            }
        }
        Choice {
            id: sizeChoice

            objectName: "sizeChoice"
            visible: !writer.plain
            options: [10, 12, 14, 18, 24, 32]
            value: writer.current("pointSize")
            KeyNavigation.tab: boldButton
            KeyNavigation.backtab: fontChoice
            onChosen: points => {
                writer.setFormat("pointSize", points)
                writer.backToText()
            }
        }
        Divider { visible: !writer.plain }
        ToolButton {
            id: boldButton
            visible: !writer.plain

            objectName: "boldButton"
            text: "B"
            textFont.pixelSize: 22
            textFont.bold: true
            checked: writer.current("bold")
            KeyNavigation.tab: italicButton
            KeyNavigation.backtab: sizeChoice
            onClicked: writer.toggleStyle("bold")
        }
        ToolButton {
            id: italicButton
            visible: !writer.plain

            text: "I"
            textFont.pixelSize: 22
            textFont.italic: true
            checked: writer.current("italic")
            KeyNavigation.tab: underlineButton
            KeyNavigation.backtab: boldButton
            onClicked: writer.toggleStyle("italic")
        }
        ToolButton {
            id: underlineButton
            visible: !writer.plain

            text: "U"
            textFont.pixelSize: 22
            textFont.underline: true
            checked: writer.current("underline")
            KeyNavigation.tab: colorButton
            KeyNavigation.backtab: italicButton
            onClicked: writer.toggleStyle("underline")
        }
        ColorChoice {
            id: colorButton

            objectName: "textColor"
            visible: !writer.plain
            overlay: writer
            value: writer.current("color") ?? ""
            KeyNavigation.tab: fillButton.visible ? fillButton : brushButton
            KeyNavigation.backtab: underlineButton
            onChosen: color => {
                writer.setFormat("color", color)
                writer.backToText()
            }
        }
        // Only for the cells of a table.
        ColorChoice {
            id: fillButton

            objectName: "cellFill"
            kind: "fill"
            visible: !writer.plain && writer.cellTable !== null
            overlay: writer
            value: writer.cellTable ? (writer.cellTable.look.fill ?? "") : ""
            KeyNavigation.tab: brushButton
            KeyNavigation.backtab: colorButton
            onChosen: color => {
                writer.setFormat("fill", color)
                writer.backToText()
            }
        }
        // Takes the look of what the cursor is in, to give it to what is chosen next.
        ToolButton {
            id: brushButton
            visible: !writer.plain

            objectName: "brushButton"
            icon: "images/editor/brush.svg"
            checked: writer.painting
            KeyNavigation.tab: alignChoice
            KeyNavigation.backtab: fillButton.visible ? fillButton : colorButton
            onClicked: writer.startBrush()
        }
        Divider { visible: !writer.plain }
        AlignChoice {
            id: alignChoice
            visible: !writer.plain

            objectName: "alignChoice"
            overlay: writer
            value: writer.currentAlignment
            KeyNavigation.tab: bulletButton
            KeyNavigation.backtab: brushButton
            onChosen: alignment => {
                writer.align(alignment)
                writer.backToText()
            }
        }
        Divider { visible: !writer.plain }
        ToolButton {
            id: bulletButton
            visible: !writer.plain

            objectName: "bulletButton"
            icon: "images/editor/bullets.svg"
            enabled: !writer.cellTable
            checked: writer.inList(false)
            KeyNavigation.tab: numberButton
            KeyNavigation.backtab: alignChoice
            onClicked: writer.toggleList(false)
        }
        ToolButton {
            id: numberButton
            visible: !writer.plain

            icon: "images/editor/numbers.svg"
            enabled: !writer.cellTable
            checked: writer.inList(true)
            KeyNavigation.tab: undoButton
            KeyNavigation.backtab: bulletButton
            onClicked: writer.toggleList(true)
        }
        Divider { visible: !writer.plain }
        ToolButton {
            id: undoButton

            icon: "images/editor/undo.svg"
            enabled: editor.canUndo
            KeyNavigation.tab: redoButton
            KeyNavigation.backtab: numberButton
            onClicked: editor.undo()
        }
        ToolButton {
            id: redoButton

            icon: "images/editor/redo.svg"
            enabled: editor.canRedo
            KeyNavigation.tab: imageButton
            KeyNavigation.backtab: undoButton
            onClicked: editor.redo()
        }
        Divider { visible: !writer.plain }
        ToolButton {
            id: imageButton
            visible: !writer.plain

            objectName: "addPicture"
            icon: "images/editor/image.svg"
            KeyNavigation.tab: tableButton
            KeyNavigation.backtab: redoButton
            onClicked: pictureSheet.openAt(writer.folderModel.parentOf(doc.path))
        }
        ToolButton {
            id: tableButton
            visible: !writer.plain

            objectName: "addTable"
            icon: "images/editor/table.svg"
            enabled: doc.tablesAllowed
            KeyNavigation.tab: linkButton
            KeyNavigation.backtab: imageButton
            onClicked: writer.addTable()
        }
        ToolButton {
            id: linkButton
            visible: !writer.plain

            icon: "images/editor/link.svg"
            KeyNavigation.tab: deckButton
            KeyNavigation.backtab: tableButton
            onClicked: writer.askForLink()
        }
        Divider {}
        // What is chosen in the text becomes something to do.
        ToolButton {
            id: deckButton

            objectName: "addToDeck"
            icon: "images/apps/ondeck.png"
            iconSize: 34
            tip: "Add to On Deck"
            border.color: activeFocus ? Theme.focus : enabled ? Theme.action : Theme.edge
            enabled: writer.hasSelection
            KeyNavigation.tab: askButton.visible ? askButton : editor
            KeyNavigation.backtab: linkButton
            onClicked: writer.askForDeck()
        }
        // What is chosen in the text, to an AI assistant, where Ask is on.
        ToolButton {
            id: askButton

            objectName: "askAssistant"
            visible: writer.askers.length > 0
            icon: "images/assistants/orb.gif"
            iconSize: 34
            tip: writer.askers.length === 1 ? "Ask " + writer.askers[0].name : "Ask an AI assistant"
            border.color: activeFocus ? Theme.focus : enabled ? Theme.action : Theme.edge
            enabled: writer.hasSelection
            KeyNavigation.tab: editor
            KeyNavigation.backtab: deckButton
            onClicked: writer.askAbout()
        }
    }

    // The page area: a white sheet on grey.
    Rectangle {
        id: pageArea

        anchors.top: toolbar.bottom
        anchors.bottom: statusBar.top
        anchors.left: writer.searching ? finder.right : writer.spelling ? speller.right
                    : writer.asking ? askPanel.right : contentsPanel.right
        anchors.right: parent.right
        anchors.margins: 16
        anchors.topMargin: 14
        anchors.bottomMargin: 0
        radius: Theme.cardRadius
        color: Theme.panel
        border.color: Theme.line

        Flickable {
            id: page

            function reveal(area) {
                // Not before the page has its size, as while it is being made.
                if (height <= 0)
                    return
                const top = editor.y + area.y
                const bottom = top + area.height
                if (contentY > top - 12)
                    contentY = Math.max(0, top - 12)
                else if (contentY + height < bottom + 24)
                    contentY = bottom + 24 - height
            }

            anchors.fill: parent
            anchors.margins: 1
            contentWidth: width
            contentHeight: writer.paged
                           ? editor.y + writer.pageCount * writer.pageHeight + 4
                           : editor.height + 2 * editor.y
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            // Whether the button of the mouse is down, as the text is being chosen.
            PointHandler {
                id: pressing

                acceptedButtons: Qt.LeftButton
            }

            // Where the text is written on the white panel. Plain text is one long
            // sheet, and the rest pages, each as wide as A4.
            Item {
                id: sheet

                objectName: "sheet"
                x: (page.width - width) / 2
                y: 12
                width: writer.paged ? writer.pageWidth : Math.min(900, page.width - 24)
                height: page.contentHeight - 24
            }

            Repeater {
                model: writer.pageCount

                delegate: Item {
                    id: sheetPage

                    required property int index

                    objectName: "page-" + (index + 1)
                    x: sheet.x
                    y: editor.y + index * writer.pageHeight + writer.pageGap / 2
                    width: sheet.width
                    height: writer.pageHeight - writer.pageGap

                    // Where one page ends and the next begins, across the panel.
                    Rectangle {
                        objectName: "pageBreak-" + (sheetPage.index + 1)
                        visible: sheetPage.index > 0
                        x: -sheet.x + 24
                        y: -writer.pageGap / 2
                        width: page.width - 48
                        height: 1
                        color: Theme.line
                    }

                    // The same at the bottom of every page, and nothing to change.
                    Text {
                        objectName: "pageNumber-" + (sheetPage.index + 1)
                        anchors.right: parent.right
                        anchors.rightMargin: writer.pageMargin
                        y: writer.pageHeight - writer.pageMargin / 2 - writer.pageGap / 2 - height / 2
                        text: sheetPage.index + 1
                        color: Theme.label
                        font.family: editor.font.family
                        font.pixelSize: 14
                    }
                }
            }

            TextEdit {
                id: editor

                objectName: "editorText"

                // A misspelt word pressed with the right button, or held down with a
                // finger, opens Spelling at it.
                TapHandler {
                    acceptedButtons: Qt.RightButton
                    onTapped: eventPoint => writer.spellAt(editor.positionAt(eventPoint.position.x,
                                                                             eventPoint.position.y))
                }
                TapHandler {
                    acceptedDevices: PointerDevice.TouchScreen
                    onLongPressed: writer.spellAt(editor.positionAt(point.position.x, point.position.y))
                }
                x: writer.paged ? sheet.x : sheet.x + Math.min(56, sheet.width * 0.08)
                // The first page begins a little below, with half the space between pages.
                y: writer.paged ? 4 : 40
                width: writer.paged ? sheet.width : sheet.width - 2 * (x - sheet.x)
                // The margins are the layout's, so that every page has them.
                textMargin: writer.paged ? writer.pageMargin : 0
                height: writer.paged ? Math.max(implicitHeight, writer.pageCount * writer.pageHeight)
                                     : Math.max(implicitHeight, page.height - 2 * y)
                textFormat: TextEdit.RichText
                wrapMode: TextEdit.Wrap
                persistentSelection: true
                selectByMouse: true
                color: Theme.text
                selectionColor: Theme.selection
                selectedTextColor: Theme.text
                font.family: "Arial"
                font.pointSize: 14
                activeFocusOnTab: true
                KeyNavigation.priority: KeyNavigation.BeforeItem
                KeyNavigation.backtab: deckButton

                onCursorRectangleChanged: page.reveal(cursorRectangle)
                // The cursor does not stay on the line of a table or a picture, but
                // goes on past it.
                onCursorPositionChanged: {
                    if (selectionStart === selectionEnd) {
                        const past = doc.outsideObject(cursorPosition, writer.lastCursor)
                        if (past >= 0) {
                            cursorPosition = past
                            return
                        }
                    }
                    writer.lastCursor = cursorPosition
                }
                // The buttons are for the text again.
                onActiveFocusChanged: {
                    if (activeFocus)
                        writer.cellTable = null
                }
                // The brush gives its look to what is chosen, a moment after the choosing
                // has stopped, and not while the button of the mouse is held.
                onSelectionStartChanged: if (writer.painting) paintTimer.restart()
                onSelectionEndChanged: if (writer.painting) paintTimer.restart()

                Keys.onPressed: event => {
                    // Backspace after a table or a picture, or Delete before it, chooses
                    // it, rather than joining the text to it.
                    const beside = selectionStart !== selectionEnd ? -1
                            : event.key === Qt.Key_Backspace ? doc.objectBeside(cursorPosition, true)
                            : event.key === Qt.Key_Delete ? doc.objectBeside(cursorPosition, false) : -1
                    if (beside >= 0) {
                        writer.objectItem(beside)?.takeFocus()
                        event.accepted = true
                    } else if (event.matches(StandardKey.Paste)) {
                        doc.paste(selectionStart, selectionEnd)
                        event.accepted = true
                    } else if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                               && !writer.plain && writer.level > 0
                               && selectionStart === selectionEnd && writer.atEndOfLine()) {
                        // After a title comes text, so the new line is Normal. The key
                        // makes the line as usual, and it is then given that style.
                        Qt.callLater(() => doc.setHeading(cursorPosition, cursorPosition, 0))
                    }
                }
            }

            // After the text, so that Tab goes from it to the pictures and tables.
            Repeater {
                id: pictures

                model: writer.pictureList

                delegate: InkPicture {
                    id: inkPicture

                    required property int index
                    required property var modelData

                    // Where its paragraph is, asked again after every change of the
                    // text and of the layout.
                    readonly property int place: doc.revision >= 0 ? doc.objectAt(anchor) : -1
                    readonly property rect line: place >= 0 && doc.layoutRevision + editor.contentHeight
                                                 + editor.width + writer.pageHeight >= 0
                                                 ? editor.positionToRectangle(place) : Qt.rect(0, 0, 0, 0)

                    number: index
                    anchor: modelData.anchor
                    room: sheet.width
                    source: modelData.source
                    pictureWidth: modelData.width
                    pictureHeight: modelData.height
                    relX: modelData.x
                    visible: place >= 0
                    x: sheet.x + relX
                    // As high as Document makes room for it above.
                    y: editor.y + line.y + 12 + relY
                    // Below when there is no room above in what is seen of the page.
                    toolsBelow: y - page.contentY < 80
                    onHeightChanged: doc.setObjectHeight(anchor, height)
                    Component.onCompleted: doc.setObjectHeight(anchor, height)
                    onEdited: writer.collectPictures()
                    onStepped: by => doc.stepObject(anchor, by)
                    onDropped: writer.dropObject(inkPicture)
                    onRemoveRequested: writer.removePicture(inkPicture)
                    onActiveFocusChanged: {
                        if (activeFocus) {
                            writer.activeTable = inkPicture
                            writer.cellTable = null
                        } else if (writer.activeTable === inkPicture) {
                            writer.activeTable = null
                        }
                    }
                }
                onItemAdded: (index, item) => {
                    if (writer.focusNewPicture && index === count - 1) {
                        writer.focusNewPicture = false
                        item.takeFocus()
                    }
                }
            }
            Repeater {
                id: tables

                model: writer.tableList

                delegate: InkTable {
                    id: inkTable

                    required property int index
                    required property var modelData

                    readonly property int place: doc.revision >= 0 ? doc.objectAt(anchor) : -1
                    readonly property rect line: place >= 0 && doc.layoutRevision + editor.contentHeight
                                                 + editor.width + writer.pageHeight >= 0
                                                 ? editor.positionToRectangle(place) : Qt.rect(0, 0, 0, 0)

                    number: index
                    anchor: modelData.anchor
                    room: sheet.width
                    start: modelData.cells
                    rows: modelData.rows
                    columns: modelData.columns
                    columnWidths: modelData.widths ?? []
                    relX: modelData.x
                    visible: place >= 0
                    x: sheet.x + relX
                    y: editor.y + line.y + 32 + relY
                    toolsBelow: y - page.contentY < 100
                    onHeightChanged: doc.setObjectHeight(anchor, height)
                    Component.onCompleted: doc.setObjectHeight(anchor, height)
                    onEdited: writer.collectTables()
                    onStepped: by => doc.stepObject(anchor, by)
                    onDropped: writer.dropObject(inkTable)
                    onFunctionsRequested: (likely, current) => writer.openFunctions(inkTable, likely, current)
                    onSizeRequested: writer.askForSize(inkTable)
                    onPicks: (key, cells) => functions.resume(key, cells)
                    onRemoveRequested: writer.removeTable(inkTable)
                    holding: writer.cellTable === inkTable
                    painting: writer.painting
                    onChosen: writer.paintCells(inkTable)
                    onActiveFocusChanged: {
                        if (activeFocus) {
                            writer.activeTable = inkTable
                            writer.cellTable = inkTable
                        } else if (writer.activeTable === inkTable) {
                            writer.activeTable = null
                        }
                    }
                }
                onItemAdded: (index, item) => {
                    if (writer.focusNewTable && index === count - 1) {
                        writer.focusNewTable = false
                        item.takeFocus()
                    }
                }
            }

            Text {
                x: editor.x + editor.textMargin
                y: editor.y + editor.textMargin
                visible: editor.length === 0
                text: "Start writing…"
                color: Theme.muted
                font.family: editor.font.family
                font.pointSize: editor.font.pointSize
            }

            // A red wavy line under each misspelt word that is seen, drawn here rather
            // than by the text, as Qt Quick before 6.12 draws no wavy or coloured underline.
            Repeater {
                model: writer.spellMarks

                delegate: Image {
                    required property var modelData

                    readonly property rect from: editor.positionToRectangle(modelData.start)
                    readonly property rect to: editor.positionToRectangle(modelData.end)

                    objectName: "spellMark-" + modelData.start
                    // A word does not break over two lines; if it seems to, it is not drawn.
                    visible: to.y === from.y && to.x > from.x
                    x: editor.x + from.x
                    y: editor.y + from.y + from.height - 2
                    width: to.x - from.x
                    height: 4
                    source: "images/spell-wave.svg"
                    sourceSize: Qt.size(6, 4)
                    fillMode: Image.Tile
                    horizontalAlignment: Image.AlignLeft
                }
            }

            // The numbers of the titles, at the margin, in the room the titles leave before
            // them (Document::numberRoom), as in Word. They are not part of the text, so that
            // they follow the titles when these change.
            Repeater {
                model: doc.numbered ? writer.contents : []

                delegate: Text {
                    id: headingNumber

                    required property var modelData

                    objectName: "headingNumber-" + modelData.number
                    readonly property rect place: doc.revision + editor.contentHeight + editor.width >= 0
                            ? editor.positionToRectangle(modelData.position) : Qt.rect(0, 0, 0, 0)
                    x: editor.x + editor.textMargin
                    y: editor.y + place.y + (place.height - height) / 2
                    text: modelData.number
                    color: Theme.label
                    font.family: editor.font.family
                    font.pointSize: Math.round(editor.font.pointSize
                                               * [1, 1.85, 1.5, 1.25, 1.1][modelData.level] * 2) / 2
                    font.bold: true
                }
            }
        }
    }

    // Where one is in the document: the headings, with the one under the cursor
    // marked. After the page in this file, so that Tab comes here from the text.
    Rectangle {
        id: contentsPanel

        objectName: "contents"
        anchors.top: toolbar.bottom
        anchors.bottom: statusBar.top
        anchors.left: parent.left
        anchors.margins: 16
        anchors.topMargin: 14
        anchors.bottomMargin: 0
        // A TXT file has no titles. Search takes its place while it is open.
        visible: !writer.plain && !writer.searching && !writer.spelling && !writer.asking
        width: writer.plain || writer.searching || writer.spelling || writer.asking
               ? 0 : Math.min(280, Math.max(160, writer.width * 0.2))
        radius: Theme.cardRadius
        color: Theme.panel
        border.color: Theme.line

        // The name of the panel, which must not look like one of the titles under it:
        // small, spaced capitals in the colour of labels, and a line below.
        Text {
            id: contentsTitle

            x: 22
            y: 20
            text: "Table of contents"
            color: Theme.label
            font.pixelSize: 13
            font.bold: true
            font.capitalization: Font.AllUppercase
            font.letterSpacing: 1.2
        }
        Rectangle {
            id: contentsLine

            anchors.top: contentsTitle.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 18
            anchors.topMargin: 12
            height: 1
            color: Theme.line
        }

        Text {
            objectName: "contentsHint"
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: contentsLine.bottom
            anchors.margins: 22
            anchors.topMargin: 14
            visible: writer.contents.length === 0
            wrapMode: Text.Wrap
            text: "Your headings will appear here."
            color: Theme.muted
            font.pixelSize: 15
        }

        ListView {
            id: contentsList

            objectName: "contentsList"
            anchors.top: contentsLine.bottom
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 8
            anchors.topMargin: 8
            clip: true
            spacing: 2
            model: writer.contents
            activeFocusOnTab: count > 0
            boundsBehavior: Flickable.StopAtBounds
            onActiveFocusChanged: {
                if (activeFocus)
                    currentIndex = Math.max(0, writer.here)
            }
            Keys.onReturnPressed: writer.goToHeading(currentIndex)
            Keys.onEnterPressed: writer.goToHeading(currentIndex)
            Keys.onUpPressed: currentIndex = Math.max(0, currentIndex - 1)
            Keys.onDownPressed: currentIndex = Math.min(count - 1, currentIndex + 1)
            // Not the list itself, which would lose the place when it changes.
            KeyNavigation.backtab: editor

            delegate: Rectangle {
                id: entry

                required property int index
                required property var modelData

                objectName: "toc-" + index
                width: contentsList.width
                height: 36
                radius: 8
                color: index === writer.here ? Theme.accentSoft : "transparent"
                border.color: contentsList.activeFocus && ListView.isCurrentItem
                              ? Theme.focus : "transparent"
                border.width: 3

                Text {
                    x: 10 + (entry.modelData.level - 1) * 14
                    width: parent.width - x - pageOfEntry.width - 14
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    // What somebody wrote in the document, after its number if it has one.
                    textFormat: Text.PlainText
                    text: (entry.modelData.number !== "" ? entry.modelData.number + "  " : "")
                          + entry.modelData.text
                    color: Theme.text
                    font.pixelSize: entry.modelData.level === 1 ? 17 : 16
                    font.bold: entry.modelData.level === 1
                }
                // The page that the title is on.
                Text {
                    id: pageOfEntry

                    objectName: "tocPage-" + entry.index
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    visible: writer.paged
                    width: writer.paged ? implicitWidth : 0
                    text: writer.contentPages[entry.index] ?? ""
                    color: Theme.label
                    font.pixelSize: 15
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        contentsList.currentIndex = entry.index
                        writer.goToHeading(entry.index)
                    }
                }
            }
        }
    }

    SearchPanel {
        id: finder

        anchors.top: toolbar.bottom
        anchors.bottom: statusBar.top
        anchors.left: parent.left
        anchors.margins: 16
        anchors.topMargin: 14
        anchors.bottomMargin: 0
        visible: writer.searching
        width: visible ? Math.min(280, Math.max(250, writer.width * 0.22)) : 0
        count: writer.matches.length
        current: writer.matchAt
        onSearched: text => writer.searchFor(text)
        onStepped: by => writer.stepMatch(by)
        onCloseRequested: writer.closeSearch()
    }

    SpellingPanel {
        id: speller

        anchors.top: toolbar.bottom
        anchors.bottom: statusBar.top
        anchors.left: parent.left
        anchors.margins: 16
        anchors.topMargin: 14
        anchors.bottomMargin: 0
        visible: writer.spelling
        width: visible ? Math.min(280, Math.max(250, writer.width * 0.22)) : 0
        word: writer.misspelt.word ?? ""
        suggestions: writer.misspelt.word ? Spelling.suggest(writer.misspelt.word) : []
        onReplaced: text => writer.correctMisspelt(text)
        onAdded: writer.keepMisspelt(true)
        onIgnored: writer.keepMisspelt(false)
        onSkipped: {
            writer.showMisspelt(doc.nextMisspelt(writer.misspelt.end))
            speller.start()
        }
        onCloseRequested: writer.closeSpelling()
    }

    AskPanel {
        id: askPanel

        anchors.top: toolbar.bottom
        anchors.bottom: statusBar.top
        anchors.left: parent.left
        anchors.margins: 16
        anchors.topMargin: 14
        anchors.bottomMargin: 0
        visible: writer.asking
        width: visible ? Math.min(280, Math.max(250, writer.width * 0.22)) : 0
        name: writer.asked ? (AssistantList.find(writer.asked.key)?.name ?? "") : ""
        question: writer.askedShort()
        text: writer.asked?.text ?? ""
        answer: writer.answerReady ? Assistants.readable : ""
        onPutWanted: writer.putAnswer()
        onPassWanted: writer.passAnswer()
        onAgainWanted: writer.askWanted(writer.asked.key, writer.asked.question + "\n\n" + writer.asked.text)
    }

    Item {
        id: statusBar

        anchors.bottom: parent.bottom
        width: parent.width
        height: 44

        Text {
            objectName: "documentInfo"
            x: 24
            anchors.verticalCenter: parent.verticalCenter
            text: (doc.notice === "" ? "" : doc.notice + " · ") + doc.words + (doc.words === 1 ? " word" : " words") + " · "
                  + doc.characters + (doc.characters === 1 ? " character" : " characters")
                  + (writer.paged ? " · " + writer.pageCount + (writer.pageCount === 1 ? " page" : " pages") : "")
            color: Theme.label
            font.pixelSize: 15
        }
        Text {
            objectName: "deckAdded"
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            visible: writer.addedToDeck
            text: "Added to On Deck"
            color: Theme.ok
            font.pixelSize: 15
            font.bold: true
        }
        Timer {
            id: deckNotice

            interval: 3000
            onTriggered: writer.addedToDeck = false
        }
        Text {
            objectName: "saveStatus"
            anchors.right: parent.right
            anchors.rightMargin: 24
            anchors.verticalCenter: parent.verticalCenter
            text: writer.problem !== "" ? writer.problem
                  : writer.unwritten ? "Saving…"
                  : writer.lastSaved ? "Saved " + writer.lastSaved.toLocaleString(Qt.locale("en_GB"), "d MMM HH:mm")
                                     : "Saved automatically"
            color: writer.problem !== "" ? Theme.danger : Theme.label
            font.pixelSize: 15
        }
    }

    // Only shown if writing the file fails, so that nothing is lost unnoticed.
    Sheet {
        id: failed

        title: "The document could not be saved"
        panelHeight: 210
        onDismissed: writer.closeSheet(failed)

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: writer.problem
            color: Theme.muted
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: discard

                objectName: "discardButton"
                text: "Close without saving"
                KeyNavigation.tab: keep
                KeyNavigation.backtab: keep
                onClicked: writer.finish()
            }
            BarButton {
                id: keep

                objectName: "keepButton"
                text: "Keep editing"
                KeyNavigation.tab: discard
                KeyNavigation.backtab: discard
                onClicked: writer.closeSheet(failed)
            }
        }
    }

    Sheet {
        id: linkSheet

        title: "Add link"
        panelHeight: 230
        onDismissed: writer.closeSheet(linkSheet)

        Rectangle {
            width: parent.width
            height: 48
            radius: 8
            color: Theme.panel
            border.color: Theme.focus
            border.width: linkField.activeFocus ? 3 : 0

            TextInput {
                id: linkField

                objectName: "linkField"
                anchors.fill: parent
                anchors.margins: 12
                verticalAlignment: TextInput.AlignVCenter
                clip: true
                color: Theme.text
                selectByMouse: true
                font.pixelSize: 17
                inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
                KeyNavigation.tab: linkCancel
                KeyNavigation.backtab: linkAdd
                onAccepted: writer.addLink()
            }
        }
        Text {
            id: linkError

            y: 56
            color: Theme.danger
            font.pixelSize: 15
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: linkCancel

                text: "Cancel"
                KeyNavigation.tab: linkAdd
                KeyNavigation.backtab: linkField
                onClicked: writer.closeSheet(linkSheet)
            }
            BarButton {
                id: linkAdd

                text: "Add"
                KeyNavigation.tab: linkField
                KeyNavigation.backtab: linkCancel
                onClicked: writer.addLink()
            }
        }
    }

    AskSheet {
        id: askSheet

        onAsked: (key, question) => {
            writer.sendAsk(key, question)
        }
        onCancelled: editor.forceActiveFocus()
    }

    DeckSheet {
        id: deckSheet

        onAccepted: text => {
            // Where it was written, so that one can go back to it.
            Deck.add({ kind: "note", title: text, source: doc.name,
                       from: doc.path ?? "" })
            writer.addedToDeck = true
            deckNotice.restart()
            editor.forceActiveFocus()
        }
        onCancelled: editor.forceActiveFocus()
    }

    FunctionWindow {
        id: functions

        onDismissed: {
            functions.visible = false
            writer.functionTable?.focusGrid()
        }
        onInserted: formula => {
            functions.visible = false
            writer.functionTable?.insertFormula(formula)
        }
        onPickRequested: key => {
            functions.visible = false
            writer.functionTable?.startPicking(key, functions.values[key] ?? "")
        }
    }

    // The number of rows and columns, written, for those who prefer that to dragging.
    Sheet {
        id: sizeSheet

        objectName: "sizeSheet"
        title: "Size of the table"
        panelWidth: 460
        panelHeight: 280
        onDismissed: {
            sizeSheet.visible = false
            writer.sizeTable?.focusGrid()
        }

        component NumberRow: Row {
            id: numberRow

            property alias field: input
            property string label
            property Item after
            property Item before

            height: 48
            spacing: 12

            Text {
                width: 110
                anchors.verticalCenter: parent.verticalCenter
                text: numberRow.label
                color: Theme.text
                font.pixelSize: 17
            }
            Rectangle {
                width: 120
                height: 48
                radius: 8
                color: Theme.panel
                border.color: input.activeFocus ? Theme.focus : Theme.edge
                border.width: input.activeFocus ? 3 : 2

                TextInput {
                    id: input

                    anchors.fill: parent
                    anchors.margins: 12
                    verticalAlignment: TextInput.AlignVCenter
                    color: Theme.text
                    selectByMouse: true
                    font.pixelSize: 17
                    KeyNavigation.tab: numberRow.after
                    KeyNavigation.backtab: numberRow.before
                    inputMethodHints: Qt.ImhDigitsOnly
                    validator: IntValidator { bottom: 1; top: 99 }
                    onAccepted: writer.applySize()
                }
            }
        }

        Column {
            spacing: 12

            NumberRow {
                id: rowsRow

                label: "Rows"
                field.objectName: "rowsField"
                after: columnsRow.field
                before: sizeApply
            }
            NumberRow {
                id: columnsRow

                label: "Columns"
                field.objectName: "columnsField"
                after: sizeCancel
                before: rowsRow.field
            }
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: sizeCancel

                objectName: "sizeCancel"
                text: "Cancel"
                KeyNavigation.tab: sizeApply
                KeyNavigation.backtab: columnsRow.field
                onClicked: {
                    sizeSheet.visible = false
                    writer.sizeTable?.focusGrid()
                }
            }
            BarButton {
                id: sizeApply

                objectName: "sizeApply"
                text: "Apply"
                KeyNavigation.tab: rowsRow.field
                KeyNavigation.backtab: sizeCancel
                onClicked: writer.applySize()
            }
        }
    }

    // Asked before a table and what is in it are thrown away.
    Sheet {
        id: removeSheet

        objectName: "removeTableSheet"
        title: writer.doomedPicture ? "Remove this picture?" : "Remove this table?"
        panelHeight: 210
        onDismissed: {
            removeSheet.visible = false
            writer.doomed?.focusGrid()
        }

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: writer.doomedPicture ? "The picture is removed from the document."
                                       : "The table and what is written in it are removed from the document."
            color: Theme.muted
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: keepTable

                objectName: "keepTable"
                text: "Keep it"
                KeyNavigation.tab: deleteTable
                KeyNavigation.backtab: deleteTable
                onClicked: {
                    removeSheet.visible = false
                    writer.doomed?.focusGrid()
                }
            }
            BarButton {
                id: deleteTable

                objectName: "deleteTable"
                danger: true
                text: writer.doomedPicture ? "Remove picture" : "Remove table"
                KeyNavigation.tab: keepTable
                KeyNavigation.backtab: keepTable
                onClicked: writer.confirmRemoveTable()
            }
        }
    }

    ImagePicker {
        id: pictureSheet

        folderModel: writer.folderModel
        onDismissed: writer.closeSheet(pictureSheet)
        onPicked: path => {
            writer.addPicture(path)
            writer.closeSheet(pictureSheet)
        }
    }

    RenameSheet {
        id: renamer

        noun: "document"
        root: writer.folderModel.documentsPath
        folder: doc.path === "" ? root : writer.folderModel.parentOf(doc.path)
        kinds: doc.kind === "html" ? ["HTML", "DOCX", "TXT"] : ["DOCX", "TXT"]
        losses: ({TXT: "A TXT file is plain text. Pictures, tables and all formatting are removed from the document for good."})
        onChosen: (name, kind) => {
            const error = writer.renameTo(name, kind)
            if (error !== "")
                problem = error
            else
                visible = false
        }
        onVisibleChanged: {
            if (!visible)
                editor.forceActiveFocus()
        }
    }

    // Take a tour, under the ?: titles and the table of contents, search and spelling,
    // pictures and tables, and plain text.
    Tour {
        id: tour

        objectName: "writerTour"
        steps: [
            { target: null, title: "Inks", pictures: ["images/apps/inks.png"],
              text: "A word processor for letters, notes and reports, with what you need most. "
                    + "Your writing is saved automatically." },
            { target: [styleChoice, fontChoice, sizeChoice], title: "Titles and text",
              text: "Choose Title 1 to 4 for headings, and the font and size of your text. "
                    + "The buttons beside them make text bold, coloured or a list." },
            { target: contentsPanel, title: "Table of contents", sample: sampleContents,
              text: "Your titles are listed here as you write, with the page each is on. "
                    + "Press one to go to it." },
            { target: header.menuButton, title: "Search and spelling", sample: sampleSpelling,
              link: "Add a spell check language",
              follow: () => writer.settingsWanted("Regional settings"),
              text: "Under the gear. Search finds words in the document. Spelling goes through "
                    + "words that may be misspelt: they have a wavy line, and a right-click or a "
                    + "long press on one shows suggestions." },
            { target: [imageButton, tableButton], title: "Pictures and tables", sample: sampleObjects,
              text: "Add a picture from your files, or a table. Drag them into place and pull a "
                    + "corner to resize a picture. A table works like Cells: colours, sums and "
                    + "the other functions." },
            { target: header.renameButton, title: "Plain text",
              text: "The pencil changes the name and the kind of file. Plain text (TXT) is only "
                    + "the words, without formatting, pictures or tables, and opens in any program." },
            { target: header.helpButton, title: "Help",
              text: "Take this tour again from here whenever you like." }
        ]
    }

    // A made-up table of contents in the tour, as the list looks.
    Component {
        id: sampleContents

        Column {
            spacing: 2

            Repeater {
                model: [{ level: 1, text: "1  Introduction", page: "1" },
                        { level: 2, text: "1.1  Background", page: "1" },
                        { level: 1, text: "2  The plan", page: "2" }]

                delegate: Rectangle {
                    id: sampleEntry

                    required property var modelData
                    required property int index

                    width: 280
                    height: 34
                    radius: 8
                    color: index === 0 ? Theme.accentSoft : "transparent"

                    Text {
                        x: 10 + (sampleEntry.modelData.level - 1) * 14
                        anchors.verticalCenter: parent.verticalCenter
                        text: sampleEntry.modelData.text
                        color: Theme.text
                        font.pixelSize: sampleEntry.modelData.level === 1 ? 17 : 16
                        font.bold: sampleEntry.modelData.level === 1
                    }
                    Text {
                        anchors.right: parent.right
                        anchors.rightMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        text: sampleEntry.modelData.page
                        color: Theme.label
                        font.pixelSize: 15
                    }
                }
            }
        }
    }

    // A made-up picture and table in the tour: the picture chosen, with its corner to
    // pull, and a table with a sum.
    Component {
        id: sampleObjects

        Row {
            spacing: 18

            Item {
                width: 132
                height: 102

                Rectangle {
                    x: 6
                    y: 6
                    width: 120
                    height: 90
                    radius: 4
                    clip: true
                    color: Theme.sand
                    border.color: Theme.focus
                    border.width: 2

                    Image {
                        anchors.fill: parent
                        anchors.margins: 2
                        source: "images/scenery/lake.svg"
                        sourceSize.height: 90
                        fillMode: Image.PreserveAspectCrop
                        horizontalAlignment: Image.AlignRight
                    }
                }
                Rectangle {
                    x: 116
                    y: 86
                    width: 18
                    height: 18
                    radius: 9
                    color: Theme.focus
                    border.color: Theme.panel
                    border.width: 3
                }
            }
            Grid {
                anchors.verticalCenter: parent.verticalCenter
                columns: 2
                spacing: -1

                Repeater {
                    model: ["Coffee", "4.50", "Bread", "3.20", "Total", "7.70"]

                    delegate: Rectangle {
                        id: sampleCell

                        required property string modelData
                        required property int index

                        width: index % 2 === 0 ? 86 : 70
                        height: 30
                        color: index === 5 ? Theme.accentSoft : Theme.panel
                        border.color: Theme.line
                        border.width: 1

                        Text {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            verticalAlignment: Text.AlignVCenter
                            horizontalAlignment: sampleCell.index % 2 === 1 ? Text.AlignRight : Text.AlignLeft
                            text: sampleCell.modelData
                            color: Theme.text
                            font.pixelSize: 15
                            font.bold: sampleCell.index >= 4
                        }
                    }
                }
            }
        }
    }

    // A made-up sentence in the tour, with a word marked as misspelt.
    Component {
        id: sampleSpelling

        Row {
            spacing: 5

            Text {
                text: "Thank you for the"
                color: Theme.text
                font.pixelSize: 18
            }
            Text {
                id: wrongWord

                text: "lettre"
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

    // About Inks, from the ?.
    AboutSheet {
        id: aboutSheet

        app: "Inks"
        picture: "images/welcome/inks-about.jpg"
        text: "A word processor for letters, notes and reports. It opens and saves Word "
              + "documents (DOCX) and plain text (TXT), and saves your writing automatically."
    }

    // As Inks is started, until it is turned off.
    Welcome {
        id: welcome

        objectName: "writerWelcome"
        picture: "images/welcome/inks.jpg"
        app: "inks"
        onTourWanted: tour.begin(editor)
        onDismissed: editor.forceActiveFocus()
    }
}
