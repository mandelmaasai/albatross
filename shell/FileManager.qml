pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import Qt.labs.folderlistmodel
import "drives.js" as Drives
import "paths.js" as Paths
import "dates.js" as Dates

// Diggy, the file manager: a tab for each drive at the top. On the hard drive the
// folders are on a card to the left, with the trash below them, the contents of
// the current folder on one in the middle, and the chosen file on one to the
// right. Choosing a file shows what can be done with it; Inks and Cells open on
// top of Diggy, and other apps in windows of their own.
FocusScope {
    id: files

    objectName: "files"

    property string currentPath: folders.documentsPath
    // The documents open in Inks and Cells live here, on top of Diggy, where their
    // folders are. Each is an app of its own in Main's list of open apps, by its
    // key ("inks:3", "cells:4"); several can be open at once. Main sets the one
    // that is shown, or none for Diggy itself.
    property string shownDoc: ""
    property string message: ""
    readonly property bool editing: shownDoc !== ""
    // With each app in a window of its own (Main.qml, appsApart), the documents
    // of Inks and of Cells are in a window of each, with a tab for each document:
    // the Item they go into, by app ("inks", "cells"), and the one shown in it.
    // Diggy's own window then shows only Diggy.
    property bool apart: false
    property var hosts: ({})
    property var shownIn: ({})

    // The file that has been chosen, and the files marked to handle together.
    property string selected: ""
    property var marked: []
    // What the buttons above the list act on.
    readonly property var targets: marked.length > 0 ? marked : selected !== "" ? [selected] : []
    // Whether the chosen file opens in Inks or Cells.
    readonly property bool openable: marked.length === 0 && selected !== ""
            && (Paths.isSpreadsheet(selected) || reader.isDocument(selected))
    // The trash is shown instead of a folder.
    property bool inTrash: false
    property var trashItems: []
    // What is about to be deleted for good; empty for everything in the trash.
    property string purging: ""
    // What is being dragged with the mouse.
    property var dragged: []
    // What the name dialog renames; empty when it makes a new folder.
    property string renaming: ""
    // What Move and Remove are about to act on.
    property var chosen: []

    readonly property alias folderModel: folders
    // The apps that a file can be handed to, set by Main, as
    // {key, name, picture, flatpak, debian, part}.
    property var openers: []
    // Whether the chosen file is one that Albatross cannot open itself.
    readonly property bool foreign: marked.length === 0 && selected !== "" && !openable
    // The app chosen before for files with the same ending, if it is still there.
    readonly property var remembered: {
        try {
            return JSON.parse(Prefs.openWith) ?? {}
        } catch (error) {
            return {}
        }
    }
    readonly property var opener: foreign
            ? openers.find(app => app.key === remembered[ending(selected)]) : undefined
    // Set by Main: whether web pages can be shown inside the window.
    property bool embedded: false
    // The cloud drives that are added, and the one shown. Empty: the hard drive.
    readonly property var cloud: Drives.list.filter(drive => Prefs[drive.key])
    // A drive that is taken away is no longer shown.
    onCloudChanged: {
        if (drive !== "" && !Prefs[drive])
            drive = ""
    }
    property string drive: ""
    readonly property var shownDrive: Drives.list.find(entry => entry.key === drive)
    // Shown as its web page: there is no view of our own, or that one was asked for.
    readonly property bool webDrive: drive !== ""
            && (Cloud.drive(drive) === null || Prefs[drive + "Web"] === true)
    // The files from a cloud drive that are open, by the key of their document, to
    // be sent back when they are closed; and those about to be opened, by path.
    property var borrowed: ({})
    property var borrowing: ({})

    signal homeClicked()
    // A document is to be opened (Main makes it an app of its own and calls
    // addDocument). fromFiles: closing it comes back to Diggy.
    signal documentAsked(string app, string path, bool isNew, bool fromFiles)
    // A document was closed by itself; toFiles: Diggy is to be shown, else home.
    signal documentLeft(string key, bool toFiles)
    // A document's tab was chosen in its app's window.
    signal tabChosen(string key)
    // A document's app wants a topic of Settings, such as "Regional settings".
    signal settingsWanted(string topic)

    onCurrentPathChanged: clearSelection()

    // When it was made, or nothing if the disk does not tell.
    function createdText(path) {
        const made = folders.createdAt(path)
        return isNaN(made.getTime()) ? ""
                : Dates.format(made, Prefs.dateFormat)
    }

    function fileName(path) {
        return path.substring(path.lastIndexOf("/") + 1)
    }

    // Such as ".drawio", in small letters; empty for a name without one.
    function ending(path) {
        const name = fileName(path)
        const dot = name.lastIndexOf(".")
        return dot > 0 ? name.substring(dot).toLowerCase() : ""
    }

    function openWith(app, path) {
        const started = app.flatpak !== "" ? Flathub.openFile(app.flatpak, path)
                : app.debian !== "" ? Packages.openFile(app.debian, path, app.part)
                : Packages.browse(path)
        message = started ? "Opening in " + app.name + "…" : app.name + " could not be started."
    }

    // The app chosen in "Open with…", which is remembered for the ending.
    function openAndRemember(app, path) {
        if (ending(path) !== "") {
            const kept = Object.assign({}, remembered)
            kept[ending(path)] = app.key
            Prefs.openWith = JSON.stringify(kept)
        }
        openWith(app, path)
    }

    function clearSelection() {
        selected = ""
        marked = []
    }

    // Chooses a file; with an empty path nothing is chosen.
    function choose(path) {
        selected = path
        message = ""
    }

    // Keeps showing the current folder when it, or one above it, has a new path.
    function relocate(from, to) {
        if (currentPath === from || currentPath.startsWith(from + "/"))
            show(to + currentPath.substring(from.length))
    }

    function trashPaths(paths) {
        forEach(paths, path => {
            const above = folders.parentOf(path)
            const error = folders.trash(path)
            if (error === "")
                relocate(path, above)
            return error
        })
    }

    function openTrash() {
        drive = ""
        clearSelection()
        message = ""
        inTrash = true
        refreshTrash()
        trashList.currentIndex = 0
    }

    function refreshTrash() {
        const at = trashList.currentIndex
        trashItems = folders.trashed()
        trashList.currentIndex = Math.max(0, Math.min(at, trashItems.length - 1))
    }

    function restoreCurrent() {
        const item = trashItems[trashList.currentIndex]
        if (!item)
            return
        const error = folders.restore(item.path)
        refreshTrash()
        message = error !== "" ? error : "“" + item.name + "” was put back in " + item.folder
        trashList.forceActiveFocus()
    }

    function askToPurge(path) {
        purging = path
        purgeSheet.visible = true
        keepTrash.forceActiveFocus()
    }

    function closePurge() {
        purgeSheet.visible = false
        trashList.forceActiveFocus()
    }

    function purge() {
        const error = purging === "" ? folders.emptyTrash() : folders.deleteForever(purging)
        closePurge()
        refreshTrash()
        message = error
    }

    // Ctrl and a click: marks this file with the one that is chosen, to handle together.
    function markMore(path) {
        if (marked.length === 0 && selected !== "") {
            mark(selected)
            selected = ""
        }
        mark(path)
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
        clearSelection()
        message = problem
    }

    function askForNewName(path) {
        renaming = path
        const name = fileName(path)
        // The ending of a document is not part of what the user calls it.
        const ending = folders.isFolder(path) ? "" : Paths.documentEnding(name)
        nameInput.text = name.slice(0, name.length - ending.length)
        showNameDialog()
    }

    function submitName() {
        if (renaming === "") {
            createFolder()
            return
        }
        const old = fileName(renaming)
        const name = nameInput.text.trim()
        const ending = !folders.isFolder(renaming) && name !== "" ? Paths.documentEnding(old) : ""
        const error = folders.rename(renaming, name + ending)
        if (error !== "") {
            errorText.text = error
            nameInput.forceActiveFocus()
            return
        }
        const renamed = renaming.substring(0, renaming.lastIndexOf("/") + 1) + name + ending
        Deck.moved(renaming, renamed)
        const wasChosen = selected === renaming
        clearSelection()
        closeDialog()
        relocate(renaming, renamed)
        if (wasChosen) {
            choose(renamed)
            list.forceActiveFocus()
        }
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
        forEach(paths, path => {
            const error = folders.move(path, folderPath)
            if (error === "") {
                Deck.moved(path, folderPath + "/" + fileName(path))
                relocate(path, folderPath + "/" + fileName(path))
            }
            return error
        })
    }

    // Puts what is chosen on On Deck, or takes a single one off again.
    function toggleDeck() {
        if (targets.length === 1 && Deck.has(targets[0])) {
            Deck.removeFile(targets[0])
            message = "Taken off On Deck"
        } else {
            for (const path of targets)
                Deck.addFile(path, folders.isFolder(path))
            message = "Added to On Deck"
        }
        marked = []
        list.forceActiveFocus()
    }

    // Shows what On Deck or the search on the home screen points at.
    function openPath(path) {
        if (!folders.isInside(path) || isNaN(folders.modifiedAt(path).getTime()))
            message = "It has been moved or removed."
        else if (Paths.isSpreadsheet(path) || reader.isDocument(path))
            documentAsked(Paths.isSpreadsheet(path) ? "cells" : "inks", path, false, false)
        else if (folders.isFolder(path))
            show(path)
        else {
            // Its folder, with the file chosen.
            show(folders.parentOf(path))
            clearSelection()
            choose(path)
        }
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

    // A document from Diggy: opened as an app of its own, which comes back here.
    function openDocument(path, isNew) {
        documentAsked(Paths.isSpreadsheet(path) ? "cells" : "inks", path, isNew, true)
    }

    // Opens a document under the key Main gave it, a new one if the path is
    // empty. fromHome: closing it goes home, not back to Diggy.
    function addDocument(key, app, path, isNew, fromHome) {
        if (documentEntry(key))
            return
        const slot = documentSlot.createObject(files, { key: key, app: app, path: path, isNew: isNew })
        documents = documents.concat([{ key: key, fromHome: fromHome, slot: slot }])
        if (borrowing[path] !== undefined) {
            borrowed = Object.assign({}, borrowed, { [key]: borrowing[path] })
            const rest = Object.assign({}, borrowing)
            delete rest[path]
            borrowing = rest
        }
        if (key === shownDoc)
            Qt.callLater(focusDocument)
    }

    function documentEntry(key) {
        return documents.find(entry => entry.key === key)
    }

    // The view of a document: Inks's or Cells's, or null.
    function documentView(key) {
        const entry = documentEntry(key)
        // qmllint disable missing-property
        return entry ? entry.slot.view : null
        // qmllint enable missing-property
    }

    // Where a document is now, and its name, for Main's list of open apps.
    function pathOf(key) {
        const view = documentView(key)
        // qmllint disable missing-property
        return view ? view.currentPath : ""
        // qmllint enable missing-property
    }

    // The tabs of an app: its documents in the order they were opened.
    function tabsOf(app) {
        // qmllint disable missing-property
        return documents.filter(entry => entry.slot.app === app)
                        .map(entry => ({ key: entry.key, name: nameOf(entry.key) || "Untitled" }))
        // qmllint enable missing-property
    }

    function nameOf(key) {
        const view = documentView(key)
        // qmllint disable missing-property
        return view ? view.documentName : ""
        // qmllint enable missing-property
    }

    // Whether a file is there still, as one that was put to sleep.
    function exists(path) {
        return path !== "" && !isNaN(folders.modifiedAt(path).getTime())
    }

    // Writes and closes a document, which is then not open any more. False if it
    // could not be written; it is closed anyway, as when Albatross closes an app.
    function closeDocument(key) {
        const entry = documentEntry(key)
        if (!entry)
            return true
        const written = flushDocument(key)
        giveBack(key)
        documents = documents.filter(one => one.key !== key)
        entry.slot.destroy()
        return written
    }

    // Writes one document. False if that failed.
    function flushDocument(key) {
        const view = documentView(key)
        // qmllint disable missing-property
        return view ? view.save() : true
        // qmllint enable missing-property
    }

    // Writes every open document. False if one failed.
    function flush() {
        return unwritten() === ""
    }

    // Writes every open document, and gives the first that could not be written,
    // or an empty string.
    function unwritten() {
        let failed = ""
        for (const entry of documents) {
            if (!flushDocument(entry.key) && failed === "")
                failed = entry.key
        }
        return failed
    }

    // Closes a document, which saves it. Without it there is nothing to do, and
    // the given function runs at once.
    function requestLeave(key, then) {
        const view = documentView(key)
        // qmllint disable missing-property
        if (view)
            view.requestClose(then)
        else
            then()
        // qmllint enable missing-property
    }

    // Sends what was changed back to the cloud drive it came from.
    function giveBack(key) {
        const file = borrowed[key]
        if (!file)
            return
        const rest = Object.assign({}, borrowed)
        delete rest[key]
        borrowed = rest
        file.drive.sync(file.path)
    }

    function editCloudFile(cloud, path, isNew) {
        borrowing = Object.assign({}, borrowing, { [path]: { drive: cloud, path: path } })
        openDocument(path, isNew === true)
    }

    // The keys go to the document shown, or back to Diggy when it went away, if
    // Diggy is what is seen then, and not home or another app.
    // Later, once the folders are enabled again: a disabled item takes no keys.
    property string lastShown: ""
    onShownDocChanged: {
        if (shownDoc !== "")
            Qt.callLater(focusDocument)
        else if (lastShown !== "")
            Qt.callLater(focusFolderIfSeen)
        lastShown = shownDoc
    }

    function focusFolderIfSeen() {
        if (visible)
            focusFolder()
    }

    function focusDocument() {
        // Called later, when Diggy may be gone with its last document.
        if (typeof documentView !== "function")
            return
        const view = documentView(shownDoc)
        if (view)
            view.forceActiveFocus()
    }

    // In windows of their own, a document that comes to be shown in one has the
    // keys there.
    property var lastShownIn: ({})
    onShownInChanged: {
        const before = lastShownIn
        lastShownIn = shownIn
        if (!apart)
            return
        for (const app of Object.keys(shownIn)) {
            const key = shownIn[app]
            if (key !== "" && key !== before[app])
                Qt.callLater(() => documentView(key)?.forceActiveFocus())
        }
    }

    function focusFolder() {
        if (cloudView.visible)
            cloudView.enter()
        else
            list.forceActiveFocus()
    }

    // A new document or spreadsheet in the folder shown on a cloud drive. It is
    // made here and sent when it is closed.
    function createInCloud(app) {
        const cloud = cloudView.drive
        const area = cloud.newArea()
        if (area === "")
            return
        const path = cloud.adopt(app === "cells" ? folders.createSpreadsheet(area)
                                                 : folders.createDocument(area))
        if (path !== "")
            editCloudFile(cloud, path, true)
    }

    // Shows what On Deck points at on a cloud drive.
    function showCloud(item) {
        openDrive(item.service)
        cloudView.show(item)
    }

    Component.onDestruction: {
        for (const key of Object.keys(borrowed))
            giveBack(key)
    }

    // A document closed itself, saved: back to Diggy if it was opened there, else
    // home. Main closes it, after its own signal is over.
    function documentClosed(key) {
        giveBack(key)
        const entry = documentEntry(key)
        const fromHome = !entry || entry.fromHome
        Qt.callLater(documentLeft, key, !fromHome)
    }

    function createSpreadsheet() {
        menu.visible = false
        if (drive !== "") {
            createInCloud("cells")
            return
        }
        const path = folders.createSpreadsheet(currentPath)
        if (path === "") {
            message = "The spreadsheet could not be created."
            tree.forceActiveFocus()
            return
        }
        openDocument(path, true)
    }

    // Shows a drive; the empty key is the hard drive.
    function openDrive(key) {
        drive = key
        inTrash = false
        clearSelection()
        message = ""
    }

    // The menu of a folder, next to the given item.
    function openRowMenu(path, item, fromTree) {
        rowMenu.path = path
        rowMenu.fromTree = fromTree
        const corner = item.mapToItem(rowMenu, item.width, 0)
        rowPanel.x = fromTree ? corner.x + 4 : corner.x - rowPanel.width - 4
        rowPanel.y = Math.max(0, Math.min(corner.y, rowMenu.height - rowPanel.height - 8))
        rowMenu.visible = true
        menuRename.forceActiveFocus()
    }

    function createDocument() {
        menu.visible = false
        if (drive !== "") {
            createInCloud("inks")
            return
        }
        const path = folders.createDocument(currentPath)
        if (path === "") {
            message = "The document could not be created."
            tree.forceActiveFocus()
            return
        }
        openDocument(path, true)
    }

    // Opens a folder from the list, and unfolds it in the tree, where its own
    // folders can then be handled.
    function openFolder(path) {
        show(path)
        Qt.callLater(expandCurrent)
    }

    function expandCurrent() {
        tree.forceLayout()
        const row = tree.rowAtIndex(folders.indexOf(currentPath))
        if (row >= 0 && !tree.isExpanded(row))
            tree.expand(row)
    }

    function show(path) {
        if (!folders.isFolder(path))
            return
        inTrash = false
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

    // The Create menu, under the button that was pressed.
    function openMenu(button) {
        menu.from = button
        const corner = button.mapToItem(menu, 0, button.height + 6)
        menuPanel.x = corner.x
        menuPanel.y = corner.y
        menu.visible = true
        folderItem.forceActiveFocus()
    }

    function closeMenu() {
        menu.visible = false
        menu.from.forceActiveFocus()
    }

    function askForFolderName() {
        menu.visible = false
        if (drive !== "") {
            cloudView.newFolder()
            return
        }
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
        if (files.shownDoc === "" && !event.isAutoRepeat) {
            // A short press also leaves nothing chosen.
            if (files.targets.length > 0) {
                list.forceActiveFocus()
                files.clearSelection()
                files.message = ""
            }
            topBar.homeButton.startClosing()
        }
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
        color: Theme.page

        // Keeps the home screen underneath from reacting to the mouse.
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    AppBar {
        id: topBar

        // A tap on a document open on top must not reach what is under it.
        enabled: !files.editing
        width: parent.width
        title: "Files and folders"
        icon: "images/apps/folders.png"
        homeObjectName: "homeButton"
        following: hardDriveTab
        previous: preview.removeButton
        help: title
        helpPrevious: driveSettings
        helpNext: files.drive === "" || files.webDrive ? createButton : cloudView
        onHomeClicked: files.homeClicked()

        // A tab for each drive. They scroll sideways when the window is too narrow.
        Flickable {
            id: driveTabs

            anchors.left: parent.left
            anchors.right: driveSettings.left
            anchors.rightMargin: 8
            height: parent.height
            clip: true
            contentWidth: tabRow.width + 8
            boundsBehavior: Flickable.StopAtBounds

            function reveal(item) {
                if (item.x < contentX)
                    contentX = Math.max(0, item.x - 4)
                else if (item.x + item.width + 8 > contentX + width)
                    contentX = item.x + item.width + 8 - width
            }

            Row {
                id: tabRow

                x: 4
                height: parent.height
                spacing: 10

                BarButton {
                    id: hardDriveTab

                    objectName: "tab-harddrive"
                    y: 8
                    text: "Computer"
                    icon: "harddrive.svg"
                    checked: files.drive === ""
                    KeyNavigation.backtab: topBar.switchButton
                    onActiveFocusChanged: if (activeFocus) driveTabs.reveal(this)
                    onClicked: {
                        forceActiveFocus()
                        files.openDrive("")
                    }
                }
                Repeater {
                    model: files.cloud

                    delegate: BarButton {
                        required property var modelData

                        objectName: "tab-" + modelData.key
                        y: 8
                        text: modelData.name
                        icon: modelData.icon
                        checked: files.drive === modelData.key
                        onActiveFocusChanged: if (activeFocus) driveTabs.reveal(this)
                        onClicked: {
                            forceActiveFocus()
                            files.openDrive(modelData.key)
                        }
                    }
                }
                BarButton {
                    objectName: "ownView"
                    y: 8
                    visible: files.webDrive && Cloud.drive(files.drive) !== null
                    text: "Use Albatross's view"
                    onActiveFocusChanged: if (activeFocus) driveTabs.reveal(this)
                    onClicked: Prefs[files.drive + "Web"] = false
                }
            }
        }
        // A gear, as Settings has on the home screen.
        ToolButton {
            id: driveSettings

            objectName: "cornerSettings"
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            implicitWidth: 52
            implicitHeight: 52
            icon: "images/gear.svg"
            KeyNavigation.tab: topBar.helpButton
            KeyNavigation.right: topBar.helpButton
            Keys.onDownPressed: if (cloudView.visible) cloudView.enter()
            onClicked: driveMenu.visible ? driveMenu.close() : driveMenu.open()

            // The cloud drives are added and taken away here.
            DropMenu {
                id: driveMenu

                objectName: "gearMenu"
                from: driveSettings
                entries: [{ key: "add", label: "Add account…" }, { key: "manage", label: "Manage accounts…" }]
                onChosen: key => accounts.begin(key)
            }
        }
    }

    Pane {
        id: sidebar

        // What Create and the line under it take, above the places.
        readonly property int createBand: 74

        enabled: !files.editing
        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.margins: 12
        width: Math.min(280, parent.width * 0.24)
        visible: files.drive === ""

        // Create is on top, with a line between it and the places below.
        CreateButton {
            id: createButton

            objectName: "createButton"
            x: 8
            y: 4
            width: parent.width - 16
            // Nothing is made in the trash.
            enabled: !files.inTrash
            text: "Create"
            KeyNavigation.tab: tree
            KeyNavigation.backtab: topBar.helpButton
            Keys.onDownPressed: tree.forceActiveFocus()
            Keys.onRightPressed: list.forceActiveFocus()
            onClicked: menu.visible ? files.closeMenu() : files.openMenu(createButton)
        }
        Rectangle {
            objectName: "createDivider"
            x: 4
            y: 64
            width: parent.width - 8
            height: 2
            color: Theme.edge
        }
        Rectangle {
            id: homeRow

            readonly property bool current: files.drive === "" && !files.inTrash
                                            && files.currentPath === folders.documentsPath

            objectName: "hardDrive"
            x: 4
            y: sidebar.createBand
            width: parent.width - 8
            height: 56
            radius: 8
            color: homeDrop.containsDrag ? Theme.selection : current ? Theme.accentSoft : "transparent"
            border.color: Theme.focus
            border.width: current && tree.activeFocus ? 3 : 0

            DropArea {
                id: homeDrop

                anchors.fill: parent
                onDropped: files.moveTo(files.dragged, folders.documentsPath)
            }
            Image {
                x: 8
                anchors.verticalCenter: parent.verticalCenter
                source: "images/services/harddrive.svg"
                sourceSize: Qt.size(36, 36)
            }
            Text {
                x: 56
                anchors.verticalCenter: parent.verticalCenter
                text: "Computer"
                color: Theme.text
                font.pixelSize: 22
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
            anchors.topMargin: Theme.barHeight + sidebar.createBand
            anchors.bottomMargin: 60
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

            KeyNavigation.tab: files.inTrash ? restoreButton : openButton
            KeyNavigation.backtab: createButton

            Keys.onPressed: event => {
                const row = files.currentRow()
                // The trash is below the last folder.
                if (files.inTrash) {
                    if (event.key === Qt.Key_Up)
                        files.showRow(tree.rows - 1)
                    else if (event.key === Qt.Key_Right || event.key === Qt.Key_Return
                             || event.key === Qt.Key_Enter)
                        trashList.forceActiveFocus()
                    else if (event.key !== Qt.Key_Down)
                        return
                    event.accepted = true
                    return
                }
                switch (event.key) {
                case Qt.Key_Up:
                    if (row >= 0)
                        files.showRow(row - 1)
                    else
                        createButton.forceActiveFocus()
                    break
                case Qt.Key_Down:
                    if (row >= tree.rows - 1)
                        files.openTrash()
                    else
                        files.showRow(row + 1)
                    break
                case Qt.Key_Space:
                case Qt.Key_Menu:
                    if (row >= 0 && !event.isAutoRepeat)
                        files.openRowMenu(files.currentPath, tree.itemAtCell(Qt.point(0, row)), true)
                    break
                case Qt.Key_F2:
                    if (row >= 0)
                        files.askForNewName(files.currentPath)
                    break
                case Qt.Key_Delete:
                    if (row >= 0)
                        files.askToDelete([files.currentPath])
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

                readonly property bool current: files.drive === "" && !files.inTrash
                                                && filePath === files.currentPath
                // The folder that one is in, and those above it, are drawn open.
                readonly property bool onTheWay: files.drive === "" && !files.inTrash
                        && (current || files.currentPath.startsWith(filePath + "/"))

                implicitWidth: tree.width
                implicitHeight: 44
                radius: 8
                color: nodeDrop.containsDrag ? Theme.selection : current ? Theme.accentSoft : "transparent"
                border.color: Theme.focus
                border.width: current && tree.activeFocus ? 3 : 0

                DropArea {
                    id: nodeDrop

                    anchors.fill: parent
                    onDropped: files.moveTo(files.dragged, node.filePath)
                }

                // A line from the folder above, so that one sees what lies in what.
                Rectangle {
                    visible: node.depth > 0
                    x: (node.depth - 1) * 18 + 22
                    width: 2
                    height: parent.height
                    color: Theme.line
                }
                Image {
                    id: folderPicture

                    objectName: "treeIcon-" + node.fileName
                    x: 44 + node.depth * 18
                    anchors.verticalCenter: parent.verticalCenter
                    source: node.expanded || node.onTheWay ? "images/folder-open.svg" : "images/folder-closed.svg"
                    sourceSize: Qt.size(28, 28)
                }
                Text {
                    id: label

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: 80 + node.depth * 18
                    anchors.rightMargin: 46
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    text: node.fileName
                    color: node.current ? Theme.accent : Theme.text
                    font.pixelSize: 17
                    font.bold: node.current || node.onTheWay
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        tree.forceActiveFocus()
                        files.openFolder(node.filePath)
                    }
                }

                // Three dots, for Rename, Move, Remove and On Deck.
                Item {
                    id: folderDots

                    objectName: "folderMenu-" + node.fileName
                    anchors.right: parent.right
                    width: 44
                    height: 44

                    Rectangle {
                        anchors.centerIn: parent
                        width: 36
                        height: width
                        radius: width / 2
                        color: dotsArea.containsMouse ? Theme.selection : "transparent"

                        Row {
                            anchors.centerIn: parent
                            spacing: 3

                            Repeater {
                                model: 3

                                delegate: Rectangle {
                                    width: 5
                                    height: 5
                                    radius: 2.5
                                    color: Theme.label
                                }
                            }
                        }
                    }
                    MouseArea {
                        id: dotsArea

                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            tree.forceActiveFocus()
                            files.openRowMenu(node.filePath, folderDots, true)
                        }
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
                        color: Theme.label
                        font.pixelSize: 18
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: tree.toggleExpanded(node.row)
                    }
                }
            }
        }

        Rectangle {
            objectName: "trash"
            x: 4
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 6
            width: parent.width - 8
            height: 48
            radius: 8
            color: trashDrop.containsDrag ? Theme.selection : files.inTrash ? Theme.accentSoft : "transparent"
            border.color: Theme.focus
            border.width: files.inTrash && tree.activeFocus ? 3 : 0

            DropArea {
                id: trashDrop

                anchors.fill: parent
                onDropped: files.askToDelete(files.dragged)
            }
            Image {
                x: 10
                anchors.verticalCenter: parent.verticalCenter
                source: "images/trash.svg"
                sourceSize: Qt.size(28, 28)
            }
            Text {
                x: 48
                anchors.verticalCenter: parent.verticalCenter
                text: "Trash"
                color: Theme.text
                font.pixelSize: 18
            }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    tree.forceActiveFocus()
                    files.openTrash()
                }
            }
        }
    }

    // The card in the middle, which the list or the trash lies on.
    Pane {
        id: filesCard

        anchors.top: sidebar.top
        anchors.bottom: sidebar.bottom
        anchors.left: sidebar.right
        anchors.right: preview.left
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        title: files.inTrash ? "Trash" : ""
        icon: "images/trash.svg"
        visible: files.drive === ""
    }

    FilePreview {
        id: preview

        // In the trash, the thing that is chosen there.
        readonly property var thrown: files.inTrash
                ? files.trashItems[trashList.currentIndex] : undefined

        objectName: "preview"
        enabled: !files.editing
        anchors.top: sidebar.top
        anchors.bottom: sidebar.bottom
        anchors.right: parent.right
        anchors.rightMargin: 12
        width: Math.max(220, Math.min(320, parent.width * 0.26))
        visible: files.drive === ""
        folderModel: folders
        chosen: files.inTrash ? 0 : files.targets.length
        before: list
        after: topBar.homeButton
        onRenameRequested: files.askForNewName(files.targets[0])
        onMoveRequested: files.askWhereToMove(files.targets)
        onRemoveRequested: files.askToDelete(files.targets)
        onLeftRequested: list.forceActiveFocus()
        path: !visible ? "" : files.inTrash ? thrown?.path ?? "" : files.selected
        count: files.inTrash ? 0 : files.marked.length
        note: !files.foreign || files.inTrash || info.image === true ? ""
              : files.opener ? "Opens in " + files.opener.name + "."
              : "Press “Open with…” to choose an app for it."
    }

    // Above the list: what can be done with the chosen file, and Create.
    Item {
        id: actions

        enabled: !files.editing
        anchors.top: filesCard.top
        anchors.topMargin: 8
        anchors.left: filesCard.left
        anchors.right: filesCard.right
        height: buttons.height + crumbs.height + 16
        visible: files.drive === "" && !files.inTrash

        Flow {
            id: buttons

            x: 8
            y: 8
            width: parent.width - 16
            spacing: 8

            // The arrows move along the buttons, and down goes back to the list.
            Keys.onPressed: event => {
                const here = files.Window.activeFocusItem
                if (event.key === Qt.Key_Left)
                    here.nextItemInFocusChain(false).forceActiveFocus()
                else if (event.key === Qt.Key_Right)
                    here.nextItemInFocusChain(true).forceActiveFocus()
                else if (event.key === Qt.Key_Down)
                    list.forceActiveFocus()
                else
                    return
                event.accepted = true
            }

            // Those about a file are shown when one is chosen. Keyboard focus
            // passes over them while they are hidden.
            BarButton {
                id: openButton

                readonly property bool sheet: Paths.isSpreadsheet(files.selected)

                objectName: "openButton"
                visible: files.openable || files.opener !== undefined
                text: "Open"
                picture: files.opener ? files.opener.picture
                         : sheet ? "images/apps/cells.png" : "images/apps/inks.png"
                primary: true
                KeyNavigation.tab: openWithButton
                KeyNavigation.backtab: tree
                onClicked: files.opener ? files.openWith(files.opener, files.selected)
                                        : files.openDocument(files.selected, false)
            }
            BarButton {
                id: openWithButton

                objectName: "openWithButton"
                visible: files.foreign
                text: "Open with…"
                KeyNavigation.tab: deckButton
                KeyNavigation.backtab: openButton
                onClicked: openSheet.ask(files.selected)
            }
            BarButton {
                id: deckButton

                objectName: "deckButton"
                visible: files.targets.length > 0
                picture: "images/apps/ondeck.png"
                text: files.targets.length === 1 && Deck.has(files.targets[0])
                      ? "Take off deck" : "On Deck"
                KeyNavigation.tab: crumbs
                KeyNavigation.backtab: openWithButton
                onClicked: files.toggleDeck()
            }
        }
        Breadcrumb {
            id: crumbs

            objectName: "breadcrumb"
            anchors.top: buttons.bottom
            anchors.topMargin: 4
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.right: parent.right
            anchors.rightMargin: 8
            model: Paths.crumbs(folders.documentsPath, files.currentPath)
            KeyNavigation.tab: list
            KeyNavigation.backtab: deckButton
            onChosen: path => files.show(path)
            onDropped: path => files.moveTo(files.dragged, path)
        }
    }

    // What the columns of the list are.
    Item {
        id: columns

        objectName: "columns"
        anchors.top: actions.bottom
        anchors.left: list.left
        anchors.right: list.right
        height: 28
        visible: list.visible

        Text {
            x: 54
            anchors.verticalCenter: parent.verticalCenter
            text: "Name"
            color: Theme.muted
            font.pixelSize: 14
        }
        Text {
            objectName: "createdHeading"
            visible: list.dates
            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            width: 110
            text: "Creation date"
            color: Theme.muted
            font.pixelSize: 14
        }
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 2
            color: Theme.line
        }
    }

    ListView {
        id: list

        enabled: !files.editing
        objectName: "fileList"
        anchors.top: columns.bottom
        anchors.bottom: filesCard.bottom
        anchors.left: filesCard.left
        anchors.right: filesCard.right
        anchors.margins: 8
        // In a narrow list the name gets the room of the date.
        readonly property bool dates: width >= 420
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true
        visible: files.drive === "" && !files.inTrash

        KeyNavigation.tab: preview.renameButton
        KeyNavigation.backtab: crumbs

        // Opens a folder. A file is chosen, and the keyboard goes to what can be
        // done with it.
        function activate() {
            const row = currentItem as FileRow
            if (!row)
                return
            if (row.fileIsDir) {
                files.openFolder(row.filePath)
            } else if (files.marked.length > 0) {
                files.mark(row.filePath)
            } else {
                files.choose(row.filePath)
                if (openButton.visible)
                    openButton.forceActiveFocus()
                else
                    openWithButton.forceActiveFocus()
            }
        }

        // The arrows choose as they go.
        function step(by) {
            currentIndex = Math.max(0, Math.min(count - 1, currentIndex + by))
            const row = currentItem as FileRow
            if (row && files.marked.length === 0)
                files.choose(row.fileIsDir ? "" : row.filePath)
        }

        // A tap beside the files chooses none.
        TapHandler {
            onTapped: eventPoint => {
                if (list.indexAt(eventPoint.position.x + list.contentX,
                                 eventPoint.position.y + list.contentY) < 0) {
                    files.choose("")
                    list.forceActiveFocus()
                }
            }
        }

        Keys.onPressed: event => {
            switch (event.key) {
            case Qt.Key_Up:
                step(-1)
                break
            case Qt.Key_Down:
                step(1)
                break
            case Qt.Key_Return:
            case Qt.Key_Enter:
                if (!event.isAutoRepeat)
                    activate()
                break
            case Qt.Key_Backspace:
                files.show(folders.parentOf(files.currentPath))
                break
            case Qt.Key_Left:
                tree.forceActiveFocus()
                break
            case Qt.Key_Right:
                if (files.targets.length === 1)
                    preview.renameButton.forceActiveFocus()
                else if (files.targets.length > 1)
                    preview.moveButton.forceActiveFocus()
                break
            case Qt.Key_Space:
            case Qt.Key_Menu:
                if (currentItem && !event.isAutoRepeat) {
                    const row = currentItem as FileRow
                    if (row.fileIsDir)
                        files.openRowMenu(row.filePath, row, false)
                    else
                        activate()
                }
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
            // Another program may have changed what the preview shows.
            onDataChanged: preview.reload()
            onRowsInserted: preview.reload()
            onRowsRemoved: preview.reload()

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

        objectName: "row-" + fileName
        width: ListView.view.width
        height: 48
        radius: 8
        color: rowDrop.containsDrag ? Theme.selection : marked ? Theme.selection
               : filePath === files.selected ? Theme.accentSoft
               : current && ListView.view.activeFocus ? Theme.hover : "transparent"
        border.color: Theme.focus
        border.width: current && ListView.view.activeFocus ? 3 : 0

        Image {
            x: 10
            anchors.verticalCenter: parent.verticalCenter
            source: fileRow.fileIsDir ? "images/apps/files.svg" : Paths.fileIcon(fileRow.fileName)
            sourceSize: Qt.size(32, 32)
        }
        Text {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 54
            anchors.rightMargin: list.dates ? 206 : 66
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideMiddle
            text: fileRow.fileName
            color: Theme.text
            font.pixelSize: 18
        }
        DropArea {
            id: rowDrop

            anchors.fill: parent
            enabled: fileRow.fileIsDir && !files.dragged.includes(fileRow.filePath)
            onDropped: files.moveTo(files.dragged, fileRow.filePath)
        }
        // With Ctrl held, a file is marked with the others, and can be handled together.
        TapHandler {
            acceptedModifiers: Qt.ControlModifier
            enabled: !fileRow.fileIsDir
            onTapped: {
                fileRow.ListView.view.currentIndex = fileRow.index
                fileRow.ListView.view.forceActiveFocus()
                files.markMore(fileRow.filePath)
            }
        }
        TapHandler {
            acceptedModifiers: Qt.NoModifier
            onTapped: {
                fileRow.ListView.view.currentIndex = fileRow.index
                fileRow.ListView.view.forceActiveFocus()
                if (fileRow.fileIsDir)
                    files.openFolder(fileRow.filePath)
                else if (files.marked.length > 0)
                    files.mark(fileRow.filePath)
                else
                    files.choose(fileRow.filePath)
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
            objectName: "created-" + fileRow.fileName
            visible: list.dates
            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            width: 110
            text: files.createdText(fileRow.filePath)
            color: Theme.muted
            font.pixelSize: 15
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: list.dates ? 142 : 12
            anchors.verticalCenter: parent.verticalCenter
            visible: fileRow.marked
            text: "✓"
            color: Theme.accent
            font.pixelSize: 20
            font.bold: true
        }
        Image {
            objectName: "onDeck-" + fileRow.fileName
            anchors.right: parent.right
            anchors.rightMargin: list.dates ? 170 : 40
            anchors.verticalCenter: parent.verticalCenter
            visible: Deck.has(fileRow.filePath)
            source: "images/apps/ondeck.png"
            sourceSize: Qt.size(24, 24)
        }
    }

    Item {
        id: trashView

        enabled: !files.editing
        anchors.top: filesCard.top
        anchors.topMargin: 60
        anchors.bottom: filesCard.bottom
        anchors.left: filesCard.left
        anchors.right: filesCard.right
        visible: files.drive === "" && files.inTrash

        Flow {
            id: trashButtons

            x: 8
            y: 8
            width: parent.width - 16
            spacing: 8

            BarButton {
                id: restoreButton

                objectName: "restoreButton"
                text: "Put back"
                enabled: files.trashItems.length > 0
                KeyNavigation.tab: purgeButton
                KeyNavigation.backtab: tree
                KeyNavigation.right: purgeButton
                KeyNavigation.down: trashList
                onClicked: files.restoreCurrent()
            }
            BarButton {
                id: purgeButton

                objectName: "purgeButton"
                danger: true
                text: "Remove forever"
                enabled: files.trashItems.length > 0
                KeyNavigation.tab: emptyButton
                KeyNavigation.backtab: restoreButton
                KeyNavigation.left: restoreButton
                KeyNavigation.right: emptyButton
                KeyNavigation.down: trashList
                onClicked: files.askToPurge(files.trashItems[trashList.currentIndex].path)
            }
            BarButton {
                id: emptyButton

                objectName: "emptyButton"
                danger: true
                text: "Empty"
                enabled: files.trashItems.length > 0
                KeyNavigation.tab: trashList
                KeyNavigation.backtab: purgeButton
                KeyNavigation.left: purgeButton
                KeyNavigation.down: trashList
                onClicked: files.askToPurge("")
            }
        }

        ListView {
            id: trashList

            objectName: "trashList"
            anchors.top: trashButtons.bottom
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 8
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            activeFocusOnTab: true
            model: files.trashItems

            KeyNavigation.tab: topBar.homeButton
            KeyNavigation.backtab: emptyButton
            Keys.onPressed: event => {
                if (event.key === Qt.Key_Left || event.key === Qt.Key_Backspace) {
                    tree.forceActiveFocus()
                } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    if (count > 0)
                        restoreButton.forceActiveFocus()
                } else if (event.key === Qt.Key_Delete) {
                    if (count > 0)
                        files.askToPurge(files.trashItems[currentIndex].path)
                } else {
                    return
                }
                event.accepted = true
            }

            delegate: Rectangle {
                id: thrown

                required property var modelData
                required property int index

                objectName: "trashed-" + modelData.name
                width: ListView.view.width
                height: 48
                radius: 8
                color: ListView.isCurrentItem ? Theme.accentSoft : "transparent"
                border.color: Theme.focus
                border.width: ListView.isCurrentItem && ListView.view.activeFocus ? 3 : 0

                Image {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    source: thrown.modelData.isFolder ? "images/apps/files.svg"
                                                      : Paths.fileIcon(thrown.modelData.name)
                    sourceSize: Qt.size(32, 32)
                }
                Text {
                    anchors.left: parent.left
                    anchors.right: origin.left
                    anchors.leftMargin: 54
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideMiddle
                    text: thrown.modelData.name
                    color: Theme.text
                    font.pixelSize: 18
                }
                Text {
                    id: origin

                    anchors.right: parent.right
                    anchors.rightMargin: 16
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(implicitWidth, parent.width * 0.4)
                    elide: Text.ElideMiddle
                    text: "from " + thrown.modelData.folder
                    color: Theme.muted
                    font.pixelSize: 15
                }
                TapHandler {
                    onTapped: {
                        thrown.ListView.view.currentIndex = thrown.index
                        thrown.ListView.view.forceActiveFocus()
                    }
                }
            }
        }

        Text {
            anchors.centerIn: trashList
            visible: trashList.count === 0
            text: "The trash is empty"
            color: Theme.muted
            font.pixelSize: 18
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
        color: Theme.button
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
            color: Theme.onDark
            font.pixelSize: 16
        }
    }

    Text {
        anchors.centerIn: list
        visible: list.visible && list.count === 0
        text: "This folder is empty"
        color: Theme.muted
        font.pixelSize: 18
    }

    Rectangle {
        anchors.horizontalCenter: actions.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 16
        width: note.implicitWidth + 32
        height: 40
        radius: 20
        color: Theme.button
        visible: files.message !== ""

        Text {
            id: note

            anchors.centerIn: parent
            text: files.message
            color: Theme.onDark
            font.pixelSize: 16
        }
    }

    CloudView {
        id: cloudView

        enabled: !files.editing
        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        visible: files.drive !== "" && !files.webDrive
        service: visible ? files.drive : ""
        drive: visible ? Cloud.drive(files.drive) : null
        name: files.shownDrive?.name ?? ""
        icon: files.shownDrive?.icon ?? ""
        onCreateRequested: button => files.openMenu(button)
        onEditRequested: (cloud, path) => files.editCloudFile(cloud, path)
        onWebChosen: Prefs[files.drive + "Web"] = true
    }

    // A cloud drive shown as its own web page.
    Item {
        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        visible: files.webDrive

        Loader {
            id: drivePage

            anchors.fill: parent
            active: files.embedded && files.webDrive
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
                color: Theme.label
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

        // The button it was opened from.
        property Item from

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
            id: menuPanel

            width: 200
            height: 176
            radius: 12
            color: Theme.panel
            border.color: Theme.edge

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
        color: Theme.scrim
        visible: false
        // Comes softly, and short.
        onVisibleChanged: {
            if (visible)
                dialogIn.restart()
        }

        NumberAnimation on opacity {
            id: dialogIn

            running: false
            from: 0
            to: 1
            duration: 150
        }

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
            color: Theme.panel

            Column {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 12

                Text {
                    text: files.renaming === "" ? "New folder" : "Rename"
                    color: Theme.text
                    font.pixelSize: 22
                }
                Rectangle {
                    width: parent.width
                    height: 48
                    radius: 8
                    color: Theme.page
                    border.color: Theme.focus
                    border.width: nameInput.activeFocus ? 3 : 0

                    TextInput {
                        id: nameInput

                        objectName: "nameInput"
                        anchors.fill: parent
                        anchors.margins: 12
                        verticalAlignment: TextInput.AlignVCenter
                        clip: true
                        color: Theme.text
                        selectionColor: Theme.selection
                        selectedTextColor: Theme.text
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
                    color: Theme.danger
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

        // The folder the menu is for, and where it was opened.
        property string path
        property bool fromTree

        function close() {
            visible = false
            if (fromTree)
                tree.forceActiveFocus()
            else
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
            color: Theme.panel
            border.color: Theme.edge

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
                    KeyNavigation.backtab: menuDeck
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
                    danger: true
                    text: "Remove"
                    KeyNavigation.tab: menuDeck
                    KeyNavigation.down: menuDeck
                    KeyNavigation.backtab: menuMove
                    KeyNavigation.up: menuMove
                    onClicked: {
                        rowMenu.visible = false
                        files.askToDelete([rowMenu.path])
                    }
                }
                BarButton {
                    id: menuDeck

                    objectName: "menuDeck"
                    width: 184
                    text: Deck.has(rowMenu.path) ? "Take off deck" : "Add to On Deck"
                    KeyNavigation.tab: menuRename
                    KeyNavigation.backtab: menuDelete
                    KeyNavigation.up: menuDelete
                    onClicked: {
                        if (Deck.has(rowMenu.path))
                            Deck.removeFile(rowMenu.path)
                        else
                            Deck.addFile(rowMenu.path, true)
                        rowMenu.close()
                    }
                }
            }
        }
    }

    // Which app to open a file with that Albatross cannot open itself.
    Sheet {
        id: openSheet

        property string path

        function ask(file) {
            path = file
            visible = true
            openList.currentIndex = Math.max(0, files.openers.indexOf(files.opener))
            if (files.openers.length > 0)
                openList.forceActiveFocus()
            else
                openCancel.forceActiveFocus()
        }

        function choose(app) {
            const file = path
            files.closeOverlay(openSheet)
            files.openAndRemember(app, file)
            if (openButton.visible)
                openButton.forceActiveFocus()
        }

        objectName: "openSheet"
        title: "Open with"
        panelHeight: 460
        onDismissed: files.closeOverlay(openSheet)

        Text {
            id: openAbout

            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: files.openers.length === 0
                  ? "There is no app to open it with yet. You can get more in Apps, "
                    + "which is turned on in Settings, Apps."
                  : files.ending(openSheet.path) !== ""
                    ? "Albatross will remember the app for all files that end in "
                      + files.ending(openSheet.path) + "."
                    : ""
            color: Theme.label
            font.pixelSize: 16
        }
        ListView {
            id: openList

            objectName: "openList"
            anchors.top: openAbout.bottom
            anchors.topMargin: 12
            anchors.bottom: openCancel.top
            anchors.bottomMargin: 12
            width: parent.width
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            activeFocusOnTab: true
            keyNavigationEnabled: false
            model: files.openers
            KeyNavigation.tab: openCancel

            Keys.onPressed: event => {
                if (event.key === Qt.Key_Up) {
                    currentIndex = Math.max(0, currentIndex - 1)
                } else if (event.key === Qt.Key_Down) {
                    if (currentIndex < count - 1)
                        currentIndex++
                    else
                        openCancel.forceActiveFocus()
                } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    if (!event.isAutoRepeat && count > 0)
                        openSheet.choose(files.openers[currentIndex])
                } else {
                    return
                }
                event.accepted = true
            }

            delegate: Rectangle {
                id: choice

                required property var modelData
                required property int index

                objectName: "openWith-" + modelData.name
                width: ListView.view.width
                height: 48
                radius: 8
                color: ListView.isCurrentItem && openList.activeFocus ? Theme.accentSoft
                       : choiceArea.containsMouse ? Theme.hover : "transparent"
                border.color: Theme.focus
                border.width: ListView.isCurrentItem && openList.activeFocus ? 3 : 0

                Image {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    source: choice.modelData.picture
                    sourceSize: Qt.size(32, 32)
                }
                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 54
                    anchors.rightMargin: 8
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: choice.modelData.name
                    color: Theme.text
                    font.pixelSize: 18
                }
                MouseArea {
                    id: choiceArea

                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: openSheet.choose(choice.modelData)
                }
            }
        }
        BarButton {
            id: openCancel

            objectName: "openCancel"
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            text: "Cancel"
            KeyNavigation.up: openList
            KeyNavigation.backtab: openList
            onClicked: files.closeOverlay(openSheet)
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
                color: ListView.isCurrentItem ? Theme.accentSoft : "transparent"
                border.color: Theme.focus
                border.width: ListView.isCurrentItem ? 3 : 0

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 12 + target.modelData.depth * 22
                    anchors.rightMargin: 8
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    readonly property bool here: target.modelData.path === files.currentPath

                    text: target.modelData.name + (here ? " (here)" : "")
                    color: here ? Theme.muted : Theme.text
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

        title: "Remove?"
        panelHeight: 210
        onDismissed: files.closeOverlay(deleteSheet)

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: (files.chosen.length === 1 ? "“" + files.fileName(files.chosen[0]) + "” is"
                                             : files.chosen.length + " items are")
                  + " put in the trash. You can put " + (files.chosen.length === 1 ? "it" : "them") + " back."
            color: Theme.label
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
                danger: true
                text: "Remove"
                KeyNavigation.tab: keepFiles
                KeyNavigation.backtab: keepFiles
                KeyNavigation.left: keepFiles
                onClicked: {
                    files.closeOverlay(deleteSheet)
                    files.trashPaths(files.chosen)
                }
            }
        }
    }

    Sheet {
        id: purgeSheet

        objectName: "purgeSheet"
        title: "Remove for good?"
        panelHeight: 210
        onDismissed: files.closePurge()

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: (files.purging === "" ? "Everything in the trash is removed."
                                        : "“" + files.fileName(files.purging) + "” is removed.")
                  + " It cannot be put back."
            color: Theme.label
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: keepTrash

                objectName: "keepTrashButton"
                text: "Cancel"
                KeyNavigation.tab: confirmPurge
                KeyNavigation.backtab: confirmPurge
                KeyNavigation.right: confirmPurge
                onClicked: files.closePurge()
            }
            BarButton {
                id: confirmPurge

                objectName: "confirmPurgeButton"
                danger: true
                text: "Remove forever"
                KeyNavigation.tab: keepTrash
                KeyNavigation.backtab: keepTrash
                KeyNavigation.left: keepTrash
                onClicked: files.purge()
            }
        }
    }

    // The open documents, in the order they were opened: {key, fromHome, slot}.
    // Each keeps its view while it is open, over Diggy; only the one shown is
    // seen and takes the keys.
    property var documents: []

    Component {
        id: documentSlot

        FocusScope {
            id: slot

            // "inks" or "cells", and the file, empty for a new one.
            required property string key
            required property string app
            required property string path
            required property bool isNew
            readonly property Item view: loader.item

            // Over Diggy, or in its app's window.
            parent: files.hosts[app] ?? files
            anchors.fill: parent
            visible: files.apart ? key === files.shownIn[app] : key === files.shownDoc

            Loader {
                id: loader

                anchors.fill: parent
                focus: true
                // Once it has its size: the page is laid out for its width as the
                // document is read.
                active: slot.width > 0 && slot.height > 0
                sourceComponent: slot.app === "cells" ? spreadsheetView : writerView
            }

            Component {
                id: writerView

                Editor {
                    folderModel: folders
                    filePath: slot.path
                    newIn: folders.documentsPath
                    isNew: slot.isNew
                    focus: true
                    twoRows: files.apart
                    tabs: files.tabsOf(slot.app)
                    tabKey: slot.key
                    onTabChosen: key => files.tabChosen(key)
                    onSettingsWanted: topic => files.settingsWanted(topic)
                    onClosed: files.documentClosed(slot.key)
                }
            }

            Component {
                id: spreadsheetView

                Cells {
                    folderModel: folders
                    filePath: slot.path
                    newIn: folders.documentsPath
                    isNew: slot.isNew
                    focus: true
                    twoRows: files.apart
                    tabs: files.tabsOf(slot.app)
                    tabKey: slot.key
                    onTabChosen: key => files.tabChosen(key)
                    onSettingsWanted: topic => files.settingsWanted(topic)
                    onClosed: files.documentClosed(slot.key)
                }
            }
        }
    }

    // Cloud drives, from the gear. One that is added gets a tab, and nothing is
    // contacted until it is opened there.
    AccountsSheet {
        id: accounts

        function tell(key, on) {
            const entry = Drives.list.find(drive => drive.key === key)
            Notices.post({ source: "", icon: entry.icon, title: entry.name,
                           text: on ? "Added to Files and folders." : "Removed from Files and folders." })
        }

        entries: Drives.list.filter(drive => (Prefs[drive.key] === true) === (mode === "manage"))
                            .map(drive => ({ key: drive.key, name: drive.name, icon: drive.icon }))
        emptyText: mode === "add" ? "Every cloud drive is added." : "No cloud drives yet."
        note: mode === "add" ? "Nothing is contacted until you open it in Files and folders." : ""
        onPicked: key => {
            Prefs[key] = true
            tell(key, true)
            close()
            files.openDrive(key)
        }
        onActed: key => {
            Prefs[key] = false
            tell(key, false)
            focusRow(0)
        }
        onClosed: driveSettings.forceActiveFocus()
    }
}
