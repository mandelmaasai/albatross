pragma ComponentBehavior: Bound

import QtQuick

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
    property string problem: ""
    // A file that could not be read must never be written over.
    property bool unreadable: false
    property var lastSaved: null
    // What to do once the document has been closed.
    property var afterClose: null

    signal closed()
    // A step of the breadcrumb was chosen.
    signal folderRequested(string path)

    // Saves, then shows that folder in Diggy.
    function showFolder(path) {
        if (save())
            folderRequested(path)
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

    // Gives the document the name in the field.
    function rename() {
        if (unreadable || header.nameField.text === doc.name)
            return true
        const old = doc.path
        const error = doc.save(header.nameField.text)
        problem = error
        if (error !== "")
            return false
        if (old !== "")
            Deck.moved(old, doc.path)
        header.nameField.text = doc.name
        lastSaved = new Date()
        return true
    }

    // Writes everything. False only if the text could not be written: a name
    // that cannot be used leaves the text under the old one.
    function save() {
        autosave.stop()
        const named = rename()
        const written = writeText()
        if (named && written && !unreadable)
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
        // Reading the revision makes bindings ask again after every edit.
        const chosen = doc.revision >= 0 && editor.selectionStart === editor.selectionEnd
                     && doc.pendingPosition === editor.cursorPosition
        return (chosen ? doc.pending[name] : undefined) ?? editor.cursorSelection.font[name]
    }

    function inList(numbered) {
        return doc.revision >= 0 && doc.inList(editor.cursorPosition, numbered)
    }

    function setFormat(name, value) {
        doc.format(editor.selectionStart, editor.selectionEnd, name, value)
    }

    function toggleStyle(style) {
        setFormat(style, !current(style))
    }

    function align(alignment) {
        doc.setAlignment(editor.selectionStart, editor.selectionEnd, alignment)
    }

    function toggleList(numbered) {
        doc.toggleList(editor.selectionStart, editor.selectionEnd, numbered)
    }

    function askForLink() {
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
        if (filePath === "") {
            doc.begin(newIn)
        } else {
            problem = doc.load(filePath)
            unreadable = problem !== ""
        }
        header.nameField.text = doc.name
        if (filePath !== "" && problem === "" && !isNew && doc.notice === "")
            lastSaved = folderModel.modifiedAt(filePath)
        editor.cursorPosition = 0
        editor.forceActiveFocus()
    }

    Keys.onPressed: event => {
        if (event.key !== Qt.Key_Escape)
            return
        if (!event.isAutoRepeat)
            header.homeButton.startClosing()
        event.accepted = true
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
        id: autosave

        interval: 1500
        onTriggered: {
            if (writer.writeText() && header.nameField.text === doc.name)
                writer.problem = ""
        }
    }

    Shortcut {
        sequences: [StandardKey.Save]
        onActivated: writer.save()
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
        icon: "images/apps/inks.svg"
        homeObjectName: "writerHomeButton"
        root: writer.folderModel.documentsPath
        folder: doc.path === "" ? root : writer.folderModel.parentOf(doc.path)
        next: fontChoice
        previous: linkButton
        onHomeClicked: writer.requestClose()
        onFolderChosen: folderPath => writer.showFolder(folderPath)
        onNameDone: writer.rename()
        onNameAccepted: {
            if (writer.rename())
                editor.forceActiveFocus()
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

        checked: editor.cursorSelection.alignment === alignment
        onClicked: writer.align(alignment)
    }

    Flow {
        id: toolbar

        anchors.top: header.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 12
        anchors.topMargin: 0
        spacing: 2
        z: 5

        Choice {
            id: fontChoice

            width: 180
            options: ["Arial", "Times New Roman", "Courier New"]
            value: writer.current("family")
            KeyNavigation.tab: sizeChoice
            KeyNavigation.backtab: header.nameField
            onChosen: family => {
                writer.setFormat("family", family)
                editor.forceActiveFocus()
            }
        }
        Choice {
            id: sizeChoice

            options: [10, 12, 14, 18, 24, 32]
            value: writer.current("pointSize")
            KeyNavigation.tab: boldButton
            KeyNavigation.backtab: fontChoice
            onChosen: points => {
                writer.setFormat("pointSize", points)
                editor.forceActiveFocus()
            }
        }
        Divider {}
        ToolButton {
            id: boldButton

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

            text: "U"
            textFont.pixelSize: 22
            textFont.underline: true
            checked: writer.current("underline")
            KeyNavigation.tab: leftButton
            KeyNavigation.backtab: italicButton
            onClicked: writer.toggleStyle("underline")
        }
        Divider {}
        AlignButton {
            id: leftButton

            icon: "images/editor/align-left.svg"
            alignment: Qt.AlignLeft
            KeyNavigation.tab: centerButton
            KeyNavigation.backtab: underlineButton
        }
        AlignButton {
            id: centerButton

            icon: "images/editor/align-center.svg"
            alignment: Qt.AlignHCenter
            KeyNavigation.tab: rightButton
            KeyNavigation.backtab: leftButton
        }
        AlignButton {
            id: rightButton

            icon: "images/editor/align-right.svg"
            alignment: Qt.AlignRight
            KeyNavigation.tab: justifyButton
            KeyNavigation.backtab: centerButton
        }
        AlignButton {
            id: justifyButton

            icon: "images/editor/align-justify.svg"
            alignment: Qt.AlignJustify
            KeyNavigation.tab: bulletButton
            KeyNavigation.backtab: rightButton
        }
        Divider {}
        ToolButton {
            id: bulletButton

            icon: "images/editor/bullets.svg"
            checked: writer.inList(false)
            KeyNavigation.tab: numberButton
            KeyNavigation.backtab: justifyButton
            onClicked: writer.toggleList(false)
        }
        ToolButton {
            id: numberButton

            icon: "images/editor/numbers.svg"
            checked: writer.inList(true)
            KeyNavigation.tab: undoButton
            KeyNavigation.backtab: bulletButton
            onClicked: writer.toggleList(true)
        }
        Divider {}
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
        Divider {}
        ToolButton {
            id: imageButton

            icon: "images/editor/image.svg"
            KeyNavigation.tab: linkButton
            KeyNavigation.backtab: redoButton
            onClicked: pictureSheet.openAt(writer.folderModel.parentOf(doc.path))
        }
        ToolButton {
            id: linkButton

            icon: "images/editor/link.svg"
            KeyNavigation.tab: editor
            KeyNavigation.backtab: imageButton
            onClicked: writer.askForLink()
        }
    }

    Rectangle {
        anchors.top: toolbar.bottom
        anchors.bottom: statusBar.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 12
        anchors.bottomMargin: 0
        radius: 12
        color: Theme.panel
        border.color: Theme.line

        Flickable {
            id: page

            function reveal(area) {
                if (contentY > area.y)
                    contentY = area.y
                else if (contentY + height < area.y + area.height + 2 * editor.y)
                    contentY = area.y + area.height + 2 * editor.y - height
            }

            anchors.fill: parent
            anchors.margins: 1
            contentWidth: width
            contentHeight: editor.height + 2 * editor.y
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            TextEdit {
                id: editor

                objectName: "editorText"
                x: Math.min(64, page.width * 0.06)
                y: 40
                width: page.width - 2 * x
                height: Math.max(implicitHeight, page.height - 2 * y)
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
                KeyNavigation.backtab: linkButton

                onCursorRectangleChanged: page.reveal(cursorRectangle)

                Keys.onPressed: event => {
                    if (event.matches(StandardKey.Paste)) {
                        doc.paste(selectionStart, selectionEnd)
                        event.accepted = true
                    }
                }
            }

            Text {
                x: editor.x
                y: editor.y
                visible: editor.length === 0
                text: "Start writing…"
                color: Theme.muted
                font.family: editor.font.family
                font.pointSize: editor.font.pointSize
            }
        }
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
            color: Theme.label
            font.pixelSize: 15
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

    ImagePicker {
        id: pictureSheet

        folderModel: writer.folderModel
        onDismissed: writer.closeSheet(pictureSheet)
        onPicked: path => {
            writer.problem = doc.insertImage(editor.cursorPosition, path)
            writer.closeSheet(pictureSheet)
        }
    }
}
