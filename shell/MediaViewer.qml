pragma ComponentBehavior: Bound

import QtQuick

// A picture or GIF from a chat, as large as there is room for.
Sheet {
    id: viewer

    // The message that is shown, or null.
    property var message: null
    property bool onDeck: false
    property FolderModel folderModel
    readonly property string file: message ? WhatsApp.fileOf(message) : ""
    readonly property bool missing: !!message && WhatsApp.failed[message.id] === true

    signal deckClicked()

    function show(wanted) {
        message = wanted
        visible = true
        close.forceActiveFocus()
        WhatsApp.retry(wanted)
    }

    title: !message ? "" : message.kind === "gif" ? "GIF" : "Picture"
    panelWidth: 900
    panelHeight: 640

    Item {
        id: area

        anchors.fill: parent
        anchors.bottomMargin: 92

        // The small preview until the file is here, and behind a GIF.
        Image {
            anchors.fill: parent
            visible: viewer.file === ""
            source: viewer.message?.thumb ?? ""
            fillMode: Image.PreserveAspectFit
        }
        Image {
            objectName: "viewedPicture"
            anchors.fill: parent
            visible: viewer.message?.kind === "image"
            source: visible && viewer.file !== "" ? viewer.folderModel.urlOf(viewer.file) : ""
            sourceSize.width: 1600
            fillMode: Image.PreserveAspectFit
            asynchronous: true
        }
        Loader {
            id: video

            objectName: "viewedClip"
            anchors.fill: parent
            active: viewer.visible && viewer.message?.kind === "gif" && viewer.file !== ""
            source: "VideoClip.qml"
            // The type is unknown here, so as not to load Qt Multimedia early.
            // qmllint disable missing-property
            onLoaded: item.source = Qt.binding(() => viewer.folderModel.urlOf(viewer.file))
            // qmllint enable missing-property
        }
        Rectangle {
            anchors.centerIn: parent
            visible: status.text !== ""
            width: status.implicitWidth + 24
            height: status.implicitHeight + 16
            radius: 8
            color: "#c0101828"

            Text {
                id: status

                objectName: "mediaStatus"
                anchors.centerIn: parent
                // qmllint disable missing-property
                text: viewer.missing ? "It could not be fetched. Look on your phone."
                      : viewer.file === "" ? "Fetching..."
                      : video.status === Loader.Error || video.item?.failed
                        ? "It cannot be played here." : ""
                // qmllint enable missing-property
                color: "white"
                font.pixelSize: 16
            }
        }
    }

    Text {
        anchors.top: area.bottom
        anchors.topMargin: 8
        width: parent.width
        height: 24
        elide: Text.ElideRight
        maximumLineCount: 1
        horizontalAlignment: Text.AlignHCenter
        text: (viewer.message?.caption ?? "").replace(/\s+/g, " ")
        textFormat: Text.PlainText
        color: Theme.text
        font.pixelSize: 16
    }

    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: deck

            objectName: "viewerDeck"
            picture: "images/apps/ondeck.svg"
            text: viewer.onDeck ? "Take off deck" : "On Deck"
            KeyNavigation.tab: close
            KeyNavigation.backtab: close
            Keys.onRightPressed: close.forceActiveFocus()
            onClicked: viewer.deckClicked()
        }
        BarButton {
            id: close

            objectName: "viewerClose"
            text: "Close"
            KeyNavigation.tab: deck
            KeyNavigation.backtab: deck
            Keys.onLeftPressed: deck.forceActiveFocus()
            onClicked: viewer.dismissed()
        }
    }
}
