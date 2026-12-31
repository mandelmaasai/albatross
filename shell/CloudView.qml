pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import "paths.js" as Paths

// A cloud drive in Diggy. It works as the hard drive does: a folder opens at
// once, and a file that is chosen shows what can be done with it.
FocusScope {
    id: view

    // The CloudDrive shown, or null, and its name.
    property var drive: null
    property string service
    property string name
    // The service's own picture, under images/services.
    property string icon
    // The folders in the tree whose own folders are folded away.
    property var folded: []
    readonly property var folderRows: (drive?.folderTree ?? []).filter(
            row => !row.trail.slice(0, -1).some(step => folded.includes(step.id)))
    // The id of the folder shown; empty at the top.
    readonly property string currentFolder: drive && drive.trail.length > 0
            ? drive.trail[drive.trail.length - 1].id : ""
    // The entry chosen, and one to be chosen when it has arrived.
    property var selected: null
    property string wanted

    readonly property bool ready: drive !== null && drive.state === "ready"
    readonly property bool openable: selected !== null && !selected.folder
            && (Paths.documentEnding(selected.fileName) !== "" || Paths.isSpreadsheet(selected.fileName))

    // A fetched file is to be opened.
    signal editRequested(var drive, string path)
    signal webChosen()
    // "+ Create" was pressed; the menu is Diggy's.
    signal createRequested(var button)

    // Where the folders are shown, as in Diggy's column to the left with the drives;
    // without it they are on a card of their own here, with Create. What the keys go
    // to above them.
    property Item treeHost: null
    property Item treeAbove: null
    readonly property Item treeItem: tree
    // The top of the drive is shown, and the folders have the keys.
    readonly property bool atTop: currentFolder === ""
    readonly property bool treeFocused: tree.activeFocus

    // The keys to the folders, from above.
    function enterTree() {
        if (ready)
            tree.forceActiveFocus()
        else
            signIn.enter()
    }

    function enter() {
        if (ready)
            list.forceActiveFocus()
        else
            signIn.enter()
    }

    function choose(entry) {
        selected = entry
    }

    function activate(entry) {
        if (entry.folder) {
            selected = null
            drive.openFolder(entry.id, entry.name)
            list.forceActiveFocus()
        } else {
            choose(entry)
            if (openable)
                openButton.forceActiveFocus()
            else
                copyButton.forceActiveFocus()
        }
    }

    function newFolder() {
        nameSheet.ask(null)
    }

    function openRow(row) {
        selected = null
        folded = folded.filter(id => id !== row.id)
        drive.showTrail(row.trail)
    }

    function openTop() {
        selected = null
        drive.goTo(0)
    }

    function fold(id) {
        folded = folded.concat([id])
    }

    function unfold(id) {
        folded = folded.filter(other => other !== id)
    }

    // Those above the folder shown are unfolded, so that it is seen.
    onCurrentFolderChanged: {
        const above = (drive?.trail ?? []).slice(0, -1).map(step => step.id)
        folded = folded.filter(id => !above.includes(id))
    }

    // What was chosen in On Deck.
    function show(item) {
        wanted = item.ref
        if (drive !== null && drive.state === "ready")
            drive.showTrail(item.trail ?? [])
    }

    function deckItem(entry) {
        return { kind: "cloud", service: view.service, ref: entry.id, title: entry.name,
                 folder: entry.folder, trail: view.drive.trail }
    }

    onDriveChanged: {
        selected = null
        folded = []
        if (drive !== null && drive.state === "ready")
            drive.refresh()
    }

    Keys.onEscapePressed: event => {
        if (selected !== null) {
            selected = null
            list.forceActiveFocus()
        }
        event.accepted = false
    }

    Connections {
        target: view.drive
        ignoreUnknownSignals: true

        function onDownloaded(path) {
            // Not if something else has come into view while it was on its way.
            if (view.visible)
                view.editRequested(view.drive, path)
        }

        function onEntriesChanged() {
            const entries = view.drive.entries
            const id = view.wanted !== "" ? view.wanted : view.selected?.id
            const at = entries.findIndex(entry => entry.id === id)
            view.selected = at >= 0 ? entries[at] : null
            if (at >= 0) {
                view.wanted = ""
                list.currentIndex = at
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: view.ready ? Theme.page : Theme.panel
    }

    SignIn {
        id: signIn

        anchors.fill: parent
        visible: !view.ready
        focus: visible
        heading: "Sign in to " + view.name
        explanation: view.service === "onedrive"
                ? "Microsoft only lets in apps that are registered. Register one as described in "
                  + "docs/accounts.md and type its Application (client) ID. The password is then "
                  + "typed on Microsoft's own page."
                : view.service === "googledrive"
                ? "Google only lets in apps that are registered. Register one as described in "
                  + "docs/accounts.md and type its client ID and secret. The password is then typed "
                  + "on Google's own page."
                : "Dropbox only lets in apps that are registered. Register one as described in "
                  + "docs/accounts.md and type its app key. The password is then typed on Dropbox's "
                  + "own page."
        registered: view.drive?.registered ?? false
        startWithOwn: (view.drive?.clientId ?? "") !== ""
        registeredExplanation: "You sign in on " + (view.service === "onedrive" ? "Microsoft's"
                                : view.service === "googledrive" ? "Google's" : "Dropbox's")
                               + " own page, in the browser. Albatross never sees the password."
        fields: {
            const id = view.drive?.clientId ?? ""
            if (view.service === "googledrive")
                return [{ key: "client", label: "Client ID", value: id },
                        { key: "secret", label: "Client secret", secret: true }]
            return [{ key: "client", value: id,
                      label: view.service === "dropbox" ? "App key" : "Application (client) ID" }]
        }
        waiting: view.drive?.state === "waiting"
        signInPage: view.drive?.signInPage ?? ""
        notice: view.drive?.message ?? ""
        onSubmitted: values => view.drive.signIn(values.client ?? "", values.secret ?? "")
        onCancelled: view.drive.cancelSignIn()
        onWebChosen: view.webChosen()
    }

    // The folders, to the left as on the computer.
    Pane {
        id: sidebar

        visible: view.ready && view.treeHost === null
        x: 12
        y: 12
        width: Math.min(280, parent.width * 0.24)
        height: parent.height - 24
        // What Create and the line under it take, above the folders.
        readonly property int createBand: 74

        CreateButton {
            id: createButton

            objectName: "cloudCreate"
            x: 8
            y: 4
            width: parent.width - 16
            text: "Create"
            KeyNavigation.tab: tree
            Keys.onDownPressed: tree.forceActiveFocus()
            Keys.onRightPressed: list.forceActiveFocus()
            onClicked: view.createRequested(createButton)
        }
        Rectangle {
            objectName: "cloudDivider"
            x: 4
            y: 64
            width: parent.width - 8
            height: 2
            color: Theme.edge
        }
        Rectangle {
            id: topRow

            objectName: "cloudTop"
            x: 4
            y: sidebar.createBand
            width: parent.width - 8
            height: 56
            radius: 8
            color: view.currentFolder === "" ? Theme.accentSoft : "transparent"
            border.color: Theme.focus
            border.width: view.currentFolder === "" && tree.activeFocus ? 3 : 0

            Image {
                x: 8
                anchors.verticalCenter: parent.verticalCenter
                source: view.icon === "" ? "" : "images/services/" + view.icon
                sourceSize: Qt.size(36, 36)
            }
            Text {
                x: 56
                width: parent.width - x - 8
                anchors.verticalCenter: parent.verticalCenter
                elide: Text.ElideRight
                text: view.name
                color: Theme.text
                font.pixelSize: 22
                font.bold: true
            }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    tree.forceActiveFocus()
                    view.openTop()
                }
            }
        }
        ListView {
            id: tree

            objectName: "cloudTree"
            parent: view.treeHost ?? sidebar.inside
            visible: view.ready
            anchors.fill: parent
            anchors.topMargin: view.treeHost ? 0 : Theme.barHeight + sidebar.createBand
            anchors.leftMargin: view.treeHost ? 0 : 4
            anchors.rightMargin: view.treeHost ? 0 : 4
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            activeFocusOnTab: true
            keyNavigationEnabled: false
            model: view.folderRows
            currentIndex: view.folderRows.findIndex(row => row.id === view.currentFolder)
            KeyNavigation.backtab: view.treeAbove ?? createButton

            // Up and down open the folder above or below, as on the computer.
            Keys.onPressed: event => {
                const rows = view.folderRows
                const at = rows.findIndex(row => row.id === view.currentFolder)
                const row = at >= 0 ? rows[at] : null
                switch (event.key) {
                case Qt.Key_Up:
                    if (at > 0)
                        view.openRow(rows[at - 1])
                    else if (at === 0)
                        view.openTop()
                    else
                        (view.treeAbove ?? createButton).forceActiveFocus()
                    break
                case Qt.Key_Down:
                    if (at + 1 < rows.length)
                        view.openRow(rows[at + 1])
                    break
                case Qt.Key_Right:
                    if (row && view.folded.includes(row.id))
                        view.unfold(row.id)
                    else
                        list.forceActiveFocus()
                    break
                case Qt.Key_Left:
                    if (row && row.listed && row.hasChildren && !view.folded.includes(row.id))
                        view.fold(row.id)
                    else if (view.currentFolder !== "")
                        view.drive.goTo(view.drive.trail.length - 1)
                    break
                case Qt.Key_Backspace:
                    if (view.currentFolder !== "")
                        view.drive.goTo(view.drive.trail.length - 1)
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

                required property var modelData

                readonly property bool current: modelData.id === view.currentFolder
                readonly property bool expanded: modelData.listed
                                                 && !view.folded.includes(modelData.id)
                readonly property bool onTheWay: (view.drive?.trail ?? []).some(
                        step => step.id === modelData.id)

                objectName: "cloudTree-" + modelData.name
                width: ListView.view.width
                height: 44
                radius: 8
                color: current ? Theme.accentSoft : "transparent"
                border.color: Theme.focus
                border.width: current && tree.activeFocus ? 3 : 0

                // A line from the folder above, so that one sees what lies in what.
                Rectangle {
                    visible: node.modelData.depth > 0
                    x: (node.modelData.depth - 1) * 18 + 22
                    width: 2
                    height: parent.height
                    color: Theme.line
                }
                Image {
                    x: 44 + node.modelData.depth * 18
                    anchors.verticalCenter: parent.verticalCenter
                    source: node.expanded || node.onTheWay ? "images/folder-open.svg"
                                                           : "images/folder-closed.svg"
                    sourceSize: Qt.size(28, 28)
                }
                Text {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: 80 + node.modelData.depth * 18
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    text: node.modelData.name
                    textFormat: Text.PlainText
                    color: node.current ? Theme.accent : Theme.text
                    font.pixelSize: 17
                    font.bold: node.current || node.onTheWay
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        tree.forceActiveFocus()
                        view.openRow(node.modelData)
                    }
                }
                // Unfolds and folds. Large enough to hit with a finger.
                Item {
                    objectName: "cloudFold-" + node.modelData.name
                    x: node.modelData.depth * 18
                    width: 44
                    height: 44
                    visible: node.modelData.hasChildren

                    Text {
                        anchors.centerIn: parent
                        text: node.expanded ? "▾" : "▸"
                        color: Theme.label
                        font.pixelSize: 18
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (node.expanded)
                                view.fold(node.modelData.id)
                            else if (node.modelData.listed)
                                view.unfold(node.modelData.id)
                            else
                                view.openRow(node.modelData)
                        }
                    }
                }
            }
        }
    }

    Pane {
        anchors.left: view.treeHost ? parent.left : sidebar.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.margins: 12
        visible: view.ready

        Flow {
            id: actions

            x: 8
            y: 8
            width: parent.width - 16
            spacing: 8

            // The arrows move along the buttons, and down goes back to the list.
            Keys.onPressed: event => {
                const here = view.Window.activeFocusItem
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

            BarButton {
                id: openButton

                objectName: "cloudOpen"
                visible: view.openable
                primary: true
                readonly property bool sheet: view.openable
                                              && Paths.isSpreadsheet(view.selected.fileName)
                picture: sheet ? "images/apps/cells.png" : "images/apps/inks.png"
                text: "Open"
                onClicked: view.drive.openFile(view.selected)
            }
            BarButton {
                id: copyButton

                objectName: "cloudCopy"
                visible: view.selected !== null && !view.selected.folder
                text: "Copy to this computer"
                onClicked: view.drive.copyToHardDrive(view.selected)
            }
            BarButton {
                objectName: "cloudRename"
                visible: view.selected !== null
                text: "Rename"
                onClicked: nameSheet.ask(view.selected)
            }
            BarButton {
                danger: true
                objectName: "cloudDelete"
                visible: view.selected !== null
                text: "Remove"
                onClicked: deleteSheet.ask(view.selected)
            }
            BarButton {
                objectName: "cloudDeck"
                picture: "images/apps/ondeck.png"
                visible: view.selected !== null
                text: view.selected !== null && Deck.entry("cloud", view.service, view.selected.id)
                      ? "Take off deck" : "On Deck"
                onClicked: Deck.toggle(view.deckItem(view.selected))
            }
            BarButton {
                objectName: "cloudRefresh"
                text: "Refresh"
                onClicked: view.drive.refresh()
            }
            BarButton {
                objectName: "cloudSignOut"
                text: "Sign out"
                onClicked: {
                    view.selected = null
                    view.drive.signOut()
                    signIn.enter()
                }
            }
        }

        // The folders down to the one shown.
        Flow {
            id: crumbs

            anchors.top: actions.bottom
            anchors.topMargin: 6
            x: 8
            width: parent.width - 16
            spacing: 4

            Repeater {
                model: [{ name: view.name }].concat(view.drive?.trail ?? [])

                delegate: Rectangle {
                    id: crumb

                    required property var modelData
                    required property int index
                    readonly property bool last: index === (view.drive?.trail.length ?? 0)

                    function choose() {
                        view.selected = null
                        view.drive.goTo(index)
                        list.forceActiveFocus()
                    }

                    objectName: "cloudCrumb-" + modelData.name
                    width: label.implicitWidth + 20
                    height: 40
                    radius: 8
                    color: mouse.containsMouse ? Theme.hover : "transparent"
                    border.color: Theme.focus
                    border.width: activeFocus ? 3 : 0
                    activeFocusOnTab: true

                    Keys.onReturnPressed: choose()
                    Keys.onEnterPressed: choose()

                    Text {
                        id: label

                        anchors.centerIn: parent
                        text: (crumb.index > 0 ? "›  " : "") + crumb.modelData.name
                        textFormat: Text.PlainText
                        color: crumb.last ? Theme.text : Theme.label
                        font.pixelSize: 17
                        font.bold: crumb.last
                    }
                    MouseArea {
                        id: mouse

                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: crumb.choose()
                    }
                }
            }
        }

        ListView {
            id: list

            objectName: "cloudList"
            focus: view.ready
            anchors.top: crumbs.bottom
            anchors.topMargin: 6
            anchors.bottom: status.top
            x: 8
            width: parent.width - 16
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            activeFocusOnTab: true
            model: view.drive?.entries ?? []

            Keys.onPressed: event => {
                const entry = view.drive.entries[currentIndex]
                if (event.key === Qt.Key_Left) {
                    tree.forceActiveFocus()
                } else if (event.key === Qt.Key_Up || event.key === Qt.Key_Down) {
                    currentIndex = Math.max(0, Math.min(count - 1,
                            currentIndex + (event.key === Qt.Key_Down ? 1 : -1)))
                    const next = view.drive.entries[currentIndex]
                    view.selected = next && !next.folder ? next : null
                } else if (event.key === Qt.Key_Backspace && view.drive.trail.length > 0) {
                    view.selected = null
                    view.drive.goTo(view.drive.trail.length - 1)
                } else if (!entry || event.isAutoRepeat) {
                    return
                } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    view.activate(entry)
                } else if (event.key === Qt.Key_Space) {
                    // Chooses also a folder, to rename or delete it.
                    if (entry.folder)
                        view.choose(entry)
                    else
                        view.activate(entry)
                } else {
                    return
                }
                event.accepted = true
            }

            delegate: Rectangle {
                id: row

                required property var modelData
                required property int index

                objectName: "cloud-" + modelData.name
                width: ListView.view.width
                height: 48
                radius: 8
                color: view.selected?.id === modelData.id ? Theme.accentSoft
                       : ListView.isCurrentItem && list.activeFocus ? Theme.hover : "transparent"
                border.color: Theme.focus
                border.width: ListView.isCurrentItem && list.activeFocus ? 3 : 0

                Image {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    source: row.modelData.folder ? "images/apps/files.svg"
                                                 : Paths.fileIcon(row.modelData.fileName)
                    sourceSize: Qt.size(32, 32)
                }
                Text {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: 54
                    anchors.rightMargin: 90
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideMiddle
                    text: row.modelData.name
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.pixelSize: 18
                }
                Text {
                    anchors.right: parent.right
                    anchors.rightMargin: row.modelData.folder ? 56 : 14
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !!Deck.entry("cloud", view.service, row.modelData.id)
                    text: "✓ On Deck"
                    color: Theme.label
                    font.pixelSize: 13
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        list.currentIndex = row.index
                        list.forceActiveFocus()
                        if (row.modelData.folder)
                            view.activate(row.modelData)
                        else
                            view.choose(row.modelData)
                    }
                }
                // Three dots choose a folder, which a click would open.
                Item {
                    objectName: "cloudMenu-" + row.modelData.name
                    anchors.right: parent.right
                    width: 52
                    height: parent.height
                    visible: row.modelData.folder

                    Text {
                        anchors.centerIn: parent
                        text: "•••"
                        color: Theme.label
                        font.pixelSize: 16
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            list.currentIndex = row.index
                            list.forceActiveFocus()
                            view.choose(row.modelData)
                        }
                    }
                }
            }
        }

        Text {
            anchors.centerIn: list
            visible: list.count === 0 && !(view.drive?.busy ?? false)
            text: "This folder is empty."
            color: Theme.muted
            font.pixelSize: 18
        }
        Text {
            id: status

            objectName: "cloudMessage"
            anchors.bottom: parent.bottom
            x: 16
            width: parent.width - 32
            height: text === "" ? 0 : 36
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            text: view.drive?.message || (view.drive?.busy ? "Working..." : "")
            textFormat: Text.PlainText
            color: Theme.label
            font.pixelSize: 16
        }
    }

    // A new folder, or a new name.
    Sheet {
        id: nameSheet

        property var entry: null

        function ask(renamed) {
            entry = renamed
            visible = true
            nameField.text = renamed ? renamed.name : "New folder"
            nameField.forceActiveFocus()
            nameField.selectAll()
        }

        function finish() {
            const text = nameField.text.trim()
            if (text === "")
                return
            close()
            if (entry)
                view.drive.rename(entry, text)
            else
                view.drive.makeFolder(text)
        }

        function close() {
            visible = false
            list.forceActiveFocus()
        }

        title: entry ? "Rename" : "New folder"
        panelHeight: 200
        onDismissed: close()

        Field {
            id: nameField

            inputName: "cloudName"
            width: parent.width
            onAccepted: nameSheet.finish()
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                text: "Cancel"
                onClicked: nameSheet.close()
            }
            BarButton {
                objectName: "cloudNameDone"
                checked: true
                text: "OK"
                onClicked: nameSheet.finish()
            }
        }
    }

    Sheet {
        id: deleteSheet

        property var entry: null

        function ask(chosen) {
            entry = chosen
            visible = true
            keep.forceActiveFocus()
        }

        function close() {
            visible = false
            list.forceActiveFocus()
        }

        title: "Remove?"
        panelHeight: 220
        onDismissed: close()

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            elide: Text.ElideRight
            maximumLineCount: 3
            text: "“" + (deleteSheet.entry?.name ?? "") + "” is moved to the trash of " + view.name + "."
            textFormat: Text.PlainText
            color: Theme.text
            font.pixelSize: 17
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: keep

                objectName: "cloudKeep"
                text: "Cancel"
                KeyNavigation.tab: confirm
                Keys.onRightPressed: confirm.forceActiveFocus()
                onClicked: deleteSheet.close()
            }
            BarButton {
                id: confirm

                objectName: "cloudConfirmDelete"
                danger: true
                text: "Remove"
                KeyNavigation.tab: keep
                Keys.onLeftPressed: keep.forceActiveFocus()
                onClicked: {
                    deleteSheet.close()
                    view.selected = null
                    view.drive.remove(deleteSheet.entry)
                }
            }
        }
    }
}
