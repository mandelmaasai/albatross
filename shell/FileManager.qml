pragma ComponentBehavior: Bound

import QtQuick
import Qt.labs.folderlistmodel

// Diggy, the file manager: a folder tree to the left and the contents of the current folder to the right.
// Documents are opened in Inks, on top of Diggy.
FocusScope {
    id: files

    objectName: "files"

    property string currentPath: folders.documentsPath
    property string documentPath: ""
    property bool documentIsNew: false
    // Set when Inks was started from the home screen, with a new document.
    property bool fromHome: false
    property string message: ""
    readonly property bool editing: writerLoader.active
    readonly property bool unsaved: (writerLoader.item as Editor)?.dirty ?? false

    signal homeClicked()

    function startInks() {
        fromHome = true
    }

    function openDocument(path, isNew) {
        documentIsNew = isNew
        documentPath = path
    }

    // Closes an open document, asking about unsaved changes. Without a document
    // there is nothing to lose, and the given function runs at once.
    function requestLeave(then) {
        const writer = writerLoader.item as Editor
        if (writer)
            writer.requestClose(then)
        else
            then()
    }

    function createDocument() {
        menu.visible = false
        const path = folders.createDocument(currentPath)
        if (path === "") {
            message = "The document could not be created."
            tree.forceActiveFocus()
            return
        }
        openDocument(path, true)
    }

    function show(path) {
        if (!folders.isFolder(path))
            return
        currentPath = path
        message = ""
        list.currentIndex = 0
        if (path !== folders.documentsPath) {
            tree.expandToIndex(folders.indexOf(path))
            Qt.callLater(revealCurrent)
        }
    }

    function revealCurrent() {
        tree.forceLayout()
        const row = tree.rowAtIndex(folders.indexOf(currentPath))
        if (row >= 0)
            tree.positionViewAtRow(row, TableView.Contain)
    }

    // The row of the current folder in the tree, or -1 for the home folder.
    function currentRow() {
        return currentPath === folders.documentsPath
                ? -1 : tree.rowAtIndex(folders.indexOf(currentPath))
    }

    function showRow(row) {
        if (row < 0)
            show(folders.documentsPath)
        else if (row < tree.rows)
            show(folders.pathOf(tree.index(row, 0)))
    }

    function openMenu() {
        menu.visible = true
        folderItem.forceActiveFocus()
    }

    function closeMenu() {
        menu.visible = false
        createButton.forceActiveFocus()
    }

    function askForFolderName() {
        menu.visible = false
        nameInput.text = "New folder"
        errorText.text = ""
        dialog.visible = true
        nameInput.forceActiveFocus()
        nameInput.selectAll()
    }

    function closeDialog() {
        dialog.visible = false
        tree.forceActiveFocus()
    }

    function createFolder() {
        const name = nameInput.text.trim()
        const error = folders.createFolder(currentPath, name)
        if (error !== "") {
            errorText.text = error
            nameInput.forceActiveFocus()
            return
        }
        const created = currentPath + "/" + name
        closeDialog()
        show(created)
    }

    Component.onCompleted: tree.forceActiveFocus()

    Keys.onEscapePressed: event => {
        if (files.documentPath === "" && !event.isAutoRepeat)
            homeButton.startClosing()
    }

    FolderModel {
        id: folders
    }

    // Only used to tell which files Inks can open.
    Document {
        id: reader
    }

    Rectangle {
        anchors.fill: parent
        color: "#26344f"

        // Keeps the home screen underneath from reacting to the mouse.
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    Rectangle {
        id: topBar

        width: parent.width
        height: 64
        color: "#1b2742"

        Row {
            id: buttons

            x: 8
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            HomeButton {
                id: homeButton

                objectName: "homeButton"
                KeyNavigation.tab: createButton
                KeyNavigation.backtab: list
                onClicked: files.homeClicked()
            }
            BarButton {
                id: createButton

                objectName: "createButton"
                anchors.verticalCenter: parent.verticalCenter
                text: "+ Create"
                KeyNavigation.tab: tree
                KeyNavigation.backtab: homeButton
                onClicked: menu.visible ? files.closeMenu() : files.openMenu()
            }
        }

        Text {
            anchors.left: buttons.right
            anchors.right: parent.right
            anchors.margins: 16
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideLeft
            text: "My documents" + files.currentPath.substring(folders.documentsPath.length)
            color: "#c8d3ea"
            font.pixelSize: 18
        }
    }

    Rectangle {
        id: sidebar

        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        width: Math.min(280, parent.width * 0.4)
        color: "#202d4a"

        Rectangle {
            id: homeRow

            readonly property bool current: files.currentPath === folders.documentsPath

            x: 4
            y: 4
            width: parent.width - 8
            height: 44
            radius: 8
            color: current ? "#33ffffff" : "transparent"
            border.color: "#9cc8ff"
            border.width: current && tree.activeFocus ? 3 : 0

            Text {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                text: "My documents"
                color: "white"
                font.pixelSize: 18
                font.bold: true
            }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    tree.forceActiveFocus()
                    files.show(folders.documentsPath)
                }
            }
        }

        TreeView {
            id: tree

            objectName: "folderTree"
            anchors.fill: parent
            anchors.topMargin: 52
            anchors.leftMargin: 4
            anchors.rightMargin: 4
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            activeFocusOnTab: true
            keyNavigationEnabled: false
            pointerNavigationEnabled: false
            model: folders
            rootIndex: folders.documentsIndex
            // The file system model also has size, type and date columns.
            columnWidthProvider: column => column === 0 ? tree.width : 0
            onWidthChanged: Qt.callLater(forceLayout)

            KeyNavigation.tab: list
            KeyNavigation.backtab: createButton

            Keys.onPressed: event => {
                const row = files.currentRow()
                switch (event.key) {
                case Qt.Key_Up:
                    if (row >= 0)
                        files.showRow(row - 1)
                    break
                case Qt.Key_Down:
                    files.showRow(row + 1)
                    break
                case Qt.Key_Right:
                    if (row >= 0 && !tree.isExpanded(row))
                        tree.expand(row)
                    else
                        list.forceActiveFocus()
                    break
                case Qt.Key_Left:
                    if (row >= 0 && tree.isExpanded(row))
                        tree.collapse(row)
                    else
                        files.show(folders.parentOf(files.currentPath))
                    break
                case Qt.Key_Backspace:
                    files.show(folders.parentOf(files.currentPath))
                    break
                case Qt.Key_Return:
                case Qt.Key_Enter:
                    list.forceActiveFocus()
                    break
                default:
                    return
                }
                event.accepted = true
            }

            delegate: Rectangle {
                id: node

                required property bool expanded
                required property bool hasChildren
                required property int depth
                required property int row
                required property string fileName
                required property string filePath

                readonly property bool current: filePath === files.currentPath

                implicitWidth: tree.width
                implicitHeight: 44
                radius: 8
                color: current ? "#33ffffff" : "transparent"
                border.color: "#9cc8ff"
                border.width: current && tree.activeFocus ? 3 : 0

                Text {
                    id: label

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: 44 + node.depth * 18
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    text: node.fileName
                    color: "white"
                    font.pixelSize: 17
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        tree.forceActiveFocus()
                        files.show(node.filePath)
                    }
                }

                // Expands and collapses. Large enough to hit with a finger.
                Item {
                    x: node.depth * 18
                    width: 44
                    height: 44
                    visible: node.hasChildren

                    Text {
                        anchors.centerIn: parent
                        text: node.expanded ? "▾" : "▸"
                        color: "#c8d3ea"
                        font.pixelSize: 18
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: tree.toggleExpanded(node.row)
                    }
                }
            }
        }
    }

    ListView {
        id: list

        objectName: "fileList"
        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: sidebar.right
        anchors.right: parent.right
        anchors.margins: 8
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true

        KeyNavigation.tab: homeButton
        KeyNavigation.backtab: tree

        function openCurrent() {
            if (currentItem)
                (currentItem as FileRow).open()
        }

        Keys.onPressed: event => {
            switch (event.key) {
            case Qt.Key_Return:
            case Qt.Key_Enter:
                if (!event.isAutoRepeat)
                    openCurrent()
                break
            case Qt.Key_Backspace:
                files.show(folders.parentOf(files.currentPath))
                break
            case Qt.Key_Left:
                tree.forceActiveFocus()
                break
            default:
                return
            }
            event.accepted = true
        }

        model: FolderListModel {
            folder: folders.urlOf(files.currentPath)
            showDirsFirst: true
            showHidden: false
            showDotAndDotDot: false
        }

        delegate: FileRow {}
    }

    component FileRow: Rectangle {
        id: fileRow

        required property int index
        required property string fileName
        required property string filePath
        required property bool fileIsDir

        readonly property bool current: ListView.isCurrentItem

        // Folders and documents can be opened so far.
        function open() {
            if (fileIsDir)
                files.show(filePath)
            else if (reader.isDocument(filePath))
                files.openDocument(filePath, false)
            else
                files.message = "Albatross cannot open this kind of file yet."
        }

        width: ListView.view.width
        height: 48
        radius: 8
        color: current ? "#22ffffff" : "transparent"
        border.color: "#9cc8ff"
        border.width: current && ListView.view.activeFocus ? 3 : 0

        Image {
            x: 10
            anchors.verticalCenter: parent.verticalCenter
            source: fileRow.fileIsDir ? "images/apps/files.svg"
                    : fileRow.fileName.endsWith(".html") ? "images/apps/documents.svg"
                    : "images/file.svg"
            sourceSize: Qt.size(32, 32)
        }
        Text {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 54
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideMiddle
            text: fileRow.fileName
            color: "white"
            font.pixelSize: 18
        }
        MouseArea {
            anchors.fill: parent
            onClicked: {
                fileRow.ListView.view.currentIndex = fileRow.index
                fileRow.ListView.view.forceActiveFocus()
                fileRow.open()
            }
        }
    }

    Text {
        anchors.centerIn: list
        visible: list.count === 0
        text: "This folder is empty"
        color: "#8fa0c4"
        font.pixelSize: 18
    }

    Rectangle {
        anchors.horizontalCenter: list.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 16
        width: note.implicitWidth + 32
        height: 40
        radius: 20
        color: "#1b2742"
        visible: files.message !== ""

        Text {
            id: note

            anchors.centerIn: parent
            text: files.message
            color: "white"
            font.pixelSize: 16
        }
    }

    // The Create menu.
    Item {
        id: menu

        anchors.fill: parent
        anchors.topMargin: topBar.height
        visible: false

        Keys.onEscapePressed: event => {
            if (!event.isAutoRepeat)
                files.closeMenu()
        }

        MouseArea {
            anchors.fill: parent
            onClicked: files.closeMenu()
        }

        Rectangle {
            x: createButton.x + buttons.x
            width: 200
            height: 120
            radius: 12
            color: "#1b2742"
            border.color: "#55ffffff"

            Column {
                x: 8
                y: 8
                spacing: 8

                BarButton {
                    id: folderItem

                    objectName: "folderItem"
                    width: 184
                    text: "Folder"
                    KeyNavigation.tab: documentItem
                    KeyNavigation.backtab: documentItem
                    KeyNavigation.down: documentItem
                    onClicked: files.askForFolderName()
                }
                BarButton {
                    id: documentItem

                    objectName: "documentItem"
                    width: 184
                    text: "Document"
                    KeyNavigation.tab: folderItem
                    KeyNavigation.backtab: folderItem
                    KeyNavigation.up: folderItem
                    onClicked: files.createDocument()
                }
            }
        }
    }

    Rectangle {
        id: dialog

        anchors.fill: parent
        color: "#c0101828"
        visible: false

        Keys.onEscapePressed: event => {
            if (!event.isAutoRepeat)
                files.closeDialog()
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(440, parent.width - 32)
            height: 220
            radius: 16
            color: "#2a3a5e"

            Column {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 12

                Text {
                    text: "New folder"
                    color: "white"
                    font.pixelSize: 22
                }
                Rectangle {
                    width: parent.width
                    height: 48
                    radius: 8
                    color: "#1b2742"
                    border.color: "#9cc8ff"
                    border.width: nameInput.activeFocus ? 3 : 0

                    TextInput {
                        id: nameInput

                        objectName: "nameInput"
                        anchors.fill: parent
                        anchors.margins: 12
                        verticalAlignment: TextInput.AlignVCenter
                        clip: true
                        color: "white"
                        selectionColor: "#3f7fd8"
                        selectByMouse: true
                        font.pixelSize: 18
                        KeyNavigation.tab: cancelButton
                        KeyNavigation.backtab: confirmButton
                        onAccepted: files.createFolder()
                    }
                }
                Text {
                    id: errorText

                    objectName: "errorText"
                    height: 22
                    color: "#ffb4a8"
                    font.pixelSize: 15
                }
                Row {
                    anchors.right: parent.right
                    spacing: 8

                    BarButton {
                        id: cancelButton

                        text: "Cancel"
                        KeyNavigation.tab: confirmButton
                        KeyNavigation.backtab: nameInput
                        onClicked: files.closeDialog()
                    }
                    BarButton {
                        id: confirmButton

                        text: "Create"
                        KeyNavigation.tab: nameInput
                        KeyNavigation.backtab: cancelButton
                        onClicked: files.createFolder()
                    }
                }
            }
        }
    }

    Loader {
        id: writerLoader

        anchors.fill: parent
        active: files.documentPath !== "" || files.fromHome
        sourceComponent: Editor {
            folderModel: folders
            filePath: files.documentPath
            newIn: folders.documentsPath
            isNew: files.documentIsNew
            focus: true
            onClosed: {
                if (files.fromHome) {
                    files.homeClicked()
                    return
                }
                files.documentPath = ""
                list.forceActiveFocus()
            }
        }
    }
}
