pragma ComponentBehavior: Bound

import QtQuick

// Robin Email's own view of a mail service: the inbox, reading and writing.
FocusScope {
    id: client

    // "gmail" or "outlook". Set once, when the view has been loaded.
    property string service
    // What was chosen in On Deck.
    property var wanted: null
    readonly property bool ready: box.state === "ready"
    readonly property bool opened: box.message.ref !== undefined
    property bool listed: false

    function enter() {
        if (ready)
            list.forceActiveFocus()
        else
            signIn.enter()
    }

    function show(item) {
        wanted = item
        arrive()
    }

    // Fetches what is to be seen, once signed in. It asks the box itself, as
    // "ready" may not have been told yet.
    function arrive() {
        if (box.state !== "ready") {
            listed = false
            return
        }
        if (!listed) {
            listed = true
            box.refresh()
        }
        if (wanted) {
            box.open(wanted.ref)
            wanted = null
        }
    }

    function read(ref) {
        replyButton.wanted = true
        box.open(ref)
    }

    function when(date) {
        if (!date || isNaN(date.getTime()))
            return ""
        const today = date.toDateString() === new Date().toDateString()
        return Qt.formatDateTime(date, today ? (Prefs.clock24 ? "HH:mm" : "h:mm AP") : "d MMM")
    }

    function reply() {
        const mail = box.message
        const subject = mail.subject.match(/^re:/i) ? mail.subject : "Re: " + mail.subject
        const quote = mail.text.split("\n").map(line => "> " + line).join("\n")
        compose.write(mail.replyTo, subject,
                      "\n\nOn " + Qt.formatDateTime(mail.date, "d MMM yyyy")
                      + ", " + mail.from + " wrote:\n" + quote, mail.messageId)
    }

    Keys.onEscapePressed: event => {
        if (opened) {
            box.close()
            list.forceActiveFocus()
        }
        // Holding it still closes the app.
        event.accepted = false
    }

    MailBox {
        id: box

        objectName: "mailBox-" + client.service
        provider: client.service
        onStateChanged: {
            const was = client.listed
            client.arrive()
            if (!was && client.listed && client.visible)
                list.forceActiveFocus()
        }
        onSent: {
            compose.clear()
            list.forceActiveFocus()
        }
        onMessageChanged: {
            body.contentY = 0
            if (replyButton.wanted && box.message.ref !== undefined) {
                replyButton.wanted = false
                replyButton.forceActiveFocus()
            }
        }
    }

    SignIn {
        id: signIn

        anchors.fill: parent
        visible: !client.ready
        focus: visible
        heading: client.service === "gmail" ? "Sign in to Gmail" : "Sign in to Outlook"
        explanation: client.service === "gmail"
                ? "Google asks for an app password: a password of its own for this computer. Turn on "
                  + "2-Step Verification, then make one at myaccount.google.com/apppasswords. "
                  + "It is kept on this computer, not encrypted."
                : "Microsoft only lets in apps that are registered. Register one as described in "
                  + "docs/accounts.md and type its Application (client) ID here. The password is "
                  + "then typed on Microsoft's own page."
        registered: box.registered
        startWithOwn: box.clientId !== ""
        registeredExplanation: "You sign in on Microsoft's own page, in the browser. Albatross "
                               + "never sees the password."
        fields: client.service === "gmail"
                ? [{ key: "address", label: "Gmail address" },
                   { key: "password", label: "App password", secret: true }]
                : [{ key: "client", label: "Application (client) ID", value: box.clientId }]
        waiting: box.state === "waiting"
        code: box.code
        codePage: box.codePage
        notice: box.notice
        onSubmitted: values => client.service === "gmail"
                ? box.signInWithPassword(values.address, values.password)
                : box.signIn(values.client ?? "")
        onCancelled: box.cancelSignIn()
        onWebChosen: Prefs[client.service + "Web"] = true
    }

    Item {
        anchors.fill: parent
        visible: client.ready

        Row {
            id: tools

            x: 12
            y: 6
            spacing: 8

            BarButton {
                objectName: "newMail"
                text: "New mail"
                onClicked: compose.write("", "", "", "")
            }
            BarButton {
                objectName: "refreshMail"
                text: "Refresh"
                onClicked: box.refresh()
            }
            BarButton {
                objectName: "signOutMail"
                text: "Sign out"
                onClicked: {
                    box.signOut()
                    signIn.enter()
                }
            }
        }
        Text {
            objectName: "mailNotice"
            anchors.left: tools.right
            anchors.right: parent.right
            anchors.margins: 12
            anchors.verticalCenter: tools.verticalCenter
            horizontalAlignment: Text.AlignRight
            elide: Text.ElideRight
            text: box.busy && box.notice === "" ? "Fetching..." : box.notice || box.address
            textFormat: Text.PlainText
            color: Theme.muted
            font.pixelSize: 15
        }

        ListView {
            id: list

            objectName: "mailList"
            focus: client.ready
            anchors.top: tools.bottom
            anchors.topMargin: 8
            anchors.bottom: parent.bottom
            x: 8
            width: Math.min(400, parent.width * 0.4)
            clip: true
            spacing: 4
            boundsBehavior: Flickable.StopAtBounds
            activeFocusOnTab: true
            model: box.messages
            // A new list starts where the old one was.
            property int kept: 0
            onCurrentIndexChanged: if (currentIndex >= 0 && activeFocus) kept = currentIndex
            onModelChanged: currentIndex = Math.max(0, Math.min(kept, count - 1))

            Keys.onPressed: event => {
                const mail = box.messages[currentIndex]
                if (!mail)
                    return
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                        || event.key === Qt.Key_Right) {
                    if (!event.isAutoRepeat)
                        client.read(mail.ref)
                    event.accepted = true
                }
            }

            delegate: Rectangle {
                id: row

                required property var modelData
                required property int index

                objectName: "mail-" + modelData.subject
                width: ListView.view.width
                height: 62
                radius: 10
                color: box.message.ref === modelData.ref ? Theme.accentSoft
                       : ListView.isCurrentItem && list.activeFocus ? Theme.hover : Theme.panel
                border.color: Theme.focus
                border.width: ListView.isCurrentItem && list.activeFocus ? 3 : 0

                Rectangle {
                    x: 8
                    anchors.verticalCenter: parent.verticalCenter
                    visible: row.modelData.unread
                    width: 10
                    height: 10
                    radius: 5
                    color: Theme.accent
                }
                Text {
                    x: 26
                    y: 10
                    width: parent.width - x - date.width - 24
                    elide: Text.ElideRight
                    text: row.modelData.from
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.pixelSize: 16
                    font.bold: row.modelData.unread
                }
                Text {
                    id: date

                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    y: 12
                    text: (Deck.entry("mail", client.service, row.modelData.ref) ? "✓  " : "")
                          + client.when(row.modelData.date)
                    color: Theme.muted
                    font.pixelSize: 13
                }
                Text {
                    x: 26
                    y: 34
                    width: parent.width - x - 10
                    elide: Text.ElideRight
                    text: row.modelData.subject || "(no subject)"
                    textFormat: Text.PlainText
                    color: Theme.label
                    font.pixelSize: 15
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        list.currentIndex = row.index
                        list.forceActiveFocus()
                        client.read(row.modelData.ref)
                    }
                }
            }
        }

        Rectangle {
            anchors.top: tools.bottom
            anchors.bottom: parent.bottom
            anchors.left: list.right
            anchors.right: parent.right
            anchors.margins: 8
            radius: 12
            color: Theme.panel

            Text {
                anchors.centerIn: parent
                visible: !client.opened
                text: list.count === 0 && !box.busy ? "The inbox is empty." : "Choose a mail."
                color: Theme.muted
                font.pixelSize: 18
            }

            Column {
                id: header

                x: 16
                y: 14
                width: parent.width - 32
                spacing: 6
                visible: client.opened

                Text {
                    objectName: "mailSubject"
                    width: parent.width
                    elide: Text.ElideRight
                    maximumLineCount: 2
                    wrapMode: Text.Wrap
                    text: box.message.subject || "(no subject)"
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.pixelSize: 21
                    font.bold: true
                }
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    text: (box.message.from ?? "") + "   " + client.when(box.message.date)
                    textFormat: Text.PlainText
                    color: Theme.label
                    font.pixelSize: 15
                }
                Row {
                    spacing: 8

                    BarButton {
                        id: replyButton

                        property bool wanted: false

                        objectName: "replyMail"
                        text: "Reply"
                        onClicked: client.reply()
                        Keys.onLeftPressed: list.forceActiveFocus()
                        Keys.onRightPressed: deckButton.forceActiveFocus()
                        Keys.onDownPressed: body.forceActiveFocus()
                    }
                    BarButton {
                        id: deckButton

                        objectName: "mailDeck"
                        picture: "images/apps/ondeck.svg"
                        text: client.opened && Deck.entry("mail", client.service, box.message.ref)
                              ? "Take off deck" : "On Deck"
                        onClicked: Deck.toggle({ kind: "mail", service: client.service,
                                                 ref: box.message.ref,
                                                 title: box.message.subject || "(no subject)" })
                        Keys.onLeftPressed: replyButton.forceActiveFocus()
                        Keys.onDownPressed: body.forceActiveFocus()
                    }
                }
            }
            Flickable {
                id: body

                anchors.top: header.bottom
                anchors.topMargin: 10
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 8
                x: 16
                width: parent.width - 32
                visible: client.opened
                clip: true
                contentHeight: words.height
                boundsBehavior: Flickable.StopAtBounds
                activeFocusOnTab: true

                // The arrows scroll the mail.
                Keys.onDownPressed: contentY = Math.max(0, Math.min(contentHeight - height,
                                                                    contentY + 80))
                Keys.onUpPressed: {
                    if (contentY <= 0)
                        replyButton.forceActiveFocus()
                    else
                        contentY = Math.max(0, contentY - 80)
                }
                Keys.onLeftPressed: list.forceActiveFocus()

                Text {
                    id: words

                    objectName: "mailText"
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: box.message.text ?? ""
                    // Never as a page: nothing may be fetched to show a mail.
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.pixelSize: 17
                }
            }
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: "transparent"
                border.color: Theme.focus
                border.width: body.activeFocus ? 3 : 0
            }
        }
    }

    Sheet {
        id: compose

        property string inReplyTo

        // Opens the form. A mail that was begun and not sent is still there,
        // unless this one answers another.
        function write(to, subject, text, answered) {
            if (to !== "" || (toField.text === "" && textArea.text === "")) {
                toField.text = to
                subjectField.text = subject
                textArea.text = text
                inReplyTo = answered
            }
            visible = true
            if (toField.text === "") {
                toField.forceActiveFocus()
            } else {
                textArea.forceActiveFocus()
                textArea.cursorPosition = 0
            }
        }

        function clear() {
            visible = false
            toField.text = ""
            subjectField.text = ""
            textArea.text = ""
            inReplyTo = ""
        }

        objectName: "compose"
        title: "Write a mail"
        panelWidth: 720
        panelHeight: 560
        onDismissed: {
            visible = false
            list.forceActiveFocus()
        }

        Field {
            id: toField

            inputName: "mailTo"
            width: parent.width
            placeholder: "To"
        }
        Field {
            id: subjectField

            y: 58
            inputName: "mailSubjectField"
            width: parent.width
            placeholder: "Subject"
        }
        Rectangle {
            y: 116
            width: parent.width
            height: parent.height - y - 58
            radius: 8
            color: Theme.panel
            border.color: textArea.activeFocus ? Theme.focus : Theme.edge
            border.width: textArea.activeFocus ? 3 : 2

            Flickable {
                id: scroll

                anchors.fill: parent
                anchors.margins: 12
                clip: true
                contentHeight: textArea.height
                boundsBehavior: Flickable.StopAtBounds

                TextEdit {
                    id: textArea

                    objectName: "mailBody"
                    width: scroll.width
                    height: Math.max(scroll.height, implicitHeight)
                    wrapMode: TextEdit.Wrap
                    textFormat: TextEdit.PlainText
                    selectByMouse: true
                    activeFocusOnTab: true
                    color: Theme.text
                    font.pixelSize: 17
                    KeyNavigation.priority: KeyNavigation.BeforeItem
                    KeyNavigation.tab: sendButton
                    KeyNavigation.backtab: subjectField
                    onCursorRectangleChanged: {
                        const at = cursorRectangle
                        if (at.y < scroll.contentY)
                            scroll.contentY = at.y
                        else if (at.y + at.height > scroll.contentY + scroll.height)
                            scroll.contentY = at.y + at.height - scroll.height
                    }
                }
            }
        }
        Text {
            anchors.left: parent.left
            anchors.right: buttons.left
            anchors.rightMargin: 12
            anchors.verticalCenter: buttons.verticalCenter
            elide: Text.ElideRight
            text: box.notice
            textFormat: Text.PlainText
            color: Theme.text
            font.pixelSize: 15
        }
        Row {
            id: buttons

            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                objectName: "discardMail"
                text: "Discard"
                onClicked: {
                    compose.clear()
                    list.forceActiveFocus()
                }
            }
            BarButton {
                id: sendButton

                objectName: "sendMail"
                enabled: !box.busy
                checked: true
                text: "Send"
                onClicked: box.send(toField.text, subjectField.text, textArea.text,
                                    compose.inReplyTo)
            }
        }
    }
}
