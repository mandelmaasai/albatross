pragma ComponentBehavior: Bound

import QtQml
import QtQuick
import "drives.js" as Drives
import "paths.js" as Paths

// Chooses files to send with a mail from what there is in Diggy: the computer, and the
// cloud drives that are signed in to. Several can be chosen, also from different folders.
Sheet {
    id: sheet

    // How many bytes there is room for in the mail.
    property real room: 0
    // The key of the cloud drive shown, or empty for the computer.
    property string place: ""
    property string folder: folders.documentsPath
    property var here: []
    // The files that are chosen, as {place, entry}.
    property var marked: []
    property string problem: ""
    // While chosen files are fetched from cloud drives: what is left, and what is ready.
    property var waiting: []
    property var ready: []
    property bool fetching: false

    readonly property var places: [{ key: "", name: "Computer", icon: "harddrive.svg" }].concat(
            Drives.list.filter(entry => Prefs[entry.key] && Cloud.drive(entry.key)?.state === "ready"))
    readonly property CloudDrive drive: {
        for (let i = 0; i < drives.count; ++i) {
            const found = drives.objectAt(i) as CloudDrive
            if (found?.provider === place)
                return found
        }
        return null
    }
    readonly property var entries: place === "" ? here : drive?.entries ?? []
    readonly property real size: marked.reduce((sum, one) => sum + bytes(one.entry), 0)

    // The files, as paths on this computer.
    signal picked(var paths)

    function bytes(entry) {
        return Number(entry.size || 0)
    }

    function begin(bytesLeft) {
        room = bytesLeft
        marked = []
        problem = ""
        fetching = false
        visible = true
        if (!places.some(entry => entry.key === place))
            place = ""
        // The folder may have been removed since the last time.
        go(folders.isFolder(folder) ? folder : folders.documentsPath)
        if (place !== "")
            drive.refresh()
        list.forceActiveFocus()
    }

    // A folder on the computer.
    function go(path) {
        folder = path
        here = folders.contents(path)
        if (place === "")
            list.currentIndex = 0
    }

    function show(key) {
        place = key
        problem = ""
        list.currentIndex = 0
        if (key !== "")
            drive.refresh()
        else
            go(folder)
        list.forceActiveFocus()
    }

    function openFolder(entry) {
        problem = ""
        if (place === "")
            go(entry.id)
        else
            drive.openFolder(entry.id, entry.name)
        list.currentIndex = 0
    }

    function up() {
        problem = ""
        if (place === "")
            go(folders.parentOf(folder))
        else if (drive.trail.length > 0)
            drive.goTo(drive.trail.length - 1)
        list.currentIndex = 0
    }

    function isMarked(entry) {
        return marked.some(one => one.place === place && one.entry.id === entry.id)
    }

    // Chooses a file, or takes it back.
    function mark(entry) {
        problem = ""
        if (isMarked(entry))
            marked = marked.filter(one => one.place !== place || one.entry.id !== entry.id)
        else if (size + bytes(entry) > room)
            problem = "“" + entry.name + "” is too large. There is room for "
                    + Paths.sizeText(room - size) + "."
        else
            marked = marked.concat([{ place: place, entry: entry }])
    }

    function accept() {
        if (marked.length === 0 || fetching)
            return
        problem = ""
        ready = []
        waiting = marked
        fetching = true
        fetchNext()
    }

    // What is on the computer is there already. The rest is fetched, one at a time.
    function fetchNext() {
        while (waiting.length > 0 && waiting[0].place === "") {
            ready = ready.concat([waiting[0].entry.id])
            waiting = waiting.slice(1)
        }
        if (waiting.length === 0) {
            fetching = false
            visible = false
            picked(ready)
            return
        }
        for (let i = 0; i < drives.count; ++i) {
            const found = drives.objectAt(i) as CloudDrive
            if (found.provider === waiting[0].place) {
                found.takeCopy(waiting[0].entry)
                return
            }
        }
        // Signed out of since.
        taken(waiting[0].place, waiting[0].entry.id, "")
    }

    function taken(from, id, path) {
        // The window may have been closed, and opened again.
        if (!fetching || waiting[0]?.place !== from || waiting[0].entry.id !== id)
            return
        if (path === "") {
            fetching = false
            problem = "“" + waiting[0].entry.name + "” could not be fetched."
            return
        }
        ready = ready.concat([path])
        waiting = waiting.slice(1)
        fetchNext()
    }

    // The mail is sent, or given up: the copies from cloud drives go away.
    function dropCopies() {
        for (let i = 0; i < drives.count; ++i)
            (drives.objectAt(i) as CloudDrive).dropCopies()
    }

    objectName: "attachSheet"
    title: "Attach files"
    panelWidth: 780
    panelHeight: 600

    onDismissed: {
        fetching = false
        visible = false
    }

    FolderModel {
        id: folders
    }
    // Drives of its own, so that Diggy stays in the folder where it is.
    Instantiator {
        id: drives

        // Always the same, as the copies that are to be sent belong to them.
        model: ["onedrive", "googledrive", "dropbox"]
        delegate: CloudDrive {
            required property string modelData

            provider: modelData
            onCopyTaken: (id, path) => sheet.taken(provider, id, path)
        }
    }

    Row {
        id: tabs

        // The buttons for the places; none when there is only the computer.
        height: visible ? 56 : 0
        spacing: 8
        visible: sheet.places.length > 1

        Repeater {
            id: buttons

            model: sheet.places

            delegate: BarButton {
                required property var modelData
                required property int index

                objectName: "attachFrom-" + modelData.name
                text: modelData.name
                icon: modelData.icon
                checked: sheet.place === modelData.key
                enabled: !sheet.fetching
                onClicked: sheet.show(modelData.key)
                Keys.onLeftPressed: buttons.itemAt(Math.max(0, index - 1)).forceActiveFocus()
                Keys.onRightPressed: buttons.itemAt(Math.min(buttons.count - 1, index + 1))
                                            .forceActiveFocus()
                Keys.onDownPressed: crumbs.forceActiveFocus()
            }
        }
    }
    Breadcrumb {
        id: crumbs

        objectName: "attachCrumbs"
        anchors.top: tabs.bottom
        width: parent.width
        enabled: !sheet.fetching
        // In a cloud drive the "path" is how many folders down it is.
        model: sheet.place === "" ? Paths.crumbs(folders.documentsPath, sheet.folder)
               : [{ name: sheet.places.find(entry => entry.key === sheet.place)?.name ?? "",
                    path: "0" }].concat((sheet.drive?.trail ?? []).map(
                    (step, i) => ({ name: step.name, path: String(i + 1) })))
        onChosen: path => {
            if (sheet.place === "")
                sheet.go(path)
            else
                sheet.drive.goTo(Number(path))
            list.currentIndex = 0
            list.forceActiveFocus()
        }
        Keys.onUpPressed: buttons.itemAt(0)?.forceActiveFocus()
        Keys.onDownPressed: list.forceActiveFocus()
    }

    ListView {
        id: list

        objectName: "attachList"
        anchors.top: crumbs.bottom
        anchors.topMargin: 4
        anchors.bottom: status.top
        anchors.bottomMargin: 4
        width: parent.width
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true
        enabled: !sheet.fetching
        model: sheet.entries

        Keys.onPressed: event => {
            const entry = sheet.entries[currentIndex]
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                    || event.key === Qt.Key_Space) {
                if (entry && !event.isAutoRepeat)
                    (currentItem as FileRow).choose()
            } else if (event.key === Qt.Key_Backspace || event.key === Qt.Key_Left) {
                sheet.up()
            } else if (event.key === Qt.Key_Right) {
                sheet.leaveList()
            } else if (event.key === Qt.Key_Up && currentIndex <= 0) {
                crumbs.forceActiveFocus()
            } else if (event.key === Qt.Key_Down && currentIndex >= count - 1) {
                sheet.leaveList()
            } else {
                return
            }
            event.accepted = true
        }
        delegate: FileRow {}

        Text {
            anchors.centerIn: parent
            visible: list.count === 0 && !(sheet.place !== "" && sheet.drive?.busy)
            text: "Nothing in here"
            color: Theme.muted
            font.pixelSize: 17
        }
    }

    // From the files to the button that is of use.
    function leaveList() {
        if (attach.enabled)
            attach.forceActiveFocus()
        else
            cancel.forceActiveFocus()
    }

    component FileRow: Rectangle {
        id: row

        required property int index
        required property var modelData
        readonly property bool chosen: !modelData.folder && sheet.isMarked(modelData)

        function choose() {
            if (modelData.folder)
                sheet.openFolder(modelData)
            else
                sheet.mark(modelData)
        }

        objectName: "attachRow-" + modelData.name
        width: ListView.view.width
        height: 44
        radius: 8
        color: chosen ? Theme.accentSoft : area.containsMouse ? Theme.hover : "transparent"
        border.color: Theme.focus
        border.width: ListView.isCurrentItem && list.activeFocus ? 3 : 0

        Image {
            x: 8
            anchors.verticalCenter: parent.verticalCenter
            source: row.modelData.folder ? "images/apps/files.svg"
                                         : Paths.fileIcon(row.modelData.fileName ?? row.modelData.name)
            sourceSize: Qt.size(30, 30)
        }
        Text {
            anchors.left: parent.left
            anchors.right: bytesText.left
            anchors.leftMargin: 48
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            textFormat: Text.PlainText
            elide: Text.ElideMiddle
            text: row.modelData.name
            color: Theme.text
            font.pixelSize: 17
        }
        Text {
            id: bytesText

            anchors.right: tick.left
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            // Google does not say how large its own documents are.
            text: row.modelData.folder || !row.modelData.size
                  ? "" : Paths.sizeText(sheet.bytes(row.modelData))
            color: Theme.muted
            font.pixelSize: 15
        }
        Text {
            id: tick

            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            width: 24
            text: row.chosen ? "✓" : ""
            color: Theme.accent
            font.pixelSize: 20
        }
        MouseArea {
            id: area

            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                list.currentIndex = row.index
                list.forceActiveFocus()
                row.choose()
            }
        }
    }

    Text {
        id: status

        objectName: "attachStatus"
        anchors.left: parent.left
        anchors.right: actions.left
        anchors.rightMargin: 12
        anchors.bottom: parent.bottom
        height: 48
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.Wrap
        maximumLineCount: 2
        elide: Text.ElideRight
        text: sheet.problem !== "" ? sheet.problem
              : sheet.fetching ? "Fetching “" + (sheet.waiting[0]?.entry.name ?? "") + "”..."
              : sheet.drive && sheet.drive.message !== "" ? sheet.drive.message
              : sheet.drive?.busy ? "Fetching..."
              : sheet.marked.length === 0 ? "Choose one or more files."
              : (sheet.marked.length === 1 ? "1 file" : sheet.marked.length + " files") + " chosen"
                + (sheet.size > 0 ? ", " + Paths.sizeText(sheet.size) : "")
        textFormat: Text.PlainText
        color: sheet.problem !== "" ? Theme.danger : Theme.label
        font.pixelSize: 15
    }
    Row {
        id: actions

        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancel

            objectName: "attachCancel"
            text: "Cancel"
            onClicked: sheet.dismissed()
            Keys.onUpPressed: list.forceActiveFocus()
            Keys.onLeftPressed: list.forceActiveFocus()
            Keys.onRightPressed: attach.forceActiveFocus()
        }
        BarButton {
            id: attach

            objectName: "attachDone"
            enabled: sheet.marked.length > 0 && !sheet.fetching
            primary: true
            text: "Attach"
            onClicked: sheet.accept()
            Keys.onUpPressed: list.forceActiveFocus()
            Keys.onLeftPressed: cancel.forceActiveFocus()
        }
    }
}
