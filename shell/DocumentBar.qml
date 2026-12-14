import QtQuick
import "paths.js" as Paths

// The top bar of Inks and Cells: where the document is, and its name.
AppBar {
    id: bar

    // The document area and the folder of the document.
    property string root
    property string folder
    property alias nameField: field
    // What the keyboard goes to after the name.
    property Item next: null
    // What the app puts to the right of the name.
    property alias trailing: extras.data

    signal folderChosen(string path)
    signal nameDone()
    signal nameAccepted()

    following: path

    Breadcrumb {
        id: path

        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, parent.width * 0.45)
        model: Paths.crumbs(bar.root, bar.folder)
        KeyNavigation.tab: field
        KeyNavigation.backtab: bar.homeButton
        onChosen: folderPath => bar.folderChosen(folderPath)
    }

    Rectangle {
        id: nameBox

        anchors.left: path.right
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(380, parent.width - x - 4 - (extras.width > 0 ? extras.width + 12 : 0))
        height: 48
        radius: 8
        color: Theme.panel
        border.color: field.activeFocus ? Theme.focus : Theme.edge
        border.width: field.activeFocus ? 3 : 2

        TextInput {
            id: field

            objectName: "documentName"
            anchors.fill: parent
            anchors.leftMargin: 14
            anchors.rightMargin: 14
            verticalAlignment: TextInput.AlignVCenter
            clip: true
            color: Theme.text
            selectionColor: Theme.selection
            selectedTextColor: Theme.text
            selectByMouse: true
            font.pixelSize: 17
            activeFocusOnTab: true
            KeyNavigation.tab: bar.next
            KeyNavigation.backtab: path
            // A new name applies when it is done being typed.
            onEditingFinished: bar.nameDone()
            onAccepted: bar.nameAccepted()
        }
    }
    Row {
        id: extras

        anchors.left: nameBox.right
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8
    }
}
