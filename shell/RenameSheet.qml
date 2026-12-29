import QtQuick
import "paths.js" as Paths

// Changes the name of the document in Inks or Cells, and what kind of file it is.
// What would be lost by a change is said here, before anything is saved.
Sheet {
    id: sheet

    // "document" or "spreadsheet".
    property string noun: "document"
    // The kinds of file to choose from, such as ["DOCX", "TXT"], and the one it is.
    property var kinds: []
    property string current: ""
    // What is lost by changing to a kind, by kind. Empty or missing: nothing.
    property var losses: ({})
    property alias name: nameField.text
    property alias kind: kindChoice.value
    property string problem: ""
    // The document area and the folder of the document: where it is, to read.
    property string root
    property string folder
    readonly property string warning: kind !== current ? (losses[kind] ?? "") : ""

    // Asked to do it. Whoever listens answers with problem, or closes the window.
    signal chosen(string name, string kind)

    function begin(name, kind) {
        nameField.text = name
        current = kind
        kindChoice.value = kind
        problem = ""
        visible = true
        nameField.forceActiveFocus()
        nameField.selectAll()
    }

    function accept() {
        const wanted = nameField.text.trim()
        if (wanted === "")
            problem = "Give the " + noun + " a name."
        else
            chosen(wanted, kindChoice.value)
    }

    // What was said is wrong no more when something is changed.
    Connections {
        target: nameField

        function onTextChanged() {
            sheet.problem = ""
        }
    }

    objectName: "renameSheet"
    title: "Name and kind of file"
    panelWidth: 560
    panelHeight: 392
    onDismissed: visible = false

    Text {
        id: place

        objectName: "documentPlace"
        width: parent.width
        text: "In " + Paths.crumbs(sheet.root, sheet.folder).map(step => step.name).join(" › ")
        elide: Text.ElideMiddle
        color: Theme.label
        font.pixelSize: 16
    }
    Field {
        id: nameField

        anchors.top: place.bottom
        anchors.topMargin: 10

        inputName: "renameName"
        width: parent.width
        placeholder: "Name of the " + sheet.noun
        onAccepted: sheet.accept()
        KeyNavigation.down: kindChoice
        KeyNavigation.tab: kindChoice
    }
    Text {
        id: kindLabel

        anchors.top: nameField.bottom
        anchors.topMargin: 18
        visible: sheet.kinds.length > 1
        text: "Kind of file"
        color: Theme.label
        font.pixelSize: 16
    }
    Choice {
        id: kindChoice

        objectName: "renameKind"
        anchors.top: kindLabel.bottom
        anchors.topMargin: 6
        width: 140
        visible: sheet.kinds.length > 1
        options: sheet.kinds
        KeyNavigation.tab: cancel
        KeyNavigation.backtab: nameField
        onChosen: value => kindChoice.value = value
    }
    Text {
        objectName: "renameWarning"
        anchors.top: kindChoice.bottom
        anchors.topMargin: 14
        anchors.left: parent.left
        anchors.right: parent.right
        visible: sheet.warning !== ""
        text: sheet.warning
        wrapMode: Text.WordWrap
        color: Theme.danger
        font.pixelSize: 15
    }
    Text {
        objectName: "renameProblem"
        anchors.bottom: buttons.top
        anchors.bottomMargin: 8
        width: parent.width
        visible: sheet.problem !== ""
        text: sheet.problem
        wrapMode: Text.WordWrap
        color: Theme.danger
        font.pixelSize: 15
    }
    Row {
        id: buttons

        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancel

            objectName: "renameCancel"
            text: "Cancel"
            KeyNavigation.left: ok
            KeyNavigation.right: ok
            KeyNavigation.tab: ok
            KeyNavigation.backtab: kindChoice
            Keys.onUpPressed: kindChoice.forceActiveFocus()
            onClicked: sheet.visible = false
        }
        BarButton {
            id: ok

            objectName: "renameOk"
            checked: true
            text: "Save"
            KeyNavigation.left: cancel
            KeyNavigation.tab: nameField
            KeyNavigation.backtab: cancel
            Keys.onUpPressed: kindChoice.forceActiveFocus()
            onClicked: sheet.accept()
        }
    }
}
