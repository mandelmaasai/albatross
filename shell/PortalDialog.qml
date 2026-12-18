pragma ComponentBehavior: Bound

import QtQuick
import Qt.labs.folderlistmodel
import "paths.js" as Paths

// What a program from Flathub gets when it asks to open or save a file, in place
// of its own window: Albatross's. Only the document area can be reached, which
// is also all that the program may see. FileChooser (filechooser.h) makes the
// request and takes the answer.
Sheet {
    id: dialog

    // The request, as FileChooser makes it, and the name of the program.
    property var request: ({})
    property string appName: ""
    property string folder: folderModel.documentsPath
    // The files that are chosen, as paths.
    property var marked: []
    property int filterIndex: 0
    // A file with this name is there already, and has been warned about.
    property bool overwriting: false
    property string problem: ""
    readonly property string kind: request.kind ?? "open"
    readonly property bool saving: kind === "save"
    readonly property bool foldersOnly: kind === "folders" || request.directory === true
    readonly property bool several: request.multiple === true
    readonly property var filters: request.filters ?? []
    readonly property var patterns: {
        const list = filters[filterIndex]?.patterns ?? []
        return list.length === 0 || list.includes("*") || list.includes("*.*") ? ["*"] : list
    }
    readonly property string acceptLabel: request.accept ? request.accept
            : saving ? "Save" : foldersOnly ? "Choose" : "Open"

    signal chosen(int id, var paths)
    signal cancelled(int id)

    function begin(wanted, program) {
        request = wanted
        appName = program
        const start = wanted.folder ?? ""
        folder = start !== "" && (start === folderModel.documentsPath || folderModel.isInside(start))
                 && folderModel.isFolder(start) ? start : folderModel.documentsPath
        marked = []
        filterIndex = Math.max(0, Math.min(wanted.filter ?? 0, (wanted.filters ?? []).length - 1))
        overwriting = false
        problem = ""
        nameField.text = wanted.name ?? ""
        visible = true
        list.currentIndex = 0
        if (saving) {
            nameField.forceActiveFocus()
            nameField.selectAll()
        } else {
            list.forceActiveFocus()
        }
    }

    function go(path) {
        folder = path
        marked = []
        overwriting = false
        problem = ""
        list.currentIndex = 0
    }

    function up() {
        go(folderModel.parentOf(folder))
    }

    function finish(paths) {
        visible = false
        chosen(request.id, paths)
    }

    function cancel() {
        visible = false
        cancelled(request.id)
    }

    // Marks a file, or takes the mark away where several can be chosen.
    function mark(path, name) {
        problem = ""
        overwriting = false
        if (saving)
            nameField.text = name
        else if (several)
            marked = marked.includes(path) ? marked.filter(other => other !== path) : marked.concat([path])
        else
            marked = [path]
    }

    function accept() {
        problem = ""
        if (saving) {
            const name = nameField.text.trim()
            if (name === "") {
                problem = "Give the file a name."
                return
            }
            if (name.includes("/")) {
                problem = "The name cannot have a / in it."
                return
            }
            const path = folder + "/" + name
            if (FileChooser.exists(path)) {
                if (folderModel.isFolder(path)) {
                    problem = "That is a folder."
                    return
                }
                if (!overwriting) {
                    overwriting = true
                    return
                }
            }
            finish([path])
        } else if (foldersOnly) {
            finish(marked.length > 0 ? marked : [folder])
        } else if (marked.length > 0) {
            finish(marked)
        } else {
            problem = several ? "Choose one or more files." : "Choose a file."
        }
    }

    objectName: "portalSheet"
    // Written by the program, so it is shown as it is.
    title: request.title ? request.title : saving ? "Save" : foldersOnly ? "Choose a folder" : "Open"
    panelWidth: 780
    panelHeight: 580
    onDismissed: dialog.cancel()

    FolderModel {
        id: folderModel
    }

    Text {
        id: who

        width: parent.width
        visible: dialog.appName !== ""
        height: visible ? 26 : 0
        textFormat: Text.PlainText
        elide: Text.ElideRight
        text: "For " + dialog.appName
        color: Theme.muted
        font.pixelSize: 16
    }
    Breadcrumb {
        id: crumbs

        anchors.top: who.bottom
        width: parent.width - (typeChoice.visible ? typeChoice.width + 12 : 0)
        model: Paths.crumbs(folderModel.documentsPath, dialog.folder)
        KeyNavigation.tab: typeChoice.visible ? typeChoice : list
        KeyNavigation.backtab: cancelButton
        onChosen: path => dialog.go(path)
    }
    Choice {
        id: typeChoice

        objectName: "portalType"
        anchors.right: parent.right
        anchors.verticalCenter: crumbs.verticalCenter
        width: 200
        visible: dialog.filters.length > 1
        options: dialog.filters.map(filter => filter.name)
        value: dialog.filters[dialog.filterIndex]?.name ?? ""
        KeyNavigation.tab: list
        KeyNavigation.backtab: crumbs
        onChosen: name => {
            dialog.filterIndex = options.indexOf(name)
            dialog.marked = []
            list.forceActiveFocus()
        }
    }

    ListView {
        id: list

        objectName: "portalList"
        anchors.top: crumbs.bottom
        anchors.topMargin: 8
        anchors.bottom: footer.top
        anchors.bottomMargin: 8
        width: parent.width
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true
        KeyNavigation.tab: dialog.saving ? nameField : cancelButton
        KeyNavigation.backtab: typeChoice.visible ? typeChoice : crumbs

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                if (!event.isAutoRepeat && currentItem)
                    (currentItem as FileRow).choose(true)
            } else if (event.key === Qt.Key_Space) {
                if (!event.isAutoRepeat && currentItem)
                    (currentItem as FileRow).choose(false)
            } else if (event.key === Qt.Key_Backspace) {
                dialog.up()
            } else {
                return
            }
            event.accepted = true
        }

        model: FolderListModel {
            folder: folderModel.urlOf(dialog.folder)
            showDirsFirst: true
            showDotAndDotDot: false
            showFiles: !dialog.foldersOnly
            nameFilters: dialog.patterns
            caseSensitive: false
        }
        delegate: FileRow {}

        Text {
            anchors.centerIn: parent
            visible: list.count === 0
            text: dialog.foldersOnly ? "No folders in here" : "Nothing in here"
            color: Theme.muted
            font.pixelSize: 17
        }
    }

    component FileRow: Rectangle {
        id: row

        required property int index
        required property string fileName
        required property string filePath
        required property bool fileIsDir

        readonly property bool isMarked: dialog.marked.includes(filePath)

        // "enter": Enter was pressed, which also chooses a single file.
        function choose(enter) {
            if (fileIsDir) {
                dialog.go(filePath)
                return
            }
            dialog.mark(filePath, fileName)
            if (enter && !dialog.several && !dialog.saving)
                dialog.accept()
            else if (enter && dialog.saving)
                nameField.forceActiveFocus()
        }

        objectName: "portalRow-" + fileName
        width: ListView.view.width
        height: 44
        radius: 8
        color: isMarked ? Theme.accentSoft : area.containsMouse ? Theme.hover : "transparent"
        border.color: Theme.focus
        border.width: ListView.isCurrentItem && ListView.view.activeFocus ? 3 : 0

        Image {
            x: 8
            anchors.verticalCenter: parent.verticalCenter
            source: row.fileIsDir ? "images/apps/files.svg" : Paths.fileIcon(row.fileName)
            sourceSize: Qt.size(30, 30)
        }
        Text {
            anchors.left: parent.left
            anchors.right: tick.left
            anchors.leftMargin: 48
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            textFormat: Text.PlainText
            elide: Text.ElideMiddle
            text: row.fileName
            color: Theme.text
            font.pixelSize: 17
        }
        Text {
            id: tick

            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            width: 24
            visible: row.isMarked
            text: "✓"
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
                row.choose(false)
            }
            onDoubleClicked: {
                if (!row.fileIsDir && !dialog.several && !dialog.saving)
                    dialog.accept()
            }
        }
    }

    Column {
        id: footer

        anchors.bottom: parent.bottom
        width: parent.width
        spacing: 8

        Text {
            objectName: "portalProblem"
            width: parent.width
            visible: dialog.problem !== "" || dialog.overwriting
            wrapMode: Text.WordWrap
            text: dialog.overwriting
                  ? "A file with that name is there already. Writing over it takes the old one away."
                  : dialog.problem
            color: Theme.danger
            font.pixelSize: 15
        }
        Field {
            id: nameField

            objectName: "portalName"
            inputName: "portalNameInput"
            width: parent.width
            visible: dialog.saving
            placeholder: "Name of the file"
            onAccepted: dialog.accept()
            onTextChanged: dialog.overwriting = false
            KeyNavigation.tab: cancelButton
            KeyNavigation.backtab: list
        }
        Item {
            width: parent.width
            height: 48

            Row {
                anchors.right: parent.right
                spacing: 8

                BarButton {
                    id: cancelButton

                    objectName: "portalCancel"
                    text: "Cancel"
                    KeyNavigation.tab: okButton
                    KeyNavigation.backtab: dialog.saving ? nameField : list
                    onClicked: dialog.cancel()
                }
                BarButton {
                    id: okButton

                    objectName: "portalOk"
                    text: dialog.overwriting ? "Write over it" : dialog.acceptLabel
                    primary: !dialog.overwriting
                    danger: dialog.overwriting
                    KeyNavigation.tab: crumbs
                    KeyNavigation.backtab: cancelButton
                    onClicked: dialog.accept()
                }
            }
        }
    }
}
