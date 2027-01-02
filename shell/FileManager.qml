pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import Qt.labs.folderlistmodel
import "drives.js" as Drives
import "paths.js" as Paths
import "dates.js" as Dates
import "folderwords.js" as FolderWords

// Diggy, the file manager. To the left: Create, the drives (the computer and the
// cloud drives that are added), On Deck, the folders of the drive shown and the
// trash; or, while searching, the search. In the middle the folder that is open, its
// folders as large buttons above its files, and to the right the chosen file.
// Choosing a file shows what can be done with it; Inks and Cells open on top of
// Diggy, and other apps in windows of their own.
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
    // Several are being chosen: a press marks a file or a folder instead of opening
    // it. Begun with the button Select several, or by marking one.
    property bool picking: false
    readonly property bool selecting: picking || marked.length > 0
    // Where a row of marks made with Shift begins.
    property string markedFrom: ""
    // What the buttons above the list act on.
    readonly property var targets: marked.length > 0 ? marked : selected !== "" ? [selected] : []
    // Whether the chosen file opens in Inks or Cells.
    readonly property bool openable: marked.length === 0 && selected !== ""
            && (Paths.isSpreadsheet(selected) || reader.isDocument(selected))
    // The trash is shown instead of a folder.
    property bool inTrash: false
    property var trashItems: []
    // What is on deck from Diggy is shown instead of a folder.
    property bool inDeck: false
    readonly property var deckFiles: Deck.items.filter(item => item.kind === "file" && !item.done)
    // The search is shown to the left, in place of the drives and the folders, and
    // what it found.
    property bool searching: false
    property var found: []
    // Something can be made where one is.
    readonly property bool canCreate: !inTrash && !inDeck && (drive === "" || cloudView.ready)
    // How the files are ordered, as FolderListModel takes it.
    readonly property int sortField: Prefs.fileOrder === "newest" || Prefs.fileOrder === "oldest"
                                     ? FolderListModel.Time
                                     : Prefs.fileOrder === "largest" || Prefs.fileOrder === "smallest"
                                       ? FolderListModel.Size : FolderListModel.Name
    readonly property bool sortReversed: ["nameDown", "oldest", "smallest"].includes(Prefs.fileOrder)
    readonly property var orders: [
        { key: "name", label: "Name, A to Z", short: "Name" },
        { key: "nameDown", label: "Name, Z to A", short: "Name, Z to A" },
        { key: "newest", label: "Changed, newest first", short: "Newest" },
        { key: "oldest", label: "Changed, oldest first", short: "Oldest" },
        { key: "largest", label: "Largest first", short: "Largest" },
        { key: "smallest", label: "Smallest first", short: "Smallest" }
    ]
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
    // A question from Inks for an AI assistant.
    signal askWanted(string key, string question)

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
        markedFrom = ""
        picking = false
    }

    // Begins choosing several, with the chosen file as the first; or leaves it.
    function toggleSelecting() {
        if (selecting) {
            clearSelection()
        } else {
            picking = true
            if (selected !== "")
                mark(selected)
        }
        message = ""
        list.forceActiveFocus()
    }

    // Everything in the folder, as it is shown: the large folders, then the rows.
    function shownPaths() {
        const all = []
        for (let at = 0; at < list.tileCount; ++at)
            all.push(folderOnly.get(at, "filePath"))
        for (let at = 0; at < listed.count; ++at)
            all.push(listed.get(at, "filePath"))
        return all
    }

    // All of them, or none when all are marked already.
    function markAll() {
        const all = shownPaths()
        picking = true
        marked = allMarked ? [] : all
        selected = ""
        message = ""
        list.forceActiveFocus()
    }
    readonly property bool allMarked: marked.length > 0 && marked.length >= list.count + list.tileCount

    // With Shift: everything from where the marks began to this one.
    function markTo(path) {
        const all = shownPaths()
        const to = all.indexOf(path)
        let from = all.indexOf(markedFrom !== "" ? markedFrom : selected)
        if (to < 0)
            return
        if (from < 0)
            from = to
        markedFrom = all[from]
        marked = all.slice(Math.min(from, to), Math.max(from, to) + 1)
        selected = ""
        message = ""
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
        inDeck = false
        clearSelection()
        message = ""
        inTrash = true
        refreshTrash()
        trashList.currentIndex = 0
    }

    function refreshTrash() {
        keepPlace(trashList, () => trashItems = folders.trashed())
    }

    // Changes what a list shows, and leaves the list where it was scrolled, with the
    // next one chosen when the chosen one is gone.
    function keepPlace(view, change) {
        const at = view.currentIndex
        const offset = view.contentY - view.originY
        change()
        view.forceLayout()
        view.currentIndex = Math.max(0, Math.min(at, view.count - 1))
        view.contentY = view.originY + Math.max(0, Math.min(offset, view.contentHeight - view.height))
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
        markedFrom = path
        selected = ""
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
        picking = false
        list.forceActiveFocus()
    }

    // Shows what is on deck from Diggy in the middle.
    function openDeck() {
        drive = ""
        inTrash = false
        clearSelection()
        message = ""
        inDeck = true
        deckList.currentIndex = 0
    }

    function openDeckItem(index) {
        const item = deckFiles[index]
        if (item)
            openPath(item.path)
    }

    function takeOffDeck(index) {
        const item = deckFiles[index]
        if (!item)
            return
        keepPlace(deckList, () => Deck.removeFile(item.path))
        message = "Taken off On Deck"
    }

    // The folder something is in, as the user sees it.
    function whereText(path) {
        const above = folders.parentOf(path)
        return above === folders.documentsPath ? "Computer"
                : above.substring(folders.documentsPath.length + 1)
    }

    // The search, to the left, from the gear or with Ctrl+F.
    function openSearch() {
        searching = true
        searchInput.selectAll()
        searchInput.forceActiveFocus()
    }

    function closeSearch() {
        searching = false
        found = []
        searchInput.text = ""
        if (drive === "")
            tree.forceActiveFocus()
        else
            cloudView.enterTree()
    }

    // What the search found: a folder is opened, and a file is chosen in its folder.
    function revealFound(entry) {
        if (entry.isFolder) {
            show(entry.path)
        } else {
            show(folders.parentOf(entry.path))
            choose(entry.path)
        }
    }

    // Shows what On Deck or the search on the home screen points at.
    function openPath(path) {
        greeted = true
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
        else if (inTrash)
            trashList.forceActiveFocus()
        else if (inDeck)
            deckList.forceActiveFocus()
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
        greeted = true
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
        inDeck = false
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
        inDeck = false
        drive = ""
        currentPath = path
        message = ""
        list.held = null
        list.currentIndex = 0
        list.tileAt = -1
        list.toTop()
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

    Component.onCompleted: {
        tree.forceActiveFocus()
        Qt.callLater(greet)
    }

    // Files and folders greets with its picture when it is started: not when it is there
    // only for a document of Inks or Cells, nor when it is opened to show something.
    readonly property bool browsing: visible && (shownDoc === "" || apart)
    property bool greeted: false
    onBrowsingChanged: Qt.callLater(greet)

    function greet() {
        if (!browsing || greeted)
            return
        greeted = true
        welcome.greet()
    }

    // Ctrl+F searches, as in Inks.
    Keys.onPressed: event => {
        if (files.shownDoc === "" && event.key === Qt.Key_F && (event.modifiers & Qt.ControlModifier)) {
            files.openSearch()
            event.accepted = true
        }
    }

    Keys.onEscapePressed: event => {
        if (files.shownDoc === "" && !event.isAutoRepeat) {
            // A short press also leaves nothing chosen.
            if (files.targets.length > 0 || files.selecting) {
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

    Finder {
        id: finder
    }

    // The folders of the folder shown, for the large buttons above the files.
    FolderListModel {
        id: folderOnly

        folder: Prefs.folderTiles ? folders.urlOf(files.currentPath) : ""
        showFiles: false
        showHidden: false
        showDotAndDotDot: false
        sortField: files.sortField === FolderListModel.Size ? FolderListModel.Name : files.sortField
        sortReversed: files.sortReversed
        sortCaseSensitive: false
        onRowsAboutToBeRemoved: list.hold()
        onRowCountChanged: list.restore()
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
        following: driveSettings
        previous: files.inTrash ? preview.purgeButton : preview.removeButton
        help: title
        tour: true
        about: true
        onHelpChosen: key => {
            if (key === "tour")
                tour.begin(topBar.helpButton)
            else if (key === "about")
                aboutSheet.begin(topBar.helpButton)
        }
        helpPrevious: driveSettings
        helpNext: files.canCreate ? createButton : computerPlace
        onHomeClicked: files.homeClicked()

        BarButton {
            objectName: "ownView"
            anchors.right: driveSettings.left
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            visible: files.webDrive && Cloud.drive(files.drive) !== null
            text: "Use Albatross's view"
            onClicked: Prefs[files.drive + "Web"] = false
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
            KeyNavigation.backtab: topBar.switchButton
            KeyNavigation.right: topBar.helpButton
            Keys.onDownPressed: files.canCreate ? createButton.forceActiveFocus()
                                                : computerPlace.forceActiveFocus()
            onClicked: driveMenu.visible ? driveMenu.close() : driveMenu.open()

            // The search, as in Inks, and the cloud drives, which are added and taken
            // away here.
            DropMenu {
                id: driveMenu

                objectName: "gearMenu"
                from: driveSettings
                entries: [{ key: "search", label: "Search" }, { line: true },
                          { key: "add", label: "Add account…" }, { key: "manage", label: "Manage accounts…" }]
                onChosen: key => key === "search" ? files.openSearch() : accounts.begin(key)
            }
        }
    }

    Pane {
        id: sidebar

        // What Create and the line under it take, above the places.
        readonly property int createBand: 74

        // The stops for the arrows and Tab, from Create down to the folders.
        function stops() {
            if (files.searching)
                return [createButton, searchClose]
            const list = [createButton, computerPlace]
            for (let at = 0; at < cloudPlaces.count; ++at)
                list.push(cloudPlaces.itemAt(at))
            list.push(deckPlace)
            list.push(files.drive === "" ? tree : cloudView.treeItem)
            return list.filter(item => item && item.visible && item.enabled)
        }

        // From one stop to the one above or below it. Coming down into the folders
        // from above opens the first, as the arrows open the folders there.
        function step(from, by) {
            const list = stops()
            const next = list[list.indexOf(from) + by]
            if (!next)
                return
            if (next === tree) {
                if (by > 0 && (files.currentRow() < 0 || files.inDeck || files.inTrash) && tree.rows > 0)
                    files.showRow(0)
                tree.forceActiveFocus()
            } else if (next === cloudView.treeItem) {
                cloudView.enterTree()
            } else {
                next.forceActiveFocus()
            }
        }

        enabled: !files.editing
        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.margins: 12
        width: Math.min(280, parent.width * 0.24)

        // Create is on top, with a line between it and the places below.
        CreateButton {
            id: createButton

            objectName: "createButton"
            x: 8
            y: 4
            width: parent.width - 16
            // Nothing is made in the trash or on deck, or on a drive not signed in to.
            enabled: files.canCreate
            text: "Create"
            KeyNavigation.tab: files.searching ? searchClose : computerPlace
            KeyNavigation.backtab: topBar.helpButton
            Keys.onDownPressed: sidebar.step(createButton, 1)
            Keys.onUpPressed: driveSettings.forceActiveFocus()
            Keys.onRightPressed: files.focusFolder()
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

        // The drives, then On Deck.
        Column {
            id: places

            x: 4
            y: sidebar.createBand
            width: parent.width - 8
            spacing: 4
            visible: !files.searching

            Place {
                id: computerPlace

                readonly property bool atTop: files.drive === "" && !files.inTrash && !files.inDeck
                                              && files.currentPath === folders.documentsPath

                objectName: "place-harddrive"
                label: "Computer"
                picture: "images/services/harddrive.svg"
                current: files.drive === "" && !files.inTrash && !files.inDeck
                ringed: atTop && tree.activeFocus
                takesDrops: true
                onDroppedOn: files.moveTo(files.dragged, folders.documentsPath)
                onChosen: files.show(folders.documentsPath)
            }
            Repeater {
                id: cloudPlaces

                model: files.cloud

                delegate: Place {
                    required property var modelData

                    objectName: "place-" + modelData.key
                    label: modelData.name
                    picture: "images/services/" + modelData.icon
                    current: files.drive === modelData.key
                    ringed: current && cloudView.treeFocused && cloudView.atTop
                    onChosen: {
                        if (files.drive === modelData.key && cloudView.ready)
                            cloudView.openTop()
                        else
                            files.openDrive(modelData.key)
                    }
                }
            }
            Rectangle {
                width: parent.width
                height: 2
                color: Theme.line
            }
            Place {
                id: deckPlace

                objectName: "place-ondeck"
                label: "On Deck"
                picture: "images/apps/ondeck.png"
                count: files.deckFiles.length
                current: files.inDeck
                onChosen: files.openDeck()
            }
            Rectangle {
                width: parent.width
                height: 2
                color: Theme.line
            }
        }

        TreeView {
            id: tree

            objectName: "folderTree"
            anchors.top: places.bottom
            anchors.topMargin: 4
            anchors.bottom: trashPlace.top
            anchors.bottomMargin: 6
            anchors.left: parent.left
            anchors.leftMargin: 4
            anchors.right: treeBar.left
            anchors.rightMargin: 2
            visible: !files.searching && files.drive === ""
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

            KeyNavigation.tab: files.inTrash ? restoreButton : files.inDeck ? deckOpen : crumbs
            KeyNavigation.backtab: deckPlace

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
                    // From the first folder to the top of the computer, and from
                    // there up to On Deck.
                    if (row >= 0 && !files.inDeck)
                        files.showRow(row - 1)
                    else
                        sidebar.step(tree, -1)
                    break
                case Qt.Key_Down:
                    if (files.inDeck)
                        files.showRow(0)
                    else if (row >= tree.rows - 1)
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
                        files.focusFolder()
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
                    files.focusFolder()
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

                readonly property bool current: files.drive === "" && !files.inTrash && !files.inDeck
                                                && filePath === files.currentPath
                // The folder that one is in, and those above it, are drawn open.
                readonly property bool onTheWay: files.drive === "" && !files.inTrash && !files.inDeck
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
        ScrollHandle {
            id: treeBar

            anchors.top: tree.top
            anchors.bottom: tree.bottom
            anchors.right: parent.right
            view: tree
        }

        // The folders of a cloud drive, from CloudView.
        Item {
            id: cloudTreeHost

            anchors.top: places.bottom
            anchors.topMargin: 4
            anchors.bottom: trashPlace.top
            anchors.bottomMargin: 6
            anchors.left: parent.left
            anchors.leftMargin: 4
            anchors.right: parent.right
            anchors.rightMargin: 4
            visible: !files.searching && files.drive !== ""
        }

        Place {
            id: trashPlace

            objectName: "trash"
            x: 4
            width: parent.width - 8
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 6
            visible: !files.searching
            label: "Trash"
            picture: "images/trash.svg"
            current: files.inTrash
            ringed: files.inTrash && tree.activeFocus
            takesDrops: true
            onDroppedOn: files.askToDelete(files.dragged)
            onChosen: {
                tree.forceActiveFocus()
                files.openTrash()
            }
        }

        // The search, in place of the drives and the folders while it is open. It
        // looks through the names of the files and folders on the computer.
        Item {
            id: searchArea

            x: 4
            y: sidebar.createBand
            width: parent.width - 8
            height: parent.height - y
            visible: files.searching

            Keys.onEscapePressed: event => {
                if (!event.isAutoRepeat)
                    files.closeSearch()
            }

            Timer {
                id: searchWait

                interval: 150
                onTriggered: files.found = searchInput.text.trim() === ""
                             ? [] : finder.find(searchInput.text, 50)
            }

            Text {
                id: searchHeading

                x: 8
                anchors.verticalCenter: searchClose.verticalCenter
                text: "Search"
                color: Theme.text
                font.pixelSize: 20
                font.bold: true
            }
            BarButton {
                id: searchClose

                objectName: "diggySearchClose"
                anchors.right: parent.right
                y: 4
                implicitWidth: 100
                text: "Close"
                KeyNavigation.tab: searchInput
                KeyNavigation.backtab: createButton
                KeyNavigation.down: searchInput
                KeyNavigation.up: createButton
                onClicked: files.closeSearch()
            }
            Rectangle {
                id: searchField

                anchors.top: searchClose.bottom
                anchors.topMargin: 10
                width: parent.width
                height: 48
                radius: 24
                color: Theme.page
                border.color: searchInput.activeFocus ? Theme.focus : Theme.edge
                border.width: searchInput.activeFocus ? 3 : 1

                Image {
                    x: 14
                    anchors.verticalCenter: parent.verticalCenter
                    source: "images/search.svg"
                    sourceSize: Qt.size(20, 20)
                }
                TextInput {
                    id: searchInput

                    objectName: "diggySearchInput"
                    anchors.fill: parent
                    anchors.leftMargin: 44
                    anchors.rightMargin: 16
                    verticalAlignment: TextInput.AlignVCenter
                    clip: true
                    color: Theme.text
                    selectionColor: Theme.selection
                    selectedTextColor: Theme.text
                    selectByMouse: true
                    font.pixelSize: 18
                    KeyNavigation.tab: searchResults
                    KeyNavigation.backtab: searchClose
                    KeyNavigation.up: searchClose
                    onTextChanged: searchWait.restart()
                    Keys.onDownPressed: {
                        if (searchResults.count > 0) {
                            searchResults.currentIndex = 0
                            searchResults.forceActiveFocus()
                        }
                    }
                    onAccepted: {
                        searchWait.stop()
                        searchWait.triggered()
                        if (files.found.length > 0) {
                            searchResults.currentIndex = 0
                            searchResults.forceActiveFocus()
                            files.revealFound(files.found[0])
                        }
                    }
                }
                Text {
                    anchors.fill: searchInput
                    verticalAlignment: Text.AlignVCenter
                    visible: searchInput.text === ""
                    elide: Text.ElideRight
                    text: "Name of a file or folder"
                    color: Theme.muted
                    font.pixelSize: 17
                }
            }
            Text {
                id: searchNote

                objectName: "diggySearchNote"
                anchors.top: searchField.bottom
                anchors.topMargin: 10
                x: 8
                width: parent.width - 16
                wrapMode: Text.Wrap
                visible: text !== ""
                text: searchInput.text.trim() === "" ? "Looks through the names on this computer."
                      : !searchWait.running && files.found.length === 0 ? "Nothing here has that name." : ""
                color: Theme.muted
                font.pixelSize: 15
            }
            ListView {
                id: searchResults

                objectName: "diggySearchResults"
                anchors.top: searchField.bottom
                anchors.topMargin: 8
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: searchBar.left
                anchors.rightMargin: 2
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                activeFocusOnTab: true
                keyNavigationEnabled: false
                model: files.found
                KeyNavigation.tab: crumbs
                KeyNavigation.backtab: searchInput

                Keys.onPressed: event => {
                    switch (event.key) {
                    case Qt.Key_Up:
                        if (currentIndex > 0)
                            currentIndex--
                        else
                            searchInput.forceActiveFocus()
                        break
                    case Qt.Key_Down:
                        currentIndex = Math.min(count - 1, currentIndex + 1)
                        break
                    case Qt.Key_Return:
                    case Qt.Key_Enter:
                    case Qt.Key_Space:
                        if (!event.isAutoRepeat && files.found[currentIndex])
                            files.revealFound(files.found[currentIndex])
                        break
                    case Qt.Key_Right:
                        files.focusFolder()
                        break
                    default:
                        return
                    }
                    event.accepted = true
                }

                delegate: Rectangle {
                    id: hit

                    required property var modelData
                    required property int index

                    objectName: "found-" + modelData.name
                    width: ListView.view.width
                    height: 60
                    radius: 8
                    color: modelData.path === files.selected
                           || (modelData.isFolder && modelData.path === files.currentPath && !files.inTrash
                               && !files.inDeck) ? Theme.accentSoft
                           : hitArea.containsMouse ? Theme.hover : "transparent"
                    border.color: Theme.focus
                    border.width: ListView.isCurrentItem && ListView.view.activeFocus ? 3 : 0

                    Image {
                        x: 8
                        anchors.verticalCenter: parent.verticalCenter
                        source: hit.modelData.isFolder ? "images/folder-closed.svg"
                                                       : Paths.fileIcon(hit.modelData.name)
                        sourceSize: Qt.size(28, 28)
                    }
                    Column {
                        x: 46
                        width: parent.width - x - 8
                        anchors.verticalCenter: parent.verticalCenter

                        Text {
                            width: parent.width
                            elide: Text.ElideMiddle
                            textFormat: Text.PlainText
                            text: hit.modelData.name
                            color: Theme.text
                            font.pixelSize: 17
                            font.bold: true
                        }
                        Text {
                            width: parent.width
                            elide: Text.ElideMiddle
                            textFormat: Text.PlainText
                            text: "In " + hit.modelData.folder
                            color: Theme.muted
                            font.pixelSize: 14
                        }
                    }
                    MouseArea {
                        id: hitArea

                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            searchResults.currentIndex = hit.index
                            searchResults.forceActiveFocus()
                            files.revealFound(hit.modelData)
                        }
                    }
                }
            }
            ScrollHandle {
                id: searchBar

                anchors.top: searchResults.top
                anchors.bottom: searchResults.bottom
                anchors.right: parent.right
                view: searchResults
            }
        }
    }

    // A place to the left: a drive, On Deck or the trash. The sidebar moves the keys
    // between them.
    component Place: Rectangle {
        id: place

        property string label
        property url picture
        // It is what is shown in the middle.
        property bool current: false
        // The keys are in the folders below, at the top of this drive.
        property bool ringed: false
        // A number after the name, such as how many files are on deck.
        property int count: 0
        // Something dragged with the mouse can be dropped on it.
        property bool takesDrops: false

        signal chosen()
        signal droppedOn()

        width: parent ? parent.width : 0
        height: 52
        radius: 8
        color: drop.containsDrag ? Theme.selection : current ? Theme.accentSoft
               : area.containsMouse ? Theme.hover : "transparent"
        border.color: Theme.focus
        border.width: activeFocus || ringed ? 3 : 0

        Keys.onPressed: event => {
            switch (event.key) {
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                if (!event.isAutoRepeat)
                    place.chosen()
                break
            case Qt.Key_Up:
            case Qt.Key_Backtab:
                sidebar.step(place, -1)
                break
            case Qt.Key_Down:
            case Qt.Key_Tab:
                sidebar.step(place, 1)
                break
            case Qt.Key_Right:
                files.focusFolder()
                break
            default:
                return
            }
            event.accepted = true
        }

        DropArea {
            id: drop

            anchors.fill: parent
            enabled: place.takesDrops
            onDropped: place.droppedOn()
        }
        Image {
            x: 10
            anchors.verticalCenter: parent.verticalCenter
            source: place.picture
            sourceSize: Qt.size(32, 32)
        }
        Text {
            x: 54
            width: parent.width - x - (badge.visible ? badge.width + 16 : 8)
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideRight
            textFormat: Text.PlainText
            text: place.label
            color: Theme.text
            font.pixelSize: 19
            font.bold: place.current
        }
        Rectangle {
            id: badge

            objectName: place.objectName + "-count"
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            visible: place.count > 0
            width: Math.max(28, number.implicitWidth + 16)
            height: 28
            radius: 14
            color: place.current ? Theme.panel : Theme.accentSoft

            Text {
                id: number

                anchors.centerIn: parent
                text: place.count
                color: Theme.accent
                font.pixelSize: 15
                font.bold: true
            }
        }
        MouseArea {
            id: area

            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                place.forceActiveFocus()
                place.chosen()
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
        title: files.inTrash ? "Trash" : files.inDeck ? "On Deck" : ""
        icon: files.inDeck ? "images/apps/ondeck.png" : "images/trash.svg"
        visible: files.drive === ""
    }

    FilePreview {
        id: preview

        // In the trash, the thing that is chosen there.
        readonly property var thrown: files.inTrash
                ? files.trashItems[trashList.currentIndex] : undefined
        // On deck, the thing that is chosen there.
        readonly property var decked: files.inDeck ? files.deckFiles[deckList.currentIndex] : undefined

        objectName: "preview"
        enabled: !files.editing
        anchors.top: sidebar.top
        anchors.bottom: sidebar.bottom
        anchors.right: parent.right
        anchors.rightMargin: 12
        width: Math.max(220, Math.min(320, parent.width * 0.26))
        visible: files.drive === ""
        folderModel: folders
        chosen: files.inTrash || files.inDeck ? 0 : files.targets.length
        before: files.inTrash ? trashList : list
        after: topBar.homeButton
        purgeable: thrown !== undefined
        folderName: thrown?.isFolder ? thrown.name : ""
        onPurgeRequested: files.askToPurge(thrown.path)
        onRenameRequested: files.askForNewName(files.targets[0])
        onMoveRequested: files.askWhereToMove(files.targets)
        onRemoveRequested: files.askToDelete(files.targets)
        onLeftRequested: files.focusFolder()
        onEnlargeRequested: pictureSheet.show(path)
        path: !visible ? "" : files.inTrash ? thrown?.path ?? ""
              : files.inDeck ? decked?.path ?? ""
              : files.marked.length === 1 ? files.marked[0] : files.selected
        count: files.inTrash || files.inDeck ? 0 : files.marked.length
        note: !files.foreign || files.inTrash || info.image === true ? ""
              : files.opener ? "Opens in " + files.opener.name + "."
              : "Press “Open with…” to choose an app for it."
    }

    // Above the list: where one is, what can be done with the chosen file, and how
    // the folder is shown.
    Item {
        id: actions

        enabled: !files.editing
        anchors.top: filesCard.top
        anchors.topMargin: 8
        anchors.left: filesCard.left
        anchors.right: filesCard.right
        height: crumbs.height + Math.max(buttons.height, viewChoice.height) + 24
        visible: files.drive === "" && !files.inTrash && !files.inDeck

        // The arrows move along the buttons, Up goes to where one is, and Down to the list.
        Keys.onPressed: event => {
            const here = files.Window.activeFocusItem
            if (here === crumbs && event.key !== Qt.Key_Down)
                return
            if (event.key === Qt.Key_Left)
                here.nextItemInFocusChain(false).forceActiveFocus()
            else if (event.key === Qt.Key_Right)
                here.nextItemInFocusChain(true).forceActiveFocus()
            else if (event.key === Qt.Key_Down)
                list.forceActiveFocus()
            else if (event.key === Qt.Key_Up)
                crumbs.forceActiveFocus()
            else
                return
            event.accepted = true
        }

        Image {
            id: driveIcon

            x: 14
            anchors.verticalCenter: crumbs.verticalCenter
            source: "images/services/harddrive.svg"
            sourceSize: Qt.size(30, 30)
        }
        Breadcrumb {
            id: crumbs

            objectName: "breadcrumb"
            anchors.top: parent.top
            anchors.left: driveIcon.right
            anchors.leftMargin: 6
            anchors.right: parent.right
            anchors.rightMargin: 8
            model: Paths.crumbs(folders.documentsPath, files.currentPath)
            KeyNavigation.tab: openButton
            KeyNavigation.backtab: tree
            onChosen: path => files.show(path)
            onDropped: path => files.moveTo(files.dragged, path)
        }
        Rectangle {
            anchors.top: crumbs.bottom
            anchors.topMargin: 2
            x: 8
            width: parent.width - 16
            height: 2
            color: Theme.line
        }

        Flow {
            id: buttons

            anchors.top: crumbs.bottom
            anchors.topMargin: 14
            x: 8
            width: parent.width - viewChoice.width - 24
            spacing: 8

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
                KeyNavigation.backtab: crumbs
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
                KeyNavigation.tab: markAllButton
                KeyNavigation.backtab: openWithButton
                onClicked: files.toggleDeck()
            }
            BarButton {
                id: markAllButton

                objectName: "markAllButton"
                visible: files.selecting
                text: files.allMarked ? "Select none" : "Select all"
                KeyNavigation.tab: selectButton
                KeyNavigation.backtab: deckButton
                onClicked: files.markAll()
            }
        }

        // Folders as large buttons or as rows, and the order of the files.
        Row {
            id: viewChoice

            anchors.top: buttons.top
            anchors.right: parent.right
            anchors.rightMargin: 8
            spacing: 8

            ToolButton {
                id: selectButton

                objectName: "selectButton"
                anchors.verticalCenter: parent.verticalCenter
                implicitHeight: 48
                implicitWidth: 52
                icon: "images/select.svg"
                tip: files.selecting ? "Done" : "Select several"
                checked: files.selecting
                KeyNavigation.tab: tilesButton
                KeyNavigation.backtab: markAllButton
                onClicked: files.toggleSelecting()
            }
            ToolButton {
                id: tilesButton

                objectName: "tilesButton"
                anchors.verticalCenter: parent.verticalCenter
                implicitHeight: 48
                implicitWidth: 52
                icon: "images/view-tiles.svg"
                tip: "Large folders"
                checked: Prefs.folderTiles
                KeyNavigation.tab: rowsButton
                KeyNavigation.backtab: selectButton
                onClicked: Prefs.folderTiles = true
            }
            ToolButton {
                id: rowsButton

                objectName: "rowsButton"
                anchors.verticalCenter: parent.verticalCenter
                implicitHeight: 48
                implicitWidth: 52
                icon: "images/view-rows.svg"
                tip: "List"
                checked: !Prefs.folderTiles
                KeyNavigation.tab: orderButton
                KeyNavigation.backtab: tilesButton
                onClicked: Prefs.folderTiles = false
            }
            BarButton {
                id: orderButton

                objectName: "orderButton"
                text: (files.orders.find(order => order.key === Prefs.fileOrder) ?? files.orders[0]).short + "  ▾"
                KeyNavigation.tab: list
                KeyNavigation.backtab: rowsButton
                onClicked: orderMenu.visible ? orderMenu.close() : orderMenu.open()

                DropMenu {
                    id: orderMenu

                    objectName: "orderMenu"
                    from: orderButton
                    entries: files.orders.map(order => ({ key: order.key, label: order.label }))
                    onChosen: key => {
                        if (Prefs.fileOrder === key)
                            return
                        // In a new order, from the top.
                        list.reordered = true
                        list.toTop()
                        Prefs.fileOrder = key
                    }
                }
            }
        }
    }

    ListView {
        id: list

        enabled: !files.editing
        objectName: "fileList"
        anchors.top: actions.bottom
        anchors.bottom: filesCard.bottom
        anchors.left: filesCard.left
        anchors.right: listBar.left
        anchors.margins: 8
        anchors.rightMargin: 4
        // In a narrow list the name gets the room of the date, then of the size.
        readonly property bool dates: width >= 420
        readonly property bool sizes: width >= 560
        // The large folder button the keys are on, or -1 for the files.
        property int tileAt: -1
        readonly property var tiles: (headerItem as FolderHeader)?.tiles ?? null
        readonly property int tileCount: Prefs.folderTiles ? folderOnly.count : 0
        // How many folder buttons there are in a row.
        readonly property int perRow: Math.max(1, Math.floor((width + 6) / (tileWidth + 6)))
        readonly property int tileWidth: 132
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true
        visible: files.drive === "" && !files.inTrash && !files.inDeck

        KeyNavigation.tab: preview.renameButton.visible ? preview.renameButton : preview.moveButton
        KeyNavigation.backtab: orderButton

        // The keys to a folder button, which is scrolled into view.
        function focusTile(at) {
            const tile = tiles?.itemAt(at)
            if (!tile)
                return
            tileAt = at
            tile.forceActiveFocus()
        }

        // The keys to the files, at the given row.
        function focusFiles(at) {
            tileAt = -1
            currentIndex = at
            if (currentItem)
                currentItem.forceActiveFocus()
        }

        function reveal(item) {
            const top = item.mapToItem(contentItem, 0, 0).y
            if (top < contentY)
                contentY = top
            else if (top + item.height > contentY + height)
                contentY = top + item.height - height
            else
                return
            keptAtTop = false
        }

        // A folder is shown from its top. The large folders come in after the files and
        // make the part above them taller, so the list stays at its top until it is moved.
        property bool keptAtTop: true
        function toTop() {
            keptAtTop = true
            Qt.callLater(stayAtTop)
        }
        function stayAtTop() {
            if (keptAtTop)
                positionViewAtBeginning()
        }

        // When a file comes or goes, FolderListModel takes away every row and puts them
        // all back, and the list would forget where it was. So it is remembered before
        // (hold) and set again after (restore): the same place, on the same file, or on
        // the one after it when that is the one that went.
        property var held: null
        property bool reordered: false
        function hold() {
            if (held)
                return
            const after = []
            for (let at = Math.max(0, currentIndex); at < listed.count; ++at)
                after.push(listed.get(at, "filePath"))
            held = { offset: contentY - originY, after: after, tile: tileAt, focused: activeFocus }
        }
        function restore() {
            const was = held
            held = null
            // What is gone is not marked any more.
            if (files.marked.some(path => !folders.isFolder(path) && !files.exists(path)))
                files.marked = files.marked.filter(path => folders.isFolder(path) || files.exists(path))
            if (!was)
                return
            (headerItem as FolderHeader)?.settle()
            forceLayout()
            if (count > 0) {
                const places = new Map()
                for (let at = 0; at < listed.count; ++at)
                    places.set(listed.get(at, "filePath"), at)
                // A file that was renamed is the chosen one, under its new name.
                const next = [files.selected].concat(was.after).find(path => places.has(path))
                currentIndex = reordered ? 0 : next !== undefined ? places.get(next) : count - 1
            }
            reordered = false
            if (keptAtTop)
                positionViewAtBeginning()
            else
                contentY = originY + Math.max(0, Math.min(was.offset, contentHeight - height))
            if (!was.focused)
                return
            // The keys were on a large folder, or there are only folders left.
            if (tileCount > 0 && (was.tile >= 0 || count === 0))
                focusTile(Math.max(0, Math.min(was.tile, tileCount - 1)))
            else if (count > 0)
                focusFiles(currentIndex)
        }
        onMovementStarted: keptAtTop = false
        onCountChanged: stayAtTop()

        // With only folders, the keys go to the first of them.
        onActiveFocusChanged: {
            if (activeFocus && count === 0 && tileCount > 0 && tileAt < 0)
                Qt.callLater(focusTile, 0)
        }

        // The arrows among the folder buttons: Up and Down a row, Left from the first
        // in a row to the folders to the left, and Down from the last row to the files.
        function moveAmongTiles(key) {
            const last = tileCount - 1
            switch (key) {
            case Qt.Key_Left:
                if (tileAt % perRow === 0)
                    tree.forceActiveFocus()
                else
                    focusTile(tileAt - 1)
                return true
            case Qt.Key_Right:
                if (tileAt < last)
                    focusTile(tileAt + 1)
                else if (files.targets.length > 0)
                    focusPreview()
                return true
            case Qt.Key_Up:
                if (tileAt >= perRow)
                    focusTile(tileAt - perRow)
                else
                    tilesButton.forceActiveFocus()
                return true
            case Qt.Key_Down:
                if (tileAt + perRow <= last)
                    focusTile(tileAt + perRow)
                else if (Math.floor(tileAt / perRow) < Math.floor(last / perRow))
                    focusTile(last)
                else if (count > 0)
                    focusFiles(0)
                return true
            }
            return false
        }

        // The keys to what can be done with what is chosen.
        function focusPreview() {
            if (preview.renameButton.visible)
                preview.renameButton.forceActiveFocus()
            else
                preview.moveButton.forceActiveFocus()
        }

        // With Shift the arrows mark as they go.
        function extend(by) {
            const row = currentItem as FileRow
            if (!row)
                return
            if (files.markedFrom === "")
                files.markedFrom = row.filePath
            keptAtTop = false
            currentIndex = Math.max(0, Math.min(count - 1, currentIndex + by))
            files.markTo((currentItem as FileRow).filePath)
        }

        // Opens a folder. A file is chosen, and the keyboard goes to what can be
        // done with it.
        function activate() {
            const row = currentItem as FileRow
            if (!row)
                return
            if (files.selecting) {
                files.mark(row.filePath)
            } else if (row.fileIsDir) {
                files.openFolder(row.filePath)
            } else {
                files.choose(row.filePath)
                if (openButton.visible)
                    openButton.forceActiveFocus()
                else
                    openWithButton.forceActiveFocus()
            }
        }

        // The arrows choose as they go. Up from the first file goes to the folders.
        function step(by) {
            if (by < 0 && currentIndex === 0 && tileCount > 0) {
                focusTile(Math.floor((tileCount - 1) / perRow) * perRow)
                return
            }
            keptAtTop = false
            currentIndex = Math.max(0, Math.min(count - 1, currentIndex + by))
            const row = currentItem as FileRow
            if (row && !files.selecting)
                files.choose(row.fileIsDir ? "" : row.filePath)
        }

        // A tap beside the files chooses none.
        TapHandler {
            onTapped: eventPoint => {
                // The point's own position may be told in the row it was on.
                const at = list.contentItem.mapFromItem(null, eventPoint.scenePosition)
                if (list.indexAt(at.x, at.y) < 0 && !list.headerItem?.contains(
                            list.headerItem.mapFromItem(null, eventPoint.scenePosition))) {
                    if (!files.selecting)
                        files.choose("")
                    list.forceActiveFocus()
                }
            }
        }

        Keys.onPressed: event => {
            if (event.key === Qt.Key_A && (event.modifiers & Qt.ControlModifier)) {
                if (!files.allMarked)
                    files.markAll()
                event.accepted = true
                return
            }
            const tile = tileAt >= 0 ? tiles?.itemAt(tileAt) as FolderTile : null
            if (tile) {
                if (moveAmongTiles(event.key)) {
                    event.accepted = true
                    return
                }
                switch (event.key) {
                case Qt.Key_Return:
                case Qt.Key_Enter:
                    if (!event.isAutoRepeat)
                        tile.activate()
                    break
                case Qt.Key_Space:
                case Qt.Key_Menu:
                    if (event.isAutoRepeat)
                        break
                    if (files.selecting && event.key === Qt.Key_Space)
                        files.mark(tile.filePath)
                    else
                        files.openRowMenu(tile.filePath, tile, false)
                    break
                case Qt.Key_F2:
                    files.askForNewName(tile.filePath)
                    break
                case Qt.Key_Delete:
                    files.askToDelete(files.marked.length > 0 ? files.marked : [tile.filePath])
                    break
                case Qt.Key_Backspace:
                    files.show(folders.parentOf(files.currentPath))
                    break
                default:
                    return
                }
                event.accepted = true
                return
            }
            if (count === 0 && tileCount > 0
                    && [Qt.Key_Up, Qt.Key_Down, Qt.Key_Left, Qt.Key_Right].includes(event.key)) {
                focusTile(0)
                event.accepted = true
                return
            }
            switch (event.key) {
            case Qt.Key_Up:
            case Qt.Key_Down: {
                const by = event.key === Qt.Key_Up ? -1 : 1
                if (event.modifiers & Qt.ShiftModifier)
                    extend(by)
                else
                    step(by)
                break
            }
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
                if (files.targets.length > 0)
                    focusPreview()
                break
            case Qt.Key_Space:
            case Qt.Key_Menu:
                if (currentItem && !event.isAutoRepeat) {
                    const row = currentItem as FileRow
                    if (row.fileIsDir && (!files.selecting || event.key === Qt.Key_Menu))
                        files.openRowMenu(row.filePath, row, false)
                    else if (event.key === Qt.Key_Space)
                        files.mark(row.filePath)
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
            id: listed

            // Another program may have changed what the preview shows.
            onDataChanged: preview.reload()
            onRowsRemoved: preview.reload()
            onRowsAboutToBeRemoved: list.hold()
            // In a new order the rows are put back without the number changing.
            onRowsInserted: {
                preview.reload()
                Qt.callLater(list.restore)
            }
            onRowCountChanged: list.restore()

            folder: folders.urlOf(files.currentPath)
            // The folders are large buttons above the files, or rows first among them.
            showDirs: !Prefs.folderTiles
            showDirsFirst: true
            showHidden: false
            showDotAndDotDot: false
            sortField: files.sortField
            sortReversed: files.sortReversed
            sortCaseSensitive: false
        }

        header: FolderHeader {}
        delegate: FileRow {}
    }
    ScrollHandle {
        id: listBar

        anchors.top: list.top
        anchors.bottom: list.bottom
        anchors.right: filesCard.right
        anchors.rightMargin: 6
        view: list
        onMoved: list.keptAtTop = false
    }

    // Above the files: their folders as large buttons, and the headings.
    component FolderHeader: Column {
        id: folderHeader

        property alias tiles: tileRepeater

        // Takes its height at once, and not at the next picture.
        function settle() {
            tileFlow.forceLayout()
            folderHeader.forceLayout()
        }

        width: ListView.view ? ListView.view.width : 0
        spacing: 4
        onHeightChanged: Qt.callLater(list.stayAtTop)

        Text {
            visible: tileFlow.visible
            height: 34
            leftPadding: 8
            verticalAlignment: Text.AlignVCenter
            text: "Folders"
            color: Theme.text
            font.pixelSize: 18
            font.bold: true
        }
        Flow {
            id: tileFlow

            objectName: "folderTiles"
            width: parent.width
            visible: list.tileCount > 0
            spacing: 6

            Repeater {
                id: tileRepeater

                model: Prefs.folderTiles ? folderOnly : null
                delegate: FolderTile {}
            }
        }
        Item {
            width: parent.width
            height: tileFlow.visible ? 10 : 0
        }
        // The headings of the files' columns.
        Item {
            objectName: "columns"
            width: parent.width
            height: 34
            visible: list.count > 0

            Text {
                x: 8
                anchors.verticalCenter: parent.verticalCenter
                text: Prefs.folderTiles ? "Files" : "Name"
                color: Prefs.folderTiles ? Theme.text : Theme.muted
                font.pixelSize: Prefs.folderTiles ? 18 : 14
                font.bold: Prefs.folderTiles
            }
            Text {
                objectName: "sizeHeading"
                visible: list.sizes
                anchors.right: parent.right
                anchors.rightMargin: list.dates ? 142 : 16
                anchors.verticalCenter: parent.verticalCenter
                width: 80
                horizontalAlignment: Text.AlignRight
                text: "Size"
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
    }

    // A folder above the files, as a large button, with a picture on it when its name
    // tells what is in it (folderwords.js).
    component FolderTile: Rectangle {
        id: tile

        required property int index
        required property string fileName
        required property string filePath
        readonly property string emblem: FolderWords.emblemOf(fileName)
        readonly property bool marked: files.marked.includes(filePath)

        function activate() {
            if (files.selecting)
                files.mark(filePath)
            else
                files.openFolder(filePath)
        }

        objectName: "folder-" + fileName
        width: list.tileWidth
        height: 128
        radius: 12
        color: tileDrop.containsDrag || marked ? Theme.selection : tileArea.containsMouse ? Theme.hover : "transparent"
        border.color: Theme.focus
        border.width: activeFocus ? 3 : 0
        onActiveFocusChanged: {
            if (activeFocus) {
                list.tileAt = index
                list.reveal(tile)
            }
        }

        Image {
            id: tileFolder

            anchors.horizontalCenter: parent.horizontalCenter
            y: 4
            source: "images/folder-closed.svg"
            sourceSize: Qt.size(84, 84)
        }
        Image {
            objectName: "emblem-" + tile.fileName
            anchors.horizontalCenter: tileFolder.horizontalCenter
            y: tileFolder.y + 36
            visible: tile.emblem !== ""
            source: visible ? "images/emblems/" + tile.emblem + ".svg" : ""
            sourceSize: Qt.size(32, 32)
        }
        Image {
            objectName: "onDeck-" + tile.fileName
            anchors.right: parent.right
            anchors.rightMargin: 10
            y: 8
            visible: Deck.has(tile.filePath)
            source: "images/apps/ondeck.png"
            sourceSize: Qt.size(26, 26)
        }
        Text {
            anchors.top: tileFolder.bottom
            x: 4
            width: parent.width - 8
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            maximumLineCount: 2
            elide: Text.ElideRight
            textFormat: Text.PlainText
            text: tile.fileName
            color: Theme.text
            font.pixelSize: 16
        }
        // Under the pointer, and on every folder while several are chosen.
        Check {
            objectName: "check-" + tile.fileName
            x: 8
            y: 8
            visible: files.selecting || tileArea.containsMouse
            on: tile.marked
        }
        DropArea {
            id: tileDrop

            anchors.fill: parent
            enabled: !files.dragged.includes(tile.filePath)
            onDropped: files.moveTo(files.dragged, tile.filePath)
        }
        MouseArea {
            id: tileArea

            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onClicked: mouse => {
                if (mouse.button === Qt.RightButton) {
                    tile.forceActiveFocus()
                    files.openRowMenu(tile.filePath, tile, false)
                } else if (mouse.modifiers & Qt.ShiftModifier) {
                    tile.forceActiveFocus()
                    files.markTo(tile.filePath)
                } else if (mouse.modifiers & Qt.ControlModifier) {
                    tile.forceActiveFocus()
                    files.markMore(tile.filePath)
                } else if (files.selecting || (mouse.x < 44 && mouse.y < 44)) {
                    tile.forceActiveFocus()
                    files.mark(tile.filePath)
                } else {
                    list.forceActiveFocus()
                    files.openFolder(tile.filePath)
                }
            }
            // Held, as with a finger: the menu of the folder.
            onPressAndHold: {
                tile.forceActiveFocus()
                files.openRowMenu(tile.filePath, tile, false)
            }
        }
        // Dragging with a mouse, onto another folder.
        DragHandler {
            target: null
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onActiveChanged: {
                if (active) {
                    files.dragged = tile.marked ? files.marked : [tile.filePath]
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
    }

    // The circle that marks a file or a folder, to handle together with others.
    component Check: Rectangle {
        id: check

        property bool on: false

        width: 24
        height: 24
        radius: 12
        color: on ? Theme.accent : Theme.panel
        border.color: on ? Theme.accent : Theme.muted
        border.width: 2

        Text {
            anchors.centerIn: parent
            visible: check.on
            text: "✓"
            color: Theme.onDark
            font.pixelSize: 15
            font.bold: true
        }
    }

    component FileRow: Rectangle {
        id: fileRow

        required property int index
        required property string fileName
        required property string filePath
        required property bool fileIsDir
        required property real fileSize

        readonly property bool current: ListView.isCurrentItem
        readonly property bool marked: files.marked.includes(filePath)
        // Where the marks after the name begin, from the right: after the date and the size.
        readonly property real marks: 16 + (list.dates ? 126 : 0) + (list.sizes ? 96 : 0)

        objectName: "row-" + fileName
        width: ListView.view.width
        height: 48
        radius: 8
        color: rowDrop.containsDrag ? Theme.selection : marked ? Theme.selection
               : filePath === files.selected ? Theme.accentSoft
               : fileRow.activeFocus ? Theme.hover : "transparent"
        border.color: Theme.focus
        border.width: fileRow.activeFocus ? 3 : 0
        onActiveFocusChanged: {
            if (activeFocus)
                list.tileAt = -1
        }

        // A press on it, or near it, marks the file (the tap below).
        Check {
            objectName: "check-" + fileRow.fileName
            x: 10
            anchors.verticalCenter: parent.verticalCenter
            on: fileRow.marked
        }
        Image {
            id: rowPicture

            x: 46
            anchors.verticalCenter: parent.verticalCenter
            source: fileRow.fileIsDir ? "images/folder-closed.svg" : Paths.fileIcon(fileRow.fileName)
            sourceSize: Qt.size(32, 32)
        }
        // A folder's picture, small, as on the large buttons.
        Image {
            readonly property string emblem: fileRow.fileIsDir ? FolderWords.emblemOf(fileRow.fileName) : ""

            anchors.horizontalCenter: rowPicture.horizontalCenter
            y: rowPicture.y + 13
            visible: emblem !== ""
            source: visible ? "images/emblems/" + emblem + ".svg" : ""
            sourceSize: Qt.size(15, 15)
        }
        Text {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 90
            anchors.rightMargin: fileRow.marks + 34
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
            onTapped: {
                fileRow.ListView.view.currentIndex = fileRow.index
                fileRow.ListView.view.forceActiveFocus()
                files.markMore(fileRow.filePath)
            }
        }
        // With Shift held, all from the one before to this one.
        TapHandler {
            acceptedModifiers: Qt.ShiftModifier
            onTapped: {
                fileRow.ListView.view.currentIndex = fileRow.index
                fileRow.ListView.view.forceActiveFocus()
                files.markTo(fileRow.filePath)
            }
        }
        TapHandler {
            acceptedModifiers: Qt.NoModifier
            onTapped: eventPoint => {
                const onCheck = fileRow.mapFromItem(null, eventPoint.scenePosition).x < 42
                fileRow.ListView.view.currentIndex = fileRow.index
                fileRow.ListView.view.forceActiveFocus()
                if (files.selecting || onCheck)
                    files.mark(fileRow.filePath)
                else if (fileRow.fileIsDir)
                    files.openFolder(fileRow.filePath)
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
            objectName: "size-" + fileRow.fileName
            visible: list.sizes
            anchors.right: parent.right
            anchors.rightMargin: list.dates ? 142 : 16
            anchors.verticalCenter: parent.verticalCenter
            width: 80
            horizontalAlignment: Text.AlignRight
            text: fileRow.fileIsDir ? "" : Paths.sizeText(fileRow.fileSize)
            color: Theme.muted
            font.pixelSize: 15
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
        Image {
            objectName: "onDeck-" + fileRow.fileName
            anchors.right: parent.right
            anchors.rightMargin: fileRow.marks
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
                KeyNavigation.tab: emptyButton
                KeyNavigation.backtab: tree
                KeyNavigation.right: emptyButton
                KeyNavigation.down: trashList
                onClicked: files.restoreCurrent()
            }
            BarButton {
                id: emptyButton

                objectName: "emptyButton"
                danger: true
                text: "Empty"
                enabled: files.trashItems.length > 0
                KeyNavigation.tab: trashList
                KeyNavigation.backtab: restoreButton
                KeyNavigation.left: restoreButton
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

            KeyNavigation.tab: preview.purgeButton
            KeyNavigation.backtab: emptyButton
            Keys.onPressed: event => {
                if (event.key === Qt.Key_Left || event.key === Qt.Key_Backspace) {
                    tree.forceActiveFocus()
                } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    if (count > 0)
                        restoreButton.forceActiveFocus()
                } else if (event.key === Qt.Key_Right) {
                    if (count > 0)
                        preview.purgeButton.forceActiveFocus()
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

    // What is on deck from Diggy: the files and folders to work with.
    Item {
        id: deckView

        enabled: !files.editing
        anchors.top: filesCard.top
        anchors.topMargin: 60
        anchors.bottom: filesCard.bottom
        anchors.left: filesCard.left
        anchors.right: filesCard.right
        visible: files.drive === "" && files.inDeck

        Flow {
            id: deckButtons

            x: 8
            y: 8
            width: parent.width - 16
            spacing: 8

            BarButton {
                id: deckOpen

                objectName: "deckOpen"
                text: "Open"
                primary: true
                enabled: deckList.count > 0
                KeyNavigation.tab: deckOff
                KeyNavigation.backtab: tree
                KeyNavigation.right: deckOff
                KeyNavigation.down: deckList
                onClicked: files.openDeckItem(deckList.currentIndex)
            }
            BarButton {
                id: deckOff

                objectName: "deckOff"
                text: "Take off deck"
                enabled: deckList.count > 0
                KeyNavigation.tab: deckList
                KeyNavigation.backtab: deckOpen
                KeyNavigation.left: deckOpen
                KeyNavigation.down: deckList
                onClicked: files.takeOffDeck(deckList.currentIndex)
            }
        }

        ListView {
            id: deckList

            objectName: "deckList"
            anchors.top: deckButtons.bottom
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: deckBar.left
            anchors.margins: 8
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            activeFocusOnTab: true
            model: files.deckFiles

            KeyNavigation.tab: preview.renameButton
            KeyNavigation.backtab: deckOff
            Keys.onPressed: event => {
                if (event.key === Qt.Key_Left || event.key === Qt.Key_Backspace) {
                    tree.forceActiveFocus()
                } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    if (!event.isAutoRepeat)
                        files.openDeckItem(currentIndex)
                } else if (event.key === Qt.Key_Delete) {
                    files.takeOffDeck(currentIndex)
                } else if (event.key === Qt.Key_Up && currentIndex === 0) {
                    deckOpen.forceActiveFocus()
                } else {
                    return
                }
                event.accepted = true
            }

            delegate: Rectangle {
                id: decked

                required property var modelData
                required property int index

                objectName: "decked-" + Deck.titleOf(modelData)
                width: ListView.view.width
                height: 60
                radius: 8
                color: ListView.isCurrentItem ? Theme.accentSoft : deckArea.containsMouse ? Theme.hover : "transparent"
                border.color: Theme.focus
                border.width: ListView.isCurrentItem && ListView.view.activeFocus ? 3 : 0

                Image {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    source: decked.modelData.folder ? "images/folder-closed.svg"
                                                    : Paths.fileIcon(decked.modelData.path)
                    sourceSize: Qt.size(32, 32)
                }
                Column {
                    x: 54
                    width: parent.width - x - 12
                    anchors.verticalCenter: parent.verticalCenter

                    Text {
                        width: parent.width
                        elide: Text.ElideMiddle
                        textFormat: Text.PlainText
                        text: Deck.titleOf(decked.modelData)
                        color: Theme.text
                        font.pixelSize: 18
                    }
                    Text {
                        width: parent.width
                        elide: Text.ElideMiddle
                        textFormat: Text.PlainText
                        text: "In " + files.whereText(decked.modelData.path)
                        color: Theme.muted
                        font.pixelSize: 14
                    }
                }
                MouseArea {
                    id: deckArea

                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        decked.ListView.view.currentIndex = decked.index
                        decked.ListView.view.forceActiveFocus()
                    }
                    onDoubleClicked: files.openDeckItem(decked.index)
                }
            }
        }
        ScrollHandle {
            id: deckBar

            anchors.top: deckList.top
            anchors.bottom: deckList.bottom
            anchors.right: parent.right
            anchors.rightMargin: 6
            view: deckList
        }

        Text {
            anchors.centerIn: deckList
            width: deckList.width - 32
            visible: deckList.count === 0
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: "Nothing from here is on deck. Choose a file and press On Deck."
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
        visible: list.visible && list.count === 0 && list.tileCount === 0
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
        anchors.left: sidebar.right
        anchors.right: parent.right
        visible: files.drive !== "" && !files.webDrive
        service: visible ? files.drive : ""
        drive: visible ? Cloud.drive(files.drive) : null
        name: files.shownDrive?.name ?? ""
        icon: files.shownDrive?.icon ?? ""
        treeHost: cloudTreeHost
        treeAbove: deckPlace
        onCreateRequested: button => files.openMenu(button)
        onEditRequested: (cloud, path) => files.editCloudFile(cloud, path)
        onWebChosen: Prefs[files.drive + "Web"] = true
    }

    // A cloud drive shown as its own web page.
    Item {
        anchors.top: topBar.bottom
        anchors.topMargin: 12
        anchors.bottom: parent.bottom
        anchors.left: sidebar.right
        anchors.leftMargin: 12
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
            duration: Theme.ms(150)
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
            height: (rowMenu.fromTree ? 4 : 5) * 56 + 8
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
                    KeyNavigation.backtab: rowMenu.fromTree ? menuDeck : menuSelect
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
                    KeyNavigation.tab: rowMenu.fromTree ? menuRename : menuSelect
                    KeyNavigation.down: rowMenu.fromTree ? null : menuSelect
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
                // Marks it, to choose more in the same folder.
                BarButton {
                    id: menuSelect

                    objectName: "menuSelect"
                    width: 184
                    visible: !rowMenu.fromTree
                    text: files.marked.includes(rowMenu.path) ? "Unselect" : "Select"
                    KeyNavigation.tab: menuRename
                    KeyNavigation.backtab: menuDeck
                    KeyNavigation.up: menuDeck
                    onClicked: {
                        rowMenu.close()
                        files.mark(rowMenu.path)
                    }
                }
            }
        }
    }

    // A picture from the preview, large, over Diggy. The arrows go to the pictures
    // before and after it in the folder.
    Sheet {
        id: pictureSheet

        property string path
        // The pictures in the folder, in the order of the list.
        readonly property var pictures: {
            const all = []
            for (let at = 0; at < listed.count; ++at) {
                const file = listed.get(at, "filePath")
                if (/\.(png|jpe?g|gif|bmp|webp)$/i.test(file))
                    all.push(file)
            }
            return visible ? all : []
        }
        readonly property int place: pictures.indexOf(path)

        function show(file) {
            path = file
            visible = true
            pictureClose.forceActiveFocus()
        }

        function go(by) {
            const next = pictures[place + by]
            if (!next)
                return
            path = next
            if (!files.inTrash && !files.inDeck)
                files.choose(next)
        }

        objectName: "pictureWindow"
        title: files.fileName(path)
        panelWidth: files.width - 64
        panelHeight: files.height - 64
        onDismissed: {
            visible = false
            path = ""
            if (preview.enlargeButton.visible)
                preview.enlargeButton.forceActiveFocus()
            else
                files.focusFolder()
        }

        Keys.onLeftPressed: go(-1)
        Keys.onRightPressed: go(1)

        Image {
            id: enlarged

            objectName: "enlargedPicture"
            anchors.fill: parent
            anchors.bottomMargin: 64
            source: pictureSheet.visible && pictureSheet.path !== "" ? folders.urlOf(pictureSheet.path) : ""
            // As large as the window, and not larger, so that a large photograph
            // does not take the memory of its full size.
            sourceSize: Qt.size(Math.max(1, Math.round(width)), Math.max(1, Math.round(height)))
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            autoTransform: true
            cache: false
        }
        Text {
            anchors.centerIn: enlarged
            visible: enlarged.status === Image.Loading || enlarged.status === Image.Error
            text: enlarged.status === Image.Error ? "The picture could not be shown." : "Opening…"
            color: Theme.muted
            font.pixelSize: 18
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: picturePrevious

                objectName: "picturePrevious"
                enabled: pictureSheet.place > 0
                text: "‹  Previous"
                KeyNavigation.tab: pictureClose
                KeyNavigation.backtab: pictureNext
                onClicked: pictureSheet.go(-1)
            }
            BarButton {
                id: pictureClose

                objectName: "pictureClose"
                text: "Close"
                KeyNavigation.tab: pictureNext
                KeyNavigation.backtab: picturePrevious
                onClicked: pictureSheet.dismissed()
            }
            BarButton {
                id: pictureNext

                objectName: "pictureNext"
                enabled: pictureSheet.place >= 0 && pictureSheet.place < pictureSheet.pictures.length - 1
                text: "Next  ›"
                KeyNavigation.tab: picturePrevious
                KeyNavigation.backtab: pictureClose
                onClicked: pictureSheet.go(1)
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
                    onAskWanted: (key, question) => files.askWanted(key, question)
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

    // Take a tour, under the ?: where files are, making new ones, what can be done with
    // one, the trash and the cloud drives.
    Tour {
        id: tour

        objectName: "filesTour"
        steps: [
            { target: null, title: "Files and folders", pictures: ["images/apps/folders.png"],
              text: "Everything you keep on this computer, and in your cloud drives." },
            { target: sidebar, title: "Places",
              text: "The computer, your cloud drives and On Deck are at the top, and your folders "
                    + "below them. Choose one to see what is in it." },
            { target: createButton, title: "Create",
              text: "Makes a new folder, or a document in Inks or Cells, in the folder you are in." },
            { target: filesCard, title: "What is in the folder",
              text: "Choose a file to see it, and to rename, move or remove it. Tick the circles "
                    + "to move or remove several at once." },
            { target: viewChoice, title: "Show and sort",
              text: "Large folders or a list, and the order: by name, date or size." },
            { target: trashPlace, title: "Trash",
              text: "What you remove goes here. Put back returns it, and Empty removes it for good." },
            { target: driveSettings, title: "Search and cloud drives",
              pictures: ["images/services/onedrive.svg", "images/services/googledrive.png",
                         "images/services/dropbox.png"],
              text: "Under the gear. Search finds files by name. Add account… adds a cloud drive, "
                    + "step by step." },
            { target: topBar.helpButton, title: "Help",
              text: "Take this tour again from here whenever you like." }
        ]
    }

    // About Files and folders, from the ?.
    AboutSheet {
        id: aboutSheet

        app: "Files and folders"
        picture: "images/background-misty.jpg"
        text: "Your files and folders, on this computer and in your cloud drives. Open, sort, move "
              + "and rename them, and put back what you have removed."
    }

    // As it is started, until it is turned off.
    Welcome {
        id: welcome

        objectName: "filesWelcome"
        picture: "images/background-misty.jpg"
        title: "Files and folders"
        tagline: "Find  ·  Open  ·  Sort"
        icon: "images/welcome/folders-icon.png"
        app: "files"
        onTourWanted: tour.begin(tree)
        onDismissed: tree.forceActiveFocus()
    }
}
