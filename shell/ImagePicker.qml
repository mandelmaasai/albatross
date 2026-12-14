pragma ComponentBehavior: Bound

import QtQuick
import Qt.labs.folderlistmodel

// Chooses a picture from the document area.
Sheet {
    id: picker

    required property FolderModel folderModel
    property string folderPath: folderModel.documentsPath
    property var filters: ["*.png", "*.jpg", "*.jpeg", "*.gif", "*.bmp"]

    signal picked(string path)

    function openAt(path) {
        folderPath = path
        visible = true
        list.currentIndex = 0
        list.forceActiveFocus()
    }

    function up() {
        folderPath = folderModel.parentOf(folderPath)
        list.currentIndex = 0
    }

    title: "Insert picture"
    panelHeight: 480

    Text {
        width: parent.width
        elide: Text.ElideLeft
        text: "Hard drive" + picker.folderPath.substring(picker.folderModel.documentsPath.length)
        color: Theme.muted
        font.pixelSize: 15
    }

    ListView {
        id: list

        objectName: "pictureList"
        anchors.fill: parent
        anchors.topMargin: 28
        anchors.bottomMargin: 60
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true
        KeyNavigation.tab: upButton
        KeyNavigation.backtab: cancelButton

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                if (currentItem && !event.isAutoRepeat)
                    (currentItem as PictureRow).choose()
            } else if (event.key === Qt.Key_Backspace) {
                picker.up()
            } else {
                return
            }
            event.accepted = true
        }

        model: FolderListModel {
            folder: picker.folderModel.urlOf(picker.folderPath)
            showDirsFirst: true
            showDotAndDotDot: false
            nameFilters: picker.filters
            caseSensitive: false
        }

        delegate: PictureRow {}
    }

    component PictureRow: Rectangle {
        id: row

        required property int index
        required property string fileName
        required property string filePath
        required property bool fileIsDir

        function choose() {
            if (fileIsDir) {
                picker.folderPath = filePath
                list.currentIndex = 0
            } else {
                picker.picked(filePath)
            }
        }

        width: ListView.view.width
        height: 44
        radius: 8
        color: ListView.isCurrentItem ? Theme.accentSoft : "transparent"
        border.color: Theme.focus
        border.width: ListView.isCurrentItem && ListView.view.activeFocus ? 3 : 0

        Image {
            x: 8
            anchors.verticalCenter: parent.verticalCenter
            source: row.fileIsDir ? "images/apps/files.svg" : "images/apps/photos.svg"
            sourceSize: Qt.size(30, 30)
        }
        Text {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 48
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideMiddle
            text: row.fileName
            color: Theme.text
            font.pixelSize: 17
        }
        MouseArea {
            anchors.fill: parent
            onClicked: {
                list.currentIndex = row.index
                row.choose()
            }
        }
    }

    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: upButton

            text: "Up"
            KeyNavigation.tab: cancelButton
            KeyNavigation.backtab: list
            onClicked: picker.up()
        }
        BarButton {
            id: cancelButton

            text: "Cancel"
            KeyNavigation.tab: list
            KeyNavigation.backtab: upButton
            onClicked: picker.dismissed()
        }
    }
}
