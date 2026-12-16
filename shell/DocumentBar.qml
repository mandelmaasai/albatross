import QtQuick
import "paths.js" as Paths

// The top bar of Inks and Cells: where the document is, its name in bold, and a
// pencil that opens the window for changing the name and the kind of file.
AppBar {
    id: bar

    // The document area and the folder of the document.
    property string root
    property string folder
    // The name of the document, shown but not edited here.
    property string name
    property alias renameButton: pencil
    // What the keyboard goes to after the pencil.
    property Item next: null
    // What the app puts to the right of the name.
    property alias trailing: extras.data

    signal folderChosen(string path)
    signal renameRequested()

    following: path

    Breadcrumb {
        id: path

        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, parent.width * 0.4)
        model: Paths.crumbs(bar.root, bar.folder)
        KeyNavigation.tab: pencil
        KeyNavigation.backtab: bar.switchButton
        onChosen: folderPath => bar.folderChosen(folderPath)
    }

    Text {
        id: label

        objectName: "documentName"
        anchors.left: path.right
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, Math.max(80, bar.width - x - pencil.width - 24
                                                     - (extras.width > 0 ? extras.width + 12 : 0)))
        textFormat: Text.PlainText
        elide: Text.ElideMiddle
        text: bar.name
        color: Theme.text
        font.pixelSize: 19
        font.bold: true
    }
    Rectangle {
        id: pencil

        objectName: "renameDocument"
        anchors.left: label.right
        anchors.leftMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        width: 44
        height: 44
        radius: 8
        color: area.containsMouse ? Theme.hover : "transparent"
        border.color: Theme.focus
        border.width: activeFocus ? 3 : 0
        activeFocusOnTab: true
        KeyNavigation.tab: bar.next
        KeyNavigation.backtab: path

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                    || event.key === Qt.Key_Space) {
                if (!event.isAutoRepeat)
                    bar.renameRequested()
                event.accepted = true
            }
        }

        Text {
            anchors.centerIn: parent
            text: "✎"
            color: Theme.muted
            font.pixelSize: 22
        }
        MouseArea {
            id: area

            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                pencil.forceActiveFocus()
                bar.renameRequested()
            }
        }
    }
    Row {
        id: extras

        anchors.left: pencil.right
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8
    }
}
