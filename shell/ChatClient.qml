pragma ComponentBehavior: Bound

import QtQuick

// Squid's own view of WhatsApp: the chats and their messages, with pictures and
// GIFs. Calls and the like are left to the phone.
FocusScope {
    id: client

    property string service: "whatsapp"
    // The message that is pointed out, which can be put on deck.
    property string chosen
    readonly property bool linked: WhatsApp.state !== "unlinked" && WhatsApp.state !== "linking"
                                   && WhatsApp.state !== "off"

    function enter() {
        if (linked)
            chats.forceActiveFocus()
        else if (WhatsApp.state === "linking")
            cancelLink.forceActiveFocus()
        else
            linkButton.forceActiveFocus()
    }

    // What was chosen in On Deck: a message. From a notice it is a chat, which
    // is then opened to write in.
    function show(item) {
        if (!item.ref) {
            openChat({ id: item.chat })
            return
        }
        chosen = item.ref
        WhatsApp.open(item.chat, item.ref)
        messages.forceActiveFocus()
    }

    function openChat(chat) {
        chosen = ""
        WhatsApp.open(chat.id)
        input.forceActiveFocus()
    }

    function chatName(id) {
        return WhatsApp.chats.find(chat => chat.id === id)?.name ?? ""
    }

    function when(seconds) {
        if (!seconds)
            return ""
        const date = new Date(seconds * 1000)
        const today = date.toDateString() === new Date().toDateString()
        return Qt.formatDateTime(date, today ? (Prefs.clock24 ? "HH:mm" : "h:mm AP") : "d MMM")
    }

    function toggleDeck(message) {
        const text = message.text.replace(/\s+/g, " ").trim().slice(0, 200)
        Deck.toggle({ kind: "chat", service: client.service, chat: WhatsApp.openChat,
                      ref: message.id, title: chatName(WhatsApp.openChat) + ": " + text })
    }

    function send() {
        WhatsApp.send(input.text)
        input.text = ""
        chosen = ""
    }

    function view(message) {
        chosen = ""
        viewer.show(message)
    }

    function closeViewer() {
        viewer.visible = false
        viewer.message = null
        messages.forceActiveFocus()
    }

    // A chosen picture is shown before it is sent.
    function askToSend(path) {
        pictureSheet.visible = false
        sendSheet.path = path
        sendSheet.problem = ""
        caption.text = input.text
        sendSheet.visible = true
        caption.forceActiveFocus()
    }

    function sendPicture() {
        if (!WhatsApp.sendPicture(sendSheet.path, caption.text)) {
            sendSheet.problem = "The picture could not be read."
            return
        }
        input.text = ""
        chosen = ""
        closeSheet(sendSheet)
    }

    function closeSheet(sheet) {
        sheet.visible = false
        input.forceActiveFocus()
    }

    FolderModel {
        id: folder
    }

    // Messages only count as read while they can be seen.
    onVisibleChanged: {
        if (!visible) {
            WhatsApp.close()
            return
        }
        WhatsApp.resume()
        if (WhatsApp.openChat !== "")
            WhatsApp.open(WhatsApp.openChat)
    }
    Component.onDestruction: WhatsApp.close()

    Keys.onEscapePressed: event => {
        if (chosen !== "") {
            chosen = ""
            chats.forceActiveFocus()
        }
        // Holding it still closes the app.
        event.accepted = false
    }

    // Not linked yet.
    Column {
        anchors.centerIn: parent
        width: Math.min(560, parent.width - 32)
        spacing: 16
        visible: !client.linked

        Text {
            width: parent.width
            text: "Link WhatsApp"
            color: Theme.text
            font.pixelSize: 24
            font.bold: true
        }
        Text {
            width: parent.width
            visible: WhatsApp.state !== "linking"
            text: "WhatsApp does not allow other apps than its own, and can suspend an account "
                  + "that uses one. Your phone stays the main device. Messages are kept on this "
                  + "computer, not encrypted."
            color: Theme.muted
            font.pixelSize: 16
            wrapMode: Text.Wrap
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: WhatsApp.state === "linking" && WhatsApp.qr !== ""
            width: 280
            height: 280
            radius: 12
            color: Theme.panel

            Image {
                objectName: "linkCode"
                anchors.fill: parent
                anchors.margins: 16
                // Only a picture that came with the message, never one from the net.
                source: WhatsApp.qr.startsWith("data:image/") ? WhatsApp.qr : ""
                smooth: false
                fillMode: Image.PreserveAspectFit
            }
        }
        Text {
            width: parent.width
            visible: WhatsApp.state === "linking"
            text: "On your phone, open WhatsApp, then Settings, Linked devices and Link a device. "
                  + "Point the camera at the square."
            color: Theme.muted
            font.pixelSize: 16
            wrapMode: Text.Wrap
        }
        Text {
            width: parent.width
            visible: WhatsApp.error !== ""
            text: WhatsApp.error
            textFormat: Text.PlainText
            color: Theme.danger
            font.pixelSize: 16
            wrapMode: Text.Wrap
        }
        Flow {
            width: parent.width
            spacing: 10

            BarButton {
                id: linkButton

                objectName: "linkChat"
                visible: WhatsApp.state !== "linking"
                checked: true
                text: "Link WhatsApp"
                onClicked: WhatsApp.link()
            }
            BarButton {
                id: cancelLink

                objectName: "cancelLink"
                visible: WhatsApp.state === "linking"
                text: "Cancel"
                onClicked: WhatsApp.unlink()
            }
            BarButton {
                objectName: "useWeb"
                text: "Use the web page instead"
                onClicked: Prefs[client.service + "Web"] = true
            }
        }
    }

    Item {
        anchors.fill: parent
        visible: client.linked

        ListView {
            id: chats

            objectName: "chatList"
            x: 8
            anchors.top: parent.top
            anchors.topMargin: 6
            width: Math.min(340, parent.width * 0.36)
            anchors.bottom: unlinkButton.top
            anchors.bottomMargin: 8
            clip: true
            spacing: 4
            boundsBehavior: Flickable.StopAtBounds
            activeFocusOnTab: true
            model: WhatsApp.chats
            // A new list keeps the highlight on the same chat.
            property string kept
            onCurrentIndexChanged: {
                if (activeFocus && WhatsApp.chats[currentIndex])
                    kept = WhatsApp.chats[currentIndex].id
            }
            onModelChanged: currentIndex = Math.max(0,
                    WhatsApp.chats.findIndex(chat => chat.id === kept))

            Keys.onPressed: event => {
                const chat = WhatsApp.chats[currentIndex]
                if (!chat)
                    return
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                        || event.key === Qt.Key_Right) {
                    if (!event.isAutoRepeat)
                        client.openChat(chat)
                    event.accepted = true
                }
            }

            delegate: Rectangle {
                id: row

                required property var modelData
                required property int index

                objectName: "chat-" + modelData.name
                width: ListView.view.width
                height: 62
                radius: 10
                color: WhatsApp.openChat === modelData.id ? Theme.accentSoft
                       : ListView.isCurrentItem && chats.activeFocus ? Theme.hover : Theme.panel
                border.color: Theme.focus
                border.width: ListView.isCurrentItem && chats.activeFocus ? 3 : 0

                Text {
                    x: 12
                    y: 10
                    width: parent.width - x - time.width - 24
                    elide: Text.ElideRight
                    text: row.modelData.name
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.pixelSize: 16
                    font.bold: row.modelData.unread > 0
                }
                Text {
                    id: time

                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    y: 12
                    text: client.when(row.modelData.time)
                    color: Theme.muted
                    font.pixelSize: 13
                }
                Text {
                    x: 12
                    y: 34
                    width: parent.width - x - (badge.visible ? badge.width + 20 : 10)
                    elide: Text.ElideRight
                    text: (row.modelData.last ?? "").replace(/\s+/g, " ")
                    textFormat: Text.PlainText
                    color: Theme.label
                    font.pixelSize: 15
                }
                Rectangle {
                    id: badge

                    objectName: "chatUnread-" + row.modelData.name
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    y: 32
                    visible: row.modelData.unread > 0
                    width: Math.max(22, number.implicitWidth + 12)
                    height: 22
                    radius: 11
                    color: Theme.accent

                    Text {
                        id: number

                        anchors.centerIn: parent
                        text: row.modelData.unread ?? 0
                        color: Theme.onDark
                        font.pixelSize: 13
                        font.bold: true
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        chats.currentIndex = row.index
                        client.openChat(row.modelData)
                    }
                }
            }
        }
        BarButton {
            id: unlinkButton

            objectName: "unlinkChat"
            x: 8
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 8
            text: "Unlink"
            onClicked: unlinkSheet.ask()
        }
        Text {
            anchors.left: unlinkButton.right
            anchors.leftMargin: 10
            anchors.right: chats.right
            anchors.verticalCenter: unlinkButton.verticalCenter
            elide: Text.ElideRight
            text: WhatsApp.error !== "" ? WhatsApp.error
                  : WhatsApp.state === "connected" ? "" : "Connecting..."
            textFormat: Text.PlainText
            color: Theme.muted
            font.pixelSize: 14
        }

        Rectangle {
            id: pane

            anchors.top: parent.top
            anchors.topMargin: 6
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 8
            anchors.left: chats.right
            anchors.leftMargin: 8
            anchors.right: parent.right
            anchors.rightMargin: 8
            radius: 12
            color: Theme.page

            Text {
                anchors.centerIn: parent
                visible: WhatsApp.openChat === ""
                text: chats.count === 0 ? "No chats have arrived yet." : "Choose a chat."
                color: Theme.muted
                font.pixelSize: 18
            }
            Text {
                id: heading

                objectName: "chatName"
                x: 14
                y: 10
                width: parent.width - 28
                elide: Text.ElideRight
                text: client.chatName(WhatsApp.openChat)
                textFormat: Text.PlainText
                color: Theme.text
                font.pixelSize: 19
                font.bold: true
            }

            ListView {
                id: messages

                // Where to look when the list is new: at what is pointed out,
                // or else at the newest.
                function settle() {
                    const at = WhatsApp.messages.findIndex(message => message.id === client.chosen)
                    forceLayout()
                    if (at >= 0) {
                        currentIndex = at
                        positionViewAtIndex(at, ListView.Center)
                    } else {
                        currentIndex = count - 1
                        positionViewAtEnd()
                    }
                }

                // Moves the highlight by one message.
                function step(by) {
                    const next = currentIndex + by
                    if (next >= count) {
                        client.chosen = ""
                        input.forceActiveFocus()
                        return
                    }
                    currentIndex = Math.max(0, next)
                    client.chosen = WhatsApp.messages[currentIndex]?.id ?? ""
                    positionViewAtIndex(currentIndex, ListView.Contain)
                }

                objectName: "messageList"
                anchors.top: heading.bottom
                anchors.topMargin: 8
                anchors.bottom: compose.top
                anchors.bottomMargin: 8
                x: 10
                width: parent.width - 20
                clip: true
                spacing: 6
                boundsBehavior: Flickable.StopAtBounds
                activeFocusOnTab: true
                model: WhatsApp.messages
                onModelChanged: Qt.callLater(settle)
                onActiveFocusChanged: {
                    if (activeFocus && client.chosen === "" && WhatsApp.messages[currentIndex])
                        client.chosen = WhatsApp.messages[currentIndex].id
                }

                Keys.onPressed: event => {
                    if (event.key === Qt.Key_Up) {
                        step(-1)
                    } else if (event.key === Qt.Key_Down) {
                        step(1)
                    } else if (event.key === Qt.Key_Left) {
                        client.chosen = ""
                        chats.forceActiveFocus()
                    } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                               || event.key === Qt.Key_Space) {
                        // A picture opens, where it can also be put on deck.
                        const message = WhatsApp.messages[currentIndex]
                        if (message && !event.isAutoRepeat) {
                            if (message.kind)
                                client.view(message)
                            else
                                client.toggleDeck(message)
                        }
                    } else {
                        return
                    }
                    event.accepted = true
                }

                delegate: Item {
                    id: line

                    required property var modelData
                    required property int index
                    readonly property bool pointed: client.chosen === modelData.id
                    readonly property bool onDeck:
                            !!Deck.entry("chat", client.service, modelData.id)
                    readonly property string kind: modelData.kind ?? ""
                    // The text, or what is written under a picture.
                    readonly property string said: kind !== "" ? modelData.caption ?? ""
                                                               : modelData.text
                    // The room a picture takes is known before it is here.
                    readonly property real shape: modelData.width && modelData.height
                            ? modelData.width / modelData.height : 4 / 3
                    readonly property real mediaWidth: Math.min(320, width * 0.75 - 24,
                                                                240 * Math.max(0.4, shape))

                    objectName: "message-" + modelData.id
                    width: ListView.view.width
                    height: bubble.height + (pointed ? deck.height + 6 : 0)

                    Rectangle {
                        id: bubble

                        readonly property real most: line.width * 0.75

                        x: line.modelData.mine ? line.width - width : 0
                        width: line.kind !== "" ? line.mediaWidth + 24
                               : Math.min(most, Math.max(words.implicitWidth, footer.implicitWidth,
                                                         sender.visible ? sender.implicitWidth : 0) + 24)
                        height: content.height + 16
                        radius: 14
                        color: line.modelData.mine ? Theme.okSoft : Theme.panel
                        border.color: Theme.focus
                        border.width: line.pointed ? 3 : 0

                        Column {
                            id: content

                            x: 12
                            y: 8
                            width: parent.width - 24
                            spacing: 2

                            Text {
                                id: sender

                                width: parent.width
                                visible: (line.modelData.name ?? "") !== ""
                                elide: Text.ElideRight
                                text: line.modelData.name ?? ""
                                textFormat: Text.PlainText
                                color: Theme.accent
                                font.pixelSize: 13
                                font.bold: true
                            }
                            // Kept clear for the picture, which is on top of
                            // the bubble's own place to click.
                            Item {
                                id: room

                                width: parent.width
                                height: picture.height
                                visible: line.kind !== ""
                            }
                            Text {
                                id: words

                                width: parent.width
                                visible: line.said !== ""
                                wrapMode: Text.Wrap
                                text: line.said
                                textFormat: Text.PlainText
                                color: Theme.text
                                font.pixelSize: 17
                            }
                            Text {
                                id: footer

                                anchors.right: parent.right
                                text: (line.onDeck ? "✓ On Deck   " : "")
                                      + client.when(line.modelData.time)
                                color: Theme.muted
                                font.pixelSize: 12
                            }
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                client.chosen = line.pointed ? "" : line.modelData.id
                                messages.currentIndex = line.index
                                messages.forceActiveFocus()
                            }
                        }
                        Rectangle {
                            id: picture

                            readonly property string file: line.kind !== ""
                                    ? WhatsApp.fileOf(line.modelData) : ""

                            objectName: "picture-" + line.modelData.id
                            x: 12
                            y: content.y + room.y
                            width: line.mediaWidth
                            height: line.kind !== "" ? width / Math.max(0.4, line.shape) : 0
                            visible: line.kind !== ""
                            radius: 8
                            color: Theme.line
                            clip: true

                            // Pictures are fetched when they come into view, GIFs
                            // when they are opened.
                            Component.onCompleted: {
                                if (line.kind === "image" && !WhatsApp.failed[line.modelData.id])
                                    WhatsApp.fetch(line.modelData)
                            }

                            Image {
                                anchors.fill: parent
                                visible: full.status !== Image.Ready
                                source: line.modelData.thumb ?? ""
                                fillMode: Image.PreserveAspectCrop
                            }
                            Image {
                                id: full

                                anchors.fill: parent
                                source: line.kind === "image" && picture.file !== ""
                                        ? folder.urlOf(picture.file) : ""
                                // No more memory than what is shown needs.
                                sourceSize.width: 640
                                fillMode: Image.PreserveAspectCrop
                                asynchronous: true
                            }
                            Rectangle {
                                anchors.centerIn: parent
                                visible: line.kind === "gif"
                                width: play.implicitWidth + 24
                                height: 36
                                radius: 18
                                color: "#c0101828"

                                Text {
                                    id: play

                                    anchors.centerIn: parent
                                    text: "▶  GIF"
                                    color: "white"
                                    font.pixelSize: 16
                                    font.bold: true
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    messages.currentIndex = line.index
                                    client.view(line.modelData)
                                }
                            }
                        }
                    }
                    BarButton {
                        id: deck

                        objectName: "messageDeck-" + line.modelData.id
                        picture: "images/apps/ondeck.svg"
                        x: line.modelData.mine ? line.width - width : 0
                        y: bubble.height + 6
                        visible: line.pointed
                        activeFocusOnTab: false
                        implicitHeight: 40
                        text: line.onDeck ? "Take off deck" : "On Deck"
                        onClicked: {
                            client.toggleDeck(line.modelData)
                            messages.forceActiveFocus()
                        }
                    }
                }
            }

            Item {
                id: compose

                anchors.bottom: parent.bottom
                anchors.bottomMargin: 8
                x: 10
                width: parent.width - 20
                height: 48
                visible: WhatsApp.openChat !== ""

                BarButton {
                    id: pictureButton

                    objectName: "sendPictureButton"
                    anchors.left: parent.left
                    implicitWidth: 100
                    text: "Picture"
                    Keys.onRightPressed: emojiButton.forceActiveFocus()
                    onClicked: pictureSheet.openAt(folder.documentsPath)
                }
                BarButton {
                    id: emojiButton

                    objectName: "emojiButton"
                    anchors.left: pictureButton.right
                    anchors.leftMargin: 6
                    implicitWidth: 56
                    text: "🙂"
                    Keys.onLeftPressed: pictureButton.forceActiveFocus()
                    Keys.onRightPressed: input.forceActiveFocus()
                    onClicked: emojiSheet.ask()
                }
                Field {
                    id: input

                    inputName: "chatInput"
                    anchors.left: emojiButton.right
                    anchors.leftMargin: 8
                    anchors.right: sendButton.left
                    anchors.rightMargin: 8
                    placeholder: "Message"
                    // The arrow comes this far only from the start of the text.
                    Keys.onLeftPressed: emojiButton.forceActiveFocus()
                    // One thing is highlighted at a time.
                    onActiveFocusChanged: {
                        if (activeFocus)
                            client.chosen = ""
                    }
                    onAccepted: client.send()
                    Keys.onUpPressed: {
                        messages.currentIndex = messages.count - 1
                        messages.forceActiveFocus()
                        messages.step(0)
                    }
                }
                BarButton {
                    id: sendButton

                    objectName: "sendChat"
                    anchors.right: parent.right
                    checked: true
                    enabled: input.text.trim() !== ""
                    text: "Send"
                    onClicked: {
                        client.send()
                        input.forceActiveFocus()
                    }
                }
            }
        }
    }

    MediaViewer {
        id: viewer

        objectName: "mediaViewer"
        folderModel: folder
        onDeck: !!message && !!Deck.entry("chat", client.service, message.id)
        onDeckClicked: client.toggleDeck(message)
        onDismissed: client.closeViewer()
    }

    EmojiSheet {
        id: emojiSheet

        objectName: "emojiSheet"
        onPicked: emoji => {
            client.closeSheet(emojiSheet)
            input.insert(emoji)
        }
        onDismissed: client.closeSheet(emojiSheet)
    }

    ImagePicker {
        id: pictureSheet

        folderModel: folder
        title: "Send a picture"
        // A GIF would arrive standing still.
        filters: ["*.png", "*.jpg", "*.jpeg", "*.bmp"]
        onPicked: path => client.askToSend(path)
        onDismissed: client.closeSheet(pictureSheet)
    }

    Sheet {
        id: sendSheet

        property string path
        property string problem

        objectName: "sendSheet"
        title: "Send to " + client.chatName(WhatsApp.openChat)
        panelHeight: 480
        onDismissed: client.closeSheet(sendSheet)

        Image {
            anchors.fill: parent
            anchors.bottomMargin: 116
            source: sendSheet.visible && sendSheet.path !== "" ? folder.urlOf(sendSheet.path) : ""
            sourceSize.width: 960
            autoTransform: true
            fillMode: Image.PreserveAspectFit
            asynchronous: true
        }
        Text {
            anchors.bottom: caption.top
            anchors.bottomMargin: 4
            text: sendSheet.problem
            color: Theme.danger
            font.pixelSize: 14
        }
        Field {
            id: caption

            inputName: "captionInput"
            width: parent.width
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 58
            placeholder: "Text under the picture"
            onAccepted: client.sendPicture()
            KeyNavigation.tab: cancelPicture
            Keys.onDownPressed: confirmPicture.forceActiveFocus()
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: cancelPicture

                objectName: "cancelPicture"
                text: "Cancel"
                KeyNavigation.tab: confirmPicture
                Keys.onRightPressed: confirmPicture.forceActiveFocus()
                Keys.onUpPressed: caption.forceActiveFocus()
                onClicked: client.closeSheet(sendSheet)
            }
            BarButton {
                id: confirmPicture

                objectName: "confirmPicture"
                checked: true
                text: "Send"
                KeyNavigation.tab: caption
                Keys.onLeftPressed: cancelPicture.forceActiveFocus()
                Keys.onUpPressed: caption.forceActiveFocus()
                onClicked: client.sendPicture()
            }
        }
    }

    Sheet {
        id: unlinkSheet

        function ask() {
            visible = true
            keep.forceActiveFocus()
        }

        function close() {
            visible = false
            chats.forceActiveFocus()
        }

        title: "Unlink WhatsApp?"
        panelHeight: 200
        onDismissed: close()

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "The messages kept on this computer are removed. They stay on your phone."
            color: Theme.text
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: keep

                objectName: "keepChat"
                text: "Cancel"
                KeyNavigation.tab: confirm
                Keys.onRightPressed: confirm.forceActiveFocus()
                onClicked: unlinkSheet.close()
            }
            BarButton {
                id: confirm

                objectName: "confirmUnlink"
                text: "Unlink"
                KeyNavigation.tab: keep
                Keys.onLeftPressed: keep.forceActiveFocus()
                onClicked: {
                    unlinkSheet.visible = false
                    WhatsApp.unlink()
                }
            }
        }
    }
}
