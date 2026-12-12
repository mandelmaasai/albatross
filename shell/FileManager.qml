pragma ComponentBehavior: Bound

import QtQuick
import Qt.labs.folderlistmodel
import "drives.js" as Drives
import "paths.js" as Paths

// Diggy, the file manager: the drives to the left and the contents of the current
// folder to the right. Files are opened in Inks or Cells, on top of Diggy.
FocusScope {
    id: files

    objectName: "files"

    property string currentPath: folders.documentsPath
    property string documentPath: ""
    property bool documentIsNew: false
    // Which app the document is open in: "inks" or "cells".
    property string documentApp: "inks"
    // Set when Inks or Cells was started from the home screen.
    property bool fromHome: false
    property string message: ""
    readonly property bool editing: writerLoader.active

    // The files and folders that are marked for Rename, Move and Delete.
    property var marked: []
    // What is being dragged with the mouse.
    property var dragged: []
    // What the name dialog renames; empty when it makes a new folder.
    property string renaming: ""
    // What Move and Delete are about to act on.
    property var chosen: []

    readonly property alias folderModel: folders
    // Set by Main: whether web pages can be shown inside the window.
    property bool embedded: false
    // The cloud drives that are added, and the one shown. Empty: the hard drive.
    readonly property var cloud: Drives.list.filter(drive => Prefs[drive.key])
    property string drive: ""
    readonly property var shownDrive: Drives.list.find(entry => entry.key === drive)

    signal homeClicked()

    onCurrentPathChanged: marked = []

    function fileName(path) {
        return path.substring(path.lastIndexOf("/") + 1)
    }

    function mark(path) {
        marked = marked.includes(path) ? marked.filter(other => other !== path)
                                       : marked.concat([path])
        message = ""
    }

    // Does the same thing to several, and tells about the first one that failed.
    function forEach(paths, action) {
        let problem = ""
        for (const path of paths) {
            const error = action(path)
            problem = problem || error
        }
        marked = []
        message = problem
    }

    function askForNewName(path) {
        renaming = path
        const name = fileName(path)
        // The ending of a document is not part of what the user calls it.
        nameInput.text = !folders.isFolder(path) && name.endsWith(".html")
                ? name.slice(0, -5) : name
        showNameDialog()
    }

    function submitName() {
        if (renaming === "") {
            createFolder()
            return
        }
        const old = fileName(renaming)
        const name = nameInput.text.trim()
        const ending = !folders.isFolder(renaming) && old.endsWith(".html") && name !== ""
                ? ".html" : ""
        const error = folders.rename(renaming, name + ending)
        if (error !== "") {
            errorText.text = error
            nameInput.forceActiveFocus()
            return
        }
        marked = []
        closeDialog()
    }

    function askWhereToMove(paths) {
        chosen = paths
        // Not into itself. The current folder is listed, so that the tree makes
        // sense, but it cannot be chosen.
        const choices = folders.allFolders().filter(folder =>
                !paths.some(path => folder.path === path || folder.path.startsWith(path + "/")))
        moveList.model = choices
        moveList.currentIndex = Math.max(0, choices.findIndex(folder => folder.path !== currentPath))
        movePicker.visible = true
        moveList.forceActiveFocus()
    }

    function moveTo(paths, folderPath) {
        forEach(paths, path => folders.move(path, folderPath))
    }

    function askToDelete(paths) {
        chosen = paths
        deleteSheet.visible = true
        keepFiles.forceActiveFocus()
    }

    function closeOverlay(overlay) {
        overlay.visible = false
        list.forceActiveFocus()
    }

    // Opens the given document, or a new one if the path is empty.
    // Opens a file in Inks or Cells, or a new one if the path is empty.
    function startEditor(app, path) {
        // The app and the path first: the editor is created as soon as the
        // path or fromHome is set.
        documentApp = app
        documentPath = path
        fromHome = true
    }

    function openDocument(path, isNew) {
        documentApp = path.endsWith(".csv") ? "cells" : "inks"
        documentIsNew = isNew
        documentPath = path
    }

    // Writes an open document. False if that failed.
    function flush() {
        // qmllint disable missing-property
        return writerLoader.item ? writerLoader.item.save() : true
        // qmllint enable missing-property
    }

    // Closes an open document, which saves it. Without a document there is
    // nothing to do, and the given function runs at once.
    function requestLeave(then) {
        // qmllint disable missing-property
        if (writerLoader.item)
            writerLoader.item.requestClose(then)
        else
            then()
        // qmllint enable missing-property
    }

    function documentClosed() {
        if (fromHome) {
            homeClicked()
            return
        }
        documentPath = ""
        list.forceActiveFocus()
    }

    // Leaves the document for a folder chosen in its breadcrumb.
    function leaveFor(path) {
        fromHome = false
        documentPath = ""
        show(path)
        list.forceActiveFocus()
    }

    function createSpreadsheet() {
        menu.visible = false
        const path = folders.createSpreadsheet(currentPath)
        if (path === "") {
            message = "The spreadsheet could not be created."
            tree.forceActiveFocus()
            return
        }
        openDocument(path, true)
    }

    function openDrive(key) {
        drive = key
        marked = []
        message = ""
    }

    function openDriveList() {
        driveAdder.visible = true
        driveChoices.itemAt(0).forceActiveFocus()
    }

    function closeDriveList() {
        driveAdder.visible = false
        addDrive.forceActiveFocus()
    }

    // Adds or removes a cloud drive. One that is removed is no longer shown.
    function toggleDrive(key) {
        Prefs[key] = !Prefs[key]
        if (!Prefs[key] && drive === key)
            drive = ""
    }

    // The menu behind the three dots of a file or folder, next to the given item.
    function openRowMenu(path, item) {
        rowMenu.path = path
        const corner = item.mapToItem(rowMenu, item.width, 0)
        rowPanel.x = corner.x - rowPanel.width - 4
        rowPanel.y = Math.max(0, Math.min(corner.y, rowMenu.height - rowPanel.height - 8))
        rowMenu.visible = true
        menuRename.forceActiveFocus()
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
        drive = ""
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
        renaming = ""
        nameInput.text = "New folder"
        showNameDialog()
    }

    function showNameDialog() {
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
            topBar.homeButton.startClosing()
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

    AppBar {
        id: topBar

        width: parent.width
        title: "Diggy"
        icon: "images/apps/diggy.svg"
        homeObjectName: "homeButton"
        following: createButton
        previous: driveList
        onHomeClicked: files.homeClicked()

        Row {
            id: buttons

            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            BarButton {
                id: createButton

                objectName: "createButton"
                anchors.verticalCenter: parent.verticalCenter
                visible: files.drive === ""
                text: "+ Create"
                KeyNavigation.tab: renameButton
                KeyNavigation.backtab: topBar.homeButton
                onClicked: menu.visible ? files.closeMenu() : files.openMenu()
            }
            // Shown when something is marked. Keyboard focus passes over them
            // while they are hidden.
            BarButton {
                id: renameButton

                objectName: "renameButton"
                anchors.verticalCenter: parent.verticalCenter
                visible: files.marked.length === 1
                text: "Rename"
                KeyNavigation.tab: moveButton
                KeyNavigation.backtab: createButton
                onClicked: files.askForNewName(files.marked[0])
            }
            BarButton {
                id: moveButton

                objectName: "moveButton"
                anchors.verticalCenter: parent.verticalCenter
                visible: files.marked.length > 0
                text: "Move…"
                KeyNavigation.tab: deleteButton
                KeyNavigation.backtab: renameButton
                onClicked: files.askWhereToMove(files.marked)
            }
            BarButton {
                id: deleteButton

                objectName: "deleteButton"
                anchors.verticalCenter: parent.verticalCenter
                visible: files.marked.length > 0
                text: "Delete"
                KeyNavigation.tab: crumbs
                KeyNavigation.backtab: moveButton
                onClicked: files.askToDelete(files.marked)
            }
        }

        Breadcrumb {
            id: crumbs

            objectName: "breadcrumb"
            anchors.left: buttons.right
            anchors.leftMargin: 12
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            model: files.drive === "" ? Paths.crumbs(folders.documentsPath, files.currentPath)
                                      : [{ name: files.shownDrive.name, path: "" }]
            KeyNavigation.tab: addDrive
            KeyNavigation.backtab: deleteButton
            onChosen: path => {
                if (path !== "")
                    files.show(path)
            }
            onDropped: path => files.moveTo(files.dragged, path)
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

            readonly property bool current: files.drive === ""
                                            && files.currentPath === folders.documentsPath

            objectName: "hardDrive"
            x: 4
            y: 4
            width: parent.width - 60
            height: 48
            radius: 8
            color: homeDrop.containsDrag ? "#665c9bf0" : current ? "#33ffffff" : "transparent"
            border.color: "#9cc8ff"
            border.width: current && tree.activeFocus ? 3 : 0

            DropArea {
                id: homeDrop

                anchors.fill: parent
                onDropped: files.moveTo(files.dragged, folders.documentsPath)
            }
            Image {
                x: 10
                anchors.verticalCenter: parent.verticalCenter
                source: "images/drive.svg"
                sourceSize: Qt.size(30, 30)
            }
            Text {
                x: 48
                anchors.verticalCenter: parent.verticalCenter
                text: "Hard drive"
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
        BarButton {
            id: addDrive

            objectName: "addDrive"
            anchors.right: parent.right
            anchors.rightMargin: 6
            y: 6
            implicitWidth: 44
            implicitHeight: 44
            text: "+"
            KeyNavigation.tab: tree
            KeyNavigation.backtab: crumbs
            onClicked: files.openDriveList()
        }

        // The cloud drives, below the folders of the hard drive.
        Column {
            id: driveList

            // The drive the keyboard is on.
            property int current: 0

            objectName: "driveList"
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 8
            x: 4
            width: parent.width - 8
            spacing: 4
            visible: files.cloud.length > 0
            activeFocusOnTab: true
            KeyNavigation.tab: topBar.homeButton
            KeyNavigation.backtab: list
            onActiveFocusChanged: current = Math.min(current, files.cloud.length - 1)

            Keys.onPressed: event => {
                if (event.key === Qt.Key_Up)
                    current = Math.max(0, current - 1)
                else if (event.key === Qt.Key_Down)
                    current = Math.min(files.cloud.length - 1, current + 1)
                else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                         || event.key === Qt.Key_Space)
                    files.openDrive(files.cloud[current].key)
                else
                    return
                event.accepted = true
            }

            Rectangle {
                width: parent.width
                height: 1
                color: "#33ffffff"
            }

            Repeater {
                model: files.cloud

                delegate: Rectangle {
                    id: driveRow

                    required property var modelData
                    required property int index

                    objectName: "cloud-" + modelData.key
                    width: driveList.width
                    height: 48
                    radius: 8
                    color: files.drive === modelData.key ? "#33ffffff" : "transparent"
                    border.color: "#9cc8ff"
                    border.width: driveList.activeFocus && driveList.current === index ? 3 : 0

                    ServiceIcon {
                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        icon: driveRow.modelData.icon
                    }
                    Text {
                        x: 48
                        anchors.verticalCenter: parent.verticalCenter
                        text: driveRow.modelData.name
                        color: "white"
                        font.pixelSize: 17
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            driveList.current = driveRow.index
                            driveList.forceActiveFocus()
                            files.openDrive(driveRow.modelData.key)
                        }
                    }
                }
            }
        }

        TreeView {
            id: tree

            objectName: "folderTree"
            anchors.fill: parent
            anchors.topMargin: 56
            anchors.bottomMargin: driveList.visible ? driveList.height + 16 : 0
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
            KeyNavigation.backtab: addDrive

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

                readonly property bool current: files.drive === "" && filePath === files.currentPath

                implicitWidth: tree.width
                implicitHeight: 44
                radius: 8
                color: nodeDrop.containsDrag ? "#665c9bf0" : current ? "#33ffffff" : "transparent"
                border.color: "#9cc8ff"
                border.width: current && tree.activeFocus ? 3 : 0

                DropArea {
                    id: nodeDrop

                    anchors.fill: parent
                    onDropped: files.moveTo(files.dragged, node.filePath)
                }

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
        visible: files.drive === ""

        KeyNavigation.tab: driveList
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
            case Qt.Key_Space:
            case Qt.Key_Menu:
                if (currentItem && !event.isAutoRepeat)
                    files.openRowMenu((currentItem as FileRow).filePath, currentItem)
                break
            case Qt.Key_F2:
                if (currentItem)
                    files.askForNewName((currentItem as FileRow).filePath)
                break
            case Qt.Key_Delete:
                if (files.marked.length > 0)
                    files.askToDelete(files.marked)
                else if (currentItem)
                    files.askToDelete([(currentItem as FileRow).filePath])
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
        readonly property bool marked: files.marked.includes(filePath)

        // Folders and documents can be opened so far.
        function open() {
            if (fileIsDir)
                files.show(filePath)
            else if (filePath.endsWith(".csv") || reader.isDocument(filePath))
                files.openDocument(filePath, false)
            else
                files.message = "Albatross cannot open this kind of file yet."
        }

        objectName: "row-" + fileName
        width: ListView.view.width
        height: 48
        radius: 8
        color: rowDrop.containsDrag ? "#665c9bf0" : marked ? "#3f4f7fd0"
               : current ? "#22ffffff" : "transparent"
        border.color: "#9cc8ff"
        border.width: current && ListView.view.activeFocus ? 3 : 0

        Image {
            x: 10
            anchors.verticalCenter: parent.verticalCenter
            source: fileRow.fileIsDir ? "images/apps/files.svg"
                    : fileRow.fileName.endsWith(".html") ? "images/apps/documents.svg"
                    : fileRow.fileName.endsWith(".csv") ? "images/apps/cells.svg"
                    : "images/file.svg"
            sourceSize: Qt.size(32, 32)
        }
        Text {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 54
            anchors.rightMargin: 96
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideMiddle
            text: fileRow.fileName
            color: "white"
            font.pixelSize: 18
        }
        DropArea {
            id: rowDrop

            anchors.fill: parent
            enabled: fileRow.fileIsDir && !files.dragged.includes(fileRow.filePath)
            onDropped: files.moveTo(files.dragged, fileRow.filePath)
        }
        TapHandler {
            onTapped: {
                fileRow.ListView.view.currentIndex = fileRow.index
                fileRow.ListView.view.forceActiveFocus()
                fileRow.open()
            }
        }
        // Dragging with a mouse. A finger scrolls the list instead.
        DragHandler {
            id: dragger

            target: null
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onActiveChanged: {
                if (active) {
                    files.dragged = fileRow.marked ? files.marked : [fileRow.filePath]
                    ghost.follow(centroid.scenePosition)
                    ghost.Drag.active = true
                } else {
                    ghost.Drag.drop()
                    ghost.Drag.active = false
                    files.dragged = []
                }
            }
            onCentroidChanged: {
                if (active)
                    ghost.follow(centroid.scenePosition)
            }
        }
        Text {
            anchors.right: dots.left
            anchors.rightMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            visible: fileRow.marked
            text: "✓"
            color: "#9cc8ff"
            font.pixelSize: 20
            font.bold: true
        }
        // Three dots, for Rename, Move and Delete.
        Item {
            id: dots

            objectName: "more-" + fileRow.fileName
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: 56
            height: parent.height

            Rectangle {
                anchors.centerIn: parent
                width: 40
                height: width
                radius: width / 2
                color: dotsArea.containsMouse ? "#33ffffff" : "transparent"

                Row {
                    anchors.centerIn: parent
                    spacing: 4

                    Repeater {
                        model: 3

                        delegate: Rectangle {
                            width: 5
                            height: 5
                            radius: 2.5
                            color: "#c8d3ea"
                        }
                    }
                }
            }
            MouseArea {
                id: dotsArea

                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    fileRow.ListView.view.currentIndex = fileRow.index
                    fileRow.ListView.view.forceActiveFocus()
                    files.openRowMenu(fileRow.filePath, dots)
                }
            }
        }
    }

    // Follows the pointer while dragging.
    Rectangle {
        id: ghost

        function follow(scenePosition) {
            const here = files.mapFromItem(null, scenePosition.x, scenePosition.y)
            x = here.x - width / 2
            y = here.y - height / 2
        }

        visible: files.dragged.length > 0
        z: 30
        width: Math.min(320, ghostText.implicitWidth + 32)
        height: 40
        radius: 20
        color: "#3f6fc8"
        opacity: 0.92
        // The pointer itself decides where something is dropped.
        Drag.hotSpot: Qt.point(width / 2, height / 2)

        Text {
            id: ghostText

            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideMiddle
            text: files.dragged.length === 1 ? files.fileName(files.dragged[0])
                                             : files.dragged.length + " items"
            color: "white"
            font.pixelSize: 16
        }
    }

    Text {
        anchors.centerIn: list
        visible: files.drive === "" && list.count === 0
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

    // A cloud drive, shown as its own web page. It steps aside for the list of
    // drives, as a web page is drawn on top of everything.
    Item {
        anchors.fill: list
        anchors.margins: -8
        visible: files.drive !== "" && !driveAdder.visible

        Loader {
            id: drivePage

            anchors.fill: parent
            active: files.embedded && files.drive !== ""
            source: "WebPage.qml"
            // The type is unknown here, so that Diggy does not depend on QtWebView.
            // qmllint disable missing-property
            onLoaded: item.start = Qt.binding(() => files.shownDrive ? files.shownDrive.url : "")
            // qmllint enable missing-property
        }
        Column {
            anchors.centerIn: parent
            spacing: 16
            visible: !files.embedded || drivePage.status === Loader.Error

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: files.shownDrive ? files.shownDrive.name + " opens in the computer's browser." : ""
                color: "#c8d3ea"
                font.pixelSize: 18
            }
            BarButton {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Open"
                onClicked: Qt.openUrlExternally(files.shownDrive.url)
            }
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
            x: createButton.visible ? createButton.mapToItem(menu, 0, 0).x : 0
            width: 200
            height: 176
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
                    KeyNavigation.backtab: spreadsheetItem
                    KeyNavigation.down: documentItem
                    onClicked: files.askForFolderName()
                }
                BarButton {
                    id: documentItem

                    objectName: "documentItem"
                    width: 184
                    text: "Document"
                    KeyNavigation.tab: spreadsheetItem
                    KeyNavigation.backtab: folderItem
                    KeyNavigation.up: folderItem
                    KeyNavigation.down: spreadsheetItem
                    onClicked: files.createDocument()
                }
                BarButton {
                    id: spreadsheetItem

                    objectName: "spreadsheetItem"
                    width: 184
                    text: "Spreadsheet"
                    KeyNavigation.tab: folderItem
                    KeyNavigation.backtab: documentItem
                    KeyNavigation.up: documentItem
                    onClicked: files.createSpreadsheet()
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
                    text: files.renaming === "" ? "New folder" : "Rename"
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
                        onAccepted: files.submitName()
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

                        text: files.renaming === "" ? "Create" : "Rename"
                        KeyNavigation.tab: nameInput
                        KeyNavigation.backtab: cancelButton
                        onClicked: files.submitName()
                    }
                }
            }
        }
    }

    Item {
        id: rowMenu

        // The file or folder the menu is for.
        property string path

        function close() {
            visible = false
            list.forceActiveFocus()
        }

        objectName: "rowMenu"
        anchors.fill: parent
        anchors.topMargin: topBar.height
        visible: false

        Keys.onEscapePressed: event => {
            if (!event.isAutoRepeat)
                close()
        }

        MouseArea {
            anchors.fill: parent
            onClicked: rowMenu.close()
        }

        Rectangle {
            id: rowPanel

            width: 200
            height: 4 * 48 + 5 * 8
            radius: 12
            color: "#1b2742"
            border.color: "#55ffffff"

            MouseArea {
                anchors.fill: parent
            }

            Column {
                x: 8
                y: 8
                spacing: 8

                BarButton {
                    id: menuRename

                    objectName: "menuRename"
                    width: 184
                    text: "Rename"
                    KeyNavigation.tab: menuMove
                    KeyNavigation.down: menuMove
                    KeyNavigation.backtab: menuSelect
                    onClicked: {
                        rowMenu.visible = false
                        files.askForNewName(rowMenu.path)
                    }
                }
                BarButton {
                    id: menuMove

                    objectName: "menuMove"
                    width: 184
                    text: "Move…"
                    KeyNavigation.tab: menuDelete
                    KeyNavigation.down: menuDelete
                    KeyNavigation.backtab: menuRename
                    KeyNavigation.up: menuRename
                    onClicked: {
                        rowMenu.visible = false
                        files.askWhereToMove([rowMenu.path])
                    }
                }
                BarButton {
                    id: menuDelete

                    objectName: "menuDelete"
                    width: 184
                    text: "Delete"
                    KeyNavigation.tab: menuSelect
                    KeyNavigation.down: menuSelect
                    KeyNavigation.backtab: menuMove
                    KeyNavigation.up: menuMove
                    onClicked: {
                        rowMenu.visible = false
                        files.askToDelete([rowMenu.path])
                    }
                }
                // For doing the same with several, from the bar at the top.
                BarButton {
                    id: menuSelect

                    objectName: "menuSelect"
                    width: 184
                    text: files.marked.includes(rowMenu.path) ? "Unselect" : "Select"
                    KeyNavigation.tab: menuRename
                    KeyNavigation.backtab: menuDelete
                    KeyNavigation.up: menuDelete
                    onClicked: {
                        files.mark(rowMenu.path)
                        rowMenu.close()
                    }
                }
            }
        }
    }

    Sheet {
        id: driveAdder

        objectName: "driveAdder"
        title: "Add or remove drives"
        panelHeight: 420
        onDismissed: files.closeDriveList()

        Column {
            width: parent.width
            spacing: 10

            Repeater {
                id: driveChoices

                model: Drives.list

                delegate: Toggle {
                    required property var modelData

                    objectName: "drive-" + modelData.key
                    icon: modelData.icon
                    width: parent.width
                    text: modelData.name
                    checked: Prefs[modelData.key]
                    onToggled: files.toggleDrive(modelData.key)
                }
            }
            BarButton {
                objectName: "driveDone"
                anchors.right: parent.right
                text: "Done"
                onClicked: files.closeDriveList()
            }
        }
    }

    Sheet {
        id: movePicker

        objectName: "movePicker"
        title: "Move to"
        panelHeight: 440
        onDismissed: files.closeOverlay(movePicker)

        ListView {
            id: moveList

            objectName: "moveList"
            anchors.fill: parent
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            function chooseCurrent() {
                const folder = model[currentIndex]
                if (folder.path === files.currentPath)
                    return
                files.closeOverlay(movePicker)
                files.moveTo(files.chosen, folder.path)
            }

            Keys.onReturnPressed: chooseCurrent()
            Keys.onEnterPressed: chooseCurrent()

            delegate: Rectangle {
                id: target

                required property var modelData
                required property int index

                objectName: "target-" + modelData.name
                width: ListView.view.width
                height: 44
                radius: 8
                color: ListView.isCurrentItem ? "#33ffffff" : "transparent"
                border.color: "#9cc8ff"
                border.width: ListView.isCurrentItem ? 3 : 0

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 12 + target.modelData.depth * 22
                    anchors.rightMargin: 8
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    readonly property bool here: target.modelData.path === files.currentPath

                    text: target.modelData.name + (here ? " (here)" : "")
                    color: here ? "#8fa0c4" : "white"
                    font.pixelSize: 17
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        moveList.currentIndex = target.index
                        moveList.chooseCurrent()
                    }
                }
            }
        }
    }

    Sheet {
        id: deleteSheet

        title: "Delete?"
        panelHeight: 210
        onDismissed: files.closeOverlay(deleteSheet)

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: (files.chosen.length === 1 ? "“" + files.fileName(files.chosen[0]) + "” is"
                                             : files.chosen.length + " items are")
                  + " moved to the trash."
            color: "#c8d3ea"
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: keepFiles

                objectName: "keepFilesButton"
                text: "Cancel"
                KeyNavigation.tab: confirmDelete
                KeyNavigation.backtab: confirmDelete
                KeyNavigation.right: confirmDelete
                onClicked: files.closeOverlay(deleteSheet)
            }
            BarButton {
                id: confirmDelete

                objectName: "confirmDeleteButton"
                text: "Delete"
                KeyNavigation.tab: keepFiles
                KeyNavigation.backtab: keepFiles
                KeyNavigation.left: keepFiles
                onClicked: {
                    files.closeOverlay(deleteSheet)
                    files.forEach(files.chosen, path => folders.trash(path))
                }
            }
        }
    }

    Loader {
        id: writerLoader

        anchors.fill: parent
        active: files.documentPath !== "" || files.fromHome
        sourceComponent: files.documentApp === "cells" ? spreadsheetView : writerView
    }

    Component {
        id: writerView

        Editor {
            folderModel: folders
            filePath: files.documentPath
            newIn: folders.documentsPath
            isNew: files.documentIsNew
            focus: true
            onFolderRequested: path => files.leaveFor(path)
            onClosed: files.documentClosed()
        }
    }

    Component {
        id: spreadsheetView

        Cells {
            folderModel: folders
            filePath: files.documentPath
            newIn: folders.documentsPath
            isNew: files.documentIsNew
            focus: true
            onFolderRequested: path => files.leaveFor(path)
            onClosed: files.documentClosed()
        }
    }
}
