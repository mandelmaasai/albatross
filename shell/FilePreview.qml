pragma ComponentBehavior: Bound

import QtQuick
import "paths.js" as Paths
import "dates.js" as Dates

// To the right in Diggy: the chosen file. A picture is shown, with a magnifying glass
// that shows it larger, and of every file what there is to tell about it. Here it is
// also renamed, with the pencil after its name, moved and removed.
Pane {
    id: preview

    property FolderModel folderModel
    // The file shown, or empty.
    property string path
    // How many files are marked together.
    property int count: 0
    // Said below what is told about the file.
    property string note
    // How many files can be renamed, moved or removed here: none, one or several.
    property int chosen: 0
    // What is shown lies in the trash, and can be removed for good here.
    property bool purgeable: false
    // A folder in the trash: there is only its name to show.
    property string folderName
    // What the keyboard goes to before and after the buttons here.
    property Item before: null
    property Item after: null
    property alias renameButton: pencil
    property alias moveButton: moving
    property alias removeButton: removing
    property alias purgeButton: purging
    property alias enlargeButton: magnifier
    // Counted up to look at the file again, when the folder has changed.
    property int revision: 0
    readonly property var info: path !== "" && revision >= 0 ? folderModel.details(path) : ({})
    readonly property bool known: info.name !== undefined

    signal enlargeRequested()
    signal renameRequested()
    signal moveRequested()
    signal removeRequested()
    signal purgeRequested()
    signal leftRequested()

    function reload() {
        revision++
    }

    // As dates are chosen to be written, with the time if asked for.
    function dateText(date, withTime) {
        if (!date || isNaN(date.getTime()))
            return ""
        return Dates.format(date, Prefs.dateFormat)
               + (withTime ? " " + Qt.formatTime(date, Prefs.clock24 ? "HH:mm" : "h:mm ap") : "")
    }

    title: "Preview"
    icon: "images/file.svg"

    Column {
        anchors.centerIn: parent
        width: parent.width - 16
        spacing: 10
        visible: preview.folderName !== ""

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            source: "images/folder-closed.svg"
            sourceSize: Qt.size(96, 96)
        }
        Text {
            objectName: "previewFolder"
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            maximumLineCount: 3
            elide: Text.ElideRight
            textFormat: Text.PlainText
            text: preview.folderName
            color: Theme.text
            font.pixelSize: 18
            font.bold: true
        }
    }

    Text {
        objectName: "previewHint"
        anchors.centerIn: parent
        width: parent.width - 16
        visible: !preview.known && preview.folderName === ""
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: preview.count > 1 ? preview.count + " chosen"
              : preview.count === 1 ? "1 folder chosen" : "Click a file to see it here."
        color: Theme.muted
        font.pixelSize: 17
    }

    Flickable {
        id: scroller

        anchors.fill: parent
        anchors.margins: 8
        anchors.bottomMargin: buttons.visible ? buttons.height + 16 : 8
        contentHeight: column.height
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        visible: preview.known

        Column {
            id: column

            width: parent.width
            spacing: 10

            Image {
                id: shownPicture

                objectName: "previewPicture"
                width: parent.width
                // As high as the picture is, up to a third of the card.
                height: Math.min(preview.height * 0.35, preview.info.width > 0
                        ? width * preview.info.height / preview.info.width : width)
                visible: preview.info.image === true
                source: visible ? preview.folderModel.urlOf(preview.path) : ""
                // A large photograph is not kept in memory in its full size.
                sourceSize: Qt.size(640, 640)
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                autoTransform: true
                cache: false

                // A click or a tap on the picture shows it larger, as the glass does.
                TapHandler {
                    onTapped: preview.enlargeRequested()
                }
                // In the corner of the picture itself, as it is drawn.
                Rectangle {
                    id: magnifier

                    objectName: "enlargeButton"
                    x: (shownPicture.width + shownPicture.paintedWidth) / 2 - width - 8
                    y: (shownPicture.height + shownPicture.paintedHeight) / 2 - height - 8
                    width: 44
                    height: 44
                    radius: 22
                    color: glassArea.containsMouse ? Theme.accent : "#b3062b1f"
                    border.color: Theme.focus
                    border.width: activeFocus ? 4 : 0
                    activeFocusOnTab: true
                    KeyNavigation.tab: pencil
                    KeyNavigation.backtab: preview.before
                    KeyNavigation.down: pencil
                    Keys.onLeftPressed: preview.leftRequested()
                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                                || event.key === Qt.Key_Space) {
                            if (!event.isAutoRepeat)
                                preview.enlargeRequested()
                            event.accepted = true
                        }
                    }

                    Image {
                        anchors.centerIn: parent
                        source: "images/enlarge.svg"
                        sourceSize: Qt.size(24, 24)
                    }
                    MouseArea {
                        id: glassArea

                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: preview.enlargeRequested()
                    }
                }
            }
            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: preview.info.image !== true
                source: preview.known ? Paths.fileIcon(preview.info.name) : ""
                sourceSize: Qt.size(96, 96)
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 8

                Text {
                    objectName: "previewName"
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(implicitWidth, column.width - (pencil.visible ? 56 : 0))
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                    maximumLineCount: 3
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: preview.info.name ?? ""
                    color: Theme.text
                    font.pixelSize: 18
                    font.bold: true
                }
                BarButton {
                    id: pencil

                    objectName: "renameButton"
                    implicitWidth: 48
                    visible: preview.chosen === 1 && preview.known
                    text: "✎"
                    KeyNavigation.tab: moving
                    KeyNavigation.backtab: shownPicture.visible ? magnifier : preview.before
                    KeyNavigation.up: shownPicture.visible ? magnifier : null
                    KeyNavigation.down: moving
                    Keys.onLeftPressed: preview.leftRequested()
                    onClicked: preview.renameRequested()
                    // In a low window the card scrolls to show it.
                    onActiveFocusChanged: {
                        if (activeFocus)
                            scroller.contentY = Math.max(0, Math.min(scroller.contentHeight - scroller.height,
                                                                     parent.y))
                    }
                }
            }
            Repeater {
                model: !preview.known ? [] : [
                    { label: "Kind", value: preview.info.kind },
                    { label: "Size", value: preview.info.size },
                    { label: "Width × height", value: preview.info.width > 0
                          ? preview.info.width + " × " + preview.info.height : "" },
                    { label: "Created", value: preview.dateText(preview.info.created, false) },
                    { label: "Changed", value: preview.dateText(preview.info.changed, true) }
                ].filter(row => row.value !== "")

                delegate: Column {
                    id: fact

                    required property var modelData

                    width: column.width

                    Text {
                        text: fact.modelData.label
                        color: Theme.muted
                        font.pixelSize: 13
                    }
                    Text {
                        objectName: "preview-" + fact.modelData.label
                        width: parent.width
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: fact.modelData.value
                        color: Theme.text
                        font.pixelSize: 16
                    }
                }
            }
            Text {
                objectName: "previewNote"
                width: parent.width
                visible: text !== ""
                wrapMode: Text.Wrap
                text: preview.note
                color: Theme.label
                font.pixelSize: 15
            }
        }
    }

    Flow {
        id: buttons

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 8
        spacing: 8
        visible: preview.chosen > 0 || preview.purgeable

        BarButton {
            id: moving

            objectName: "moveButton"
            visible: preview.chosen > 0
            text: "Move…"
            KeyNavigation.tab: removing
            KeyNavigation.backtab: pencil
            KeyNavigation.up: pencil
            KeyNavigation.right: removing
            KeyNavigation.down: removing
            Keys.onLeftPressed: preview.leftRequested()
            onClicked: preview.moveRequested()
        }
        BarButton {
            id: removing

            objectName: "deleteButton"
            visible: preview.chosen > 0
            danger: true
            text: "Remove"
            KeyNavigation.tab: preview.after
            KeyNavigation.backtab: moving
            KeyNavigation.left: moving
            KeyNavigation.up: moving
            onClicked: preview.removeRequested()
        }
        BarButton {
            id: purging

            objectName: "purgeButton"
            visible: preview.purgeable
            danger: true
            text: "Remove forever"
            KeyNavigation.tab: preview.after
            KeyNavigation.backtab: preview.before
            Keys.onLeftPressed: preview.leftRequested()
            onClicked: preview.purgeRequested()
        }
    }
}
