pragma ComponentBehavior: Bound

import QtQuick
import "paths.js" as Paths
import "chats.js" as Chats
import "mail.js" as Mail
import "drives.js" as Drives

// On Deck: everything that has been marked to be dealt with, in one list. What
// is left comes first, then what is done.
FocusScope {
    id: onDeck

    objectName: "ondeck"

    readonly property var rows: Deck.items.filter(item => !item.done)
                                .concat(Deck.items.filter(item => item.done))

    signal homeClicked()
    // A file, mail or chat in the list was chosen.
    signal openRequested(var item)

    function fileName(path) {
        return path.substring(path.lastIndexOf("/") + 1)
    }

    function title(item) {
        return item.kind === "file" ? fileName(item.path) : item.title
    }

    function service(item) {
        const list = item.kind === "mail" ? Mail.list : item.kind === "cloud" ? Drives.list : Chats.list
        return list.find(entry => entry.key === item.service)
    }

    // Where it is from.
    function place(item) {
        if (item.kind === "note")
            return "Note"
        if (item.kind === "cloud")
            return [service(item)?.name ?? item.service]
                    .concat((item.trail ?? []).map(step => step.name)).join(" › ")
        if (item.kind !== "file")
            return service(item)?.name ?? item.service
        // The folders between the document area and the file.
        const parts = item.path.split("/")
        const inside = parts.slice(parts.indexOf("Albatross") + 1, -1)
        return ["Hard drive"].concat(inside).join(" › ")
    }

    // Changes the list and keeps the highlight where it was.
    function change(action) {
        const at = list.currentIndex
        action()
        list.currentIndex = Math.min(Math.max(0, at), list.count - 1)
    }

    function choose(item) {
        if (item.kind !== "note")
            openRequested(item)
    }

    Component.onCompleted: list.forceActiveFocus()

    Keys.onEscapePressed: event => {
        if (!event.isAutoRepeat)
            topBar.homeButton.startClosing()
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.page

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    AppBar {
        id: topBar

        width: parent.width
        title: "On Deck"
        icon: "images/apps/ondeck.svg"
        homeObjectName: "homeButton"
        following: newButton
        previous: list
        onHomeClicked: onDeck.homeClicked()

        BarButton {
            id: newButton

            objectName: "deckNew"
            anchors.verticalCenter: parent.verticalCenter
            text: "+ New"
            KeyNavigation.tab: clearButton
            KeyNavigation.backtab: topBar.homeButton
            onClicked: sheet.ask("")
        }
        BarButton {
            id: clearButton

            objectName: "deckClear"
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            visible: onDeck.rows.some(item => item.done)
            text: "Clear done"
            KeyNavigation.tab: list
            KeyNavigation.backtab: newButton
            onClicked: {
                onDeck.change(() => Deck.clearDone())
                list.forceActiveFocus()
            }
        }
    }

    ListView {
        id: list

        objectName: "deckList"
        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.margins: 16
        width: Math.min(820, parent.width - 32)
        clip: true
        spacing: 8
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true
        KeyNavigation.tab: topBar.homeButton
        KeyNavigation.backtab: clearButton
        model: onDeck.rows

        Keys.onPressed: event => {
            const item = onDeck.rows[currentIndex]
            if (!item)
                return
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                if (!event.isAutoRepeat)
                    onDeck.choose(item)
            } else if (event.key === Qt.Key_Space) {
                if (!event.isAutoRepeat)
                    onDeck.change(() => Deck.setDone(item.id, !item.done))
            } else if (event.key === Qt.Key_Delete || event.key === Qt.Key_Backspace) {
                if (!event.isAutoRepeat)
                    onDeck.change(() => Deck.remove(item.id))
            } else {
                return
            }
            event.accepted = true
        }

        delegate: Rectangle {
            id: row

            required property var modelData
            required property int index
            readonly property string name: onDeck.title(modelData)

            objectName: "deck-" + name
            width: ListView.view.width
            height: 68
            radius: 12
            color: ListView.isCurrentItem ? Theme.accentSoft : Theme.panel
            border.color: ListView.isCurrentItem && list.activeFocus ? Theme.focus : Theme.line
            border.width: ListView.isCurrentItem && list.activeFocus ? 3 : 2

            MouseArea {
                anchors.fill: parent
                onClicked: {
                    list.currentIndex = row.index
                    list.forceActiveFocus()
                    onDeck.choose(row.modelData)
                }
            }

            // Ticks it off, or takes the tick back.
            Item {
                id: tick

                objectName: "done-" + row.name
                width: 60
                height: parent.height

                Rectangle {
                    anchors.centerIn: parent
                    width: 30
                    height: width
                    radius: width / 2
                    color: row.modelData.done ? Theme.accent : "transparent"
                    border.color: row.modelData.done ? Theme.accent : Theme.button
                    border.width: 2

                    Text {
                        anchors.centerIn: parent
                        visible: row.modelData.done
                        text: "✓"
                        color: Theme.onDark
                        font.pixelSize: 19
                        font.bold: true
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: onDeck.change(() => Deck.setDone(row.modelData.id, !row.modelData.done))
                }
            }

            Item {
                id: picture

                anchors.left: tick.right
                anchors.verticalCenter: parent.verticalCenter
                width: 36
                height: 36
                opacity: row.modelData.done ? 0.5 : 1

                Image {
                    anchors.centerIn: parent
                    visible: row.modelData.kind === "file" || row.modelData.kind === "note"
                    source: row.modelData.kind !== "file" ? "images/apps/ondeck.svg"
                            : row.modelData.folder ? "images/apps/files.svg"
                            : Paths.fileIcon(row.name)
                    sourceSize: Qt.size(34, 34)
                }
                ServiceIcon {
                    anchors.centerIn: parent
                    visible: ["mail", "chat", "cloud"].includes(row.modelData.kind)
                    icon: visible ? onDeck.service(row.modelData)?.icon ?? "" : ""
                    size: 34
                }
            }

            Column {
                anchors.left: picture.right
                anchors.leftMargin: 14
                anchors.right: removeArea.left
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: row.name
                    color: row.modelData.done ? Theme.muted : Theme.text
                    font.pixelSize: 18
                    font.strikeout: row.modelData.done
                }
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: onDeck.place(row.modelData)
                    color: Theme.muted
                    font.pixelSize: 14
                }
            }

            // Takes it off the list. The file, mail or chat itself is left alone.
            Item {
                id: removeArea

                objectName: "remove-" + row.name
                anchors.right: parent.right
                width: 56
                height: parent.height

                Text {
                    anchors.centerIn: parent
                    text: "✕"
                    color: removeMouse.containsMouse ? Theme.danger : Theme.muted
                    font.pixelSize: 18
                }
                MouseArea {
                    id: removeMouse

                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: onDeck.change(() => Deck.remove(row.modelData.id))
                }
            }
        }
    }

    Text {
        anchors.centerIn: list
        width: Math.min(implicitWidth, list.width)
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        visible: list.count === 0
        text: "Nothing on deck.\nAdd files from Diggy, or mail and messages with + On Deck."
        color: Theme.muted
        font.pixelSize: 18
    }

    DeckSheet {
        id: sheet

        title: "New on deck"
        onAccepted: text => {
            Deck.add({ kind: "note", title: text })
            list.currentIndex = 0
            list.forceActiveFocus()
        }
        onCancelled: list.forceActiveFocus()
    }
}
