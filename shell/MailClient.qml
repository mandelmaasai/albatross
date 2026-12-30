pragma ComponentBehavior: Bound

import QtQuick
import "mail.js" as Mail
import "paths.js" as Paths
import "dates.js" as Dates

// Emails's own view of an email account: the inbox, reading and writing.
FocusScope {
    id: client

    // The account, by its key in Mails. Set once, when the view has been loaded.
    property string service
    // What was chosen in On Deck.
    property var wanted: null
    readonly property bool ready: box.state === "ready"
    readonly property bool opened: box.message.ref !== undefined
    // A star in Gmail, iCloud and Yahoo, a flag in Outlook. What is marked is on deck.
    readonly property bool star: (Mail.find(box.provider)?.mark ?? "star") === "star"
    property bool listed: false

    // The user wants to write a signature, which is done in Settings.
    signal settingsAsked(string block)

    function enter() {
        // A mail was being written when Emails was left.
        if (compose.visible)
            compose.enter()
        else if (ready)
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
        return today ? Qt.formatTime(date, Prefs.clock24 ? "HH:mm" : "h:mm AP")
                     : Dates.format(date, Prefs.dateFormat)
    }

    function reply() {
        const mail = box.message
        const subject = mail.subject.match(/^re:/i) ? mail.subject : "Re: " + mail.subject
        const quote = mail.text.split("\n").map(line => "> " + line).join("\n")
        compose.write(mail.replyTo, subject,
                      "\n\nOn " + Dates.format(mail.date, Prefs.dateFormat)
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
        provider: Mails.find(client.service)?.service ?? ""
        account: client.service
        onStateChanged: {
            const was = client.listed
            client.arrive()
            if (!was && client.listed && client.visible)
                list.forceActiveFocus()
        }
        onBackAsked: SigningIn.backAsked("mail", account)
        onFlaggedChanged: Deck.syncMail(client.service, box.flagged)
        // It may also have been on deck. The mark goes into the trash with it.
        onRemoved: ref => {
            const kept = Deck.entry("mail", client.service, ref)
            if (kept)
                Deck.remove(kept.id, true)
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

    // Taken off in On Deck, where MailWatch tells the service.
    Connections {
        target: Deck

        function onLetGo(account, ref) {
            if (account === client.service)
                box.noteFlagged(ref, false)
        }
    }

    // Signed in to again in Settings.
    Connections {
        target: Mails

        function onRenewed(key) {
            if (key === client.service) {
                client.listed = false
                box.reload()
            }
        }
    }

    // The service may have stopped accepting the old sign-in.
    MailSignIn {
        id: signIn

        anchors.fill: parent
        visible: !client.ready
        focus: visible
        mailBox: box
    }

    Item {
        anchors.fill: parent
        visible: client.ready

        Row {
            id: tools

            x: 12
            y: 6
            spacing: 8

            CreateButton {
                objectName: "newMail"
                picture: "images/editor/compose.svg"
                onClicked: compose.write("", "", "", "")
                Keys.onRightPressed: refreshButton.forceActiveFocus()
                Keys.onDownPressed: list.forceActiveFocus()
            }
            ToolButton {
                id: refreshButton

                objectName: "refreshMail"
                anchors.verticalCenter: parent.verticalCenter
                implicitWidth: 48
                implicitHeight: 48
                icon: "images/editor/refresh.svg"
                onClicked: box.refresh()
                Keys.onDownPressed: list.forceActiveFocus()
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
                    text: client.when(row.modelData.date)
                    color: Theme.muted
                    font.pixelSize: 13
                }
                Image {
                    objectName: "marked-" + row.modelData.subject
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    y: 34
                    visible: row.modelData.flagged === true
                    source: client.star ? "images/badges/star.svg" : "images/badges/flag.svg"
                    sourceSize: Qt.size(18, 18)
                }
                Text {
                    x: 26
                    y: 34
                    width: parent.width - x - (row.modelData.flagged ? 36 : 10)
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
                    // Marked at the service, and so on deck.
                    BarButton {
                        id: deckButton

                        readonly property bool marked: box.message.flagged === true

                        objectName: "mailMark"
                        picture: client.star ? "images/badges/star.svg" : "images/badges/flag.svg"
                        checked: marked
                        enabled: !box.busy
                        text: client.star ? (marked ? "Starred" : "Star")
                                          : (marked ? "Flagged" : "Flag")
                        onClicked: box.setFlagged(box.message.ref, !marked)
                        Keys.onLeftPressed: replyButton.forceActiveFocus()
                        Keys.onRightPressed: trashButton.forceActiveFocus()
                        Keys.onDownPressed: body.forceActiveFocus()
                    }
                    // To the trash of the service, where it can be taken back from.
                    BarButton {
                        id: trashButton

                        objectName: "trashMail"
                        danger: true
                        enabled: !box.busy
                        text: "Remove"
                        onClicked: box.remove(box.message.ref)
                        Keys.onLeftPressed: deckButton.forceActiveFocus()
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
                contentHeight: page.visible ? page.height : words.height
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
                    visible: !page.visible
                    wrapMode: Text.Wrap
                    text: box.message.text ?? ""
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.pixelSize: 17
                }
                // A mail with formatting. The page has been made safe in MailBox: only
                // the pictures that come in the mail are left, so nothing is fetched.
                Text {
                    id: page

                    objectName: "mailPage"
                    width: parent.width
                    visible: (box.message.page ?? "") !== ""
                    wrapMode: Text.Wrap
                    text: visible ? box.fitted(box.message.page, width) : ""
                    textFormat: Text.RichText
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
        // The files that go with it, as {path, name, size}.
        property var files: []
        // What is wrong with the files, or empty.
        property string problem: ""
        readonly property real filesSize: files.reduce((sum, file) => sum + file.size, 0)
        readonly property string signature: Prefs.signature.trim()
        // Spelling, from its button: a column at the right with one misspelt word at a
        // time, as in Inks. The word at hand, as {start, end, word}, or {}.
        property bool spelling: false
        property var misspelt: ({})
        // Where the signature is in the text, or -1.
        readonly property int signedAt: signature === "" ? -1
                : ("\n" + textArea.text + "\n").indexOf("\n" + signature + "\n")

        function enter() {
            const files = attaching.item as AttachSheet
            if (files?.visible)
                files.forceActiveFocus()
            else if (noSignature.visible)
                noSignature.enter()
            else if (toField.text === "")
                toField.forceActiveFocus()
            else
                textArea.forceActiveFocus()
        }

        // Puts the signature where the writing is, on lines of its own: in an answer above
        // what is answered. Pressed again, it is taken away.
        function sign() {
            if (signature === "") {
                noSignature.visible = true
                noSignature.enter()
                return
            }
            if (signedAt >= 0) {
                textArea.remove(signedAt, signedAt + signature.length)
            } else {
                const at = textArea.cursorPosition
                const before = textArea.text.substring(0, at)
                const after = textArea.text.substring(at)
                const above = before === "" || before.endsWith("\n\n") ? ""
                        : before.endsWith("\n") ? "\n" : "\n\n"
                textArea.insert(at, above + signature
                                + (after === "" || after.startsWith("\n") ? "" : "\n"))
                textArea.cursorPosition = at + above.length + signature.length
            }
            textArea.forceActiveFocus()
        }

        function openSpelling(found) {
            spelling = true
            showMisspelt(found ?? Spelling.nextMisspeltIn(textArea.text, textArea.selectionStart))
            speller.start()
        }

        // At a word that was pressed with the right button, or held down.
        function spellAt(position) {
            const found = Spelling.misspeltInAt(textArea.text, position)
            if (found.word)
                openSpelling(found)
        }

        function closeSpelling() {
            if (!spelling)
                return
            spelling = false
            misspelt = ({})
            textArea.forceActiveFocus()
        }

        function showMisspelt(found) {
            misspelt = found ?? ({})
            if (misspelt.word)
                textArea.select(misspelt.start, misspelt.end)
        }

        // Afterwards, the next misspelt word after it.
        function correctMisspelt(text) {
            const start = misspelt.start
            textArea.remove(start, misspelt.end)
            textArea.insert(start, text)
            showMisspelt(Spelling.nextMisspeltIn(textArea.text, start + text.length))
            speller.start()
        }

        function keepMisspelt(always) {
            if (always)
                Spelling.addWord(misspelt.word)
            else
                Spelling.ignore(misspelt.word)
            showMisspelt(Spelling.nextMisspeltIn(textArea.text, misspelt.end))
            speller.start()
        }

        function attach() {
            problem = ""
            attaching.active = true
            const sheet = attaching.item as AttachSheet
            sheet.begin(box.mostAttached - filesSize)
        }

        function addFiles(paths) {
            const all = files.slice()
            for (const path of paths) {
                const size = box.fileSize(path)
                const name = path.substring(path.lastIndexOf("/") + 1)
                if (all.some(file => file.path === path))
                    continue
                if (size < 0)
                    problem = "“" + name + "” could not be read."
                else if (all.reduce((sum, file) => sum + file.size, size) > box.mostAttached)
                    problem = "“" + name + "” is too large. Files can be "
                            + Paths.sizeText(box.mostAttached) + " together."
                else
                    all.push({ path: path, name: name, size: size })
            }
            files = all
        }

        function removeFile(path) {
            problem = ""
            files = files.filter(file => file.path !== path)
            attachButton.forceActiveFocus()
        }

        // Opens the form. A mail that was begun and not sent is still there,
        // unless this one answers another. With the signature for new mail it
        // is put in at once, at the end, or in an answer above what is answered.
        function write(to, subject, text, answered) {
            if (to !== "" || (toField.text === "" && textArea.text === "" && files.length === 0)) {
                forgetFiles()
                toField.text = to
                subjectField.text = subject
                textArea.text = Prefs.signatureNew && signature !== ""
                        ? "\n\n" + signature + text : text
                inReplyTo = answered
                mailSpelling.settle()
            }
            visible = true
            if (toField.text === "") {
                toField.forceActiveFocus()
            } else {
                textArea.forceActiveFocus()
                textArea.cursorPosition = 0
            }
        }

        function forgetFiles() {
            files = []
            problem = ""
            const sheet = attaching.item as AttachSheet
            sheet?.dropCopies()
        }

        function clear() {
            visible = false
            spelling = false
            misspelt = ({})
            forgetFiles()
            toField.text = ""
            subjectField.text = ""
            textArea.text = ""
            inReplyTo = ""
        }

        objectName: "compose"
        title: "Write a mail"
        panelWidth: 760
        panelHeight: 620
        onDismissed: {
            visible = false
            spelling = false
            misspelt = ({})
            list.forceActiveFocus()
        }

        Field {
            id: toField

            inputName: "mailTo"
            width: compose.spelling ? parent.width - speller.width - 12 : parent.width
            placeholder: "To"
        }
        Field {
            id: subjectField

            y: 58
            inputName: "mailSubjectField"
            width: toField.width
            placeholder: "Subject"
        }
        Rectangle {
            y: 116
            width: compose.spelling ? parent.width - speller.width - 12 : parent.width
            height: attached.y - y - 8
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
                    selectionColor: Theme.selection
                    selectedTextColor: Theme.text
                    // The misspelt word at hand stays chosen while Spelling has the keys.
                    persistentSelection: compose.spelling
                    activeFocusOnTab: true
                    color: Theme.text
                    font.pixelSize: 17
                    KeyNavigation.priority: KeyNavigation.BeforeItem
                    KeyNavigation.tab: fileRow.count > 0 ? fileRow.itemAt(0) : attachButton
                    KeyNavigation.backtab: subjectField
                    onCursorRectangleChanged: {
                        const at = cursorRectangle
                        if (at.y < scroll.contentY)
                            scroll.contentY = at.y
                        else if (at.y + at.height > scroll.contentY + scroll.height)
                            scroll.contentY = at.y + at.height - scroll.height
                    }

                    SpellLines {
                        id: mailSpelling

                        field: textArea
                        viewTop: scroll.contentY
                        viewBottom: scroll.contentY + scroll.height
                    }
                    // A misspelt word pressed with the right button, or held down with a
                    // finger, opens Spelling at it.
                    TapHandler {
                        acceptedButtons: Qt.RightButton
                        onTapped: eventPoint => compose.spellAt(textArea.positionAt(eventPoint.position.x,
                                                                                    eventPoint.position.y))
                    }
                    TapHandler {
                        acceptedDevices: PointerDevice.TouchScreen
                        onLongPressed: compose.spellAt(textArea.positionAt(point.position.x, point.position.y))
                    }
                }
            }
        }
        SpellingPanel {
            id: speller

            x: parent.width - width
            width: 280
            height: attached.y - 8
            visible: compose.spelling
            word: compose.misspelt.word ?? ""
            // Four, so that everything fits beside the mail.
            suggestions: compose.misspelt.word ? Spelling.suggest(compose.misspelt.word).slice(0, 4) : []
            onReplaced: text => compose.correctMisspelt(text)
            onAdded: compose.keepMisspelt(true)
            onIgnored: compose.keepMisspelt(false)
            onSkipped: {
                compose.showMisspelt(Spelling.nextMisspeltIn(textArea.text, compose.misspelt.end))
                speller.start()
            }
            onCloseRequested: compose.closeSpelling()
            // A press on Esc closes it, not the mail.
            Keys.onEscapePressed: compose.closeSpelling()
        }
        // The files that go with it. Two rows are seen at once.
        Flickable {
            id: attached

            anchors.bottom: composeNotice.top
            anchors.bottomMargin: 8
            width: parent.width
            height: compose.files.length === 0 ? 0 : Math.min(96, chips.height)
            clip: true
            contentHeight: chips.height
            boundsBehavior: Flickable.StopAtBounds

            Flow {
                id: chips

                width: parent.width
                spacing: 8

                Repeater {
                    id: fileRow

                    model: compose.files

                    delegate: Rectangle {
                        id: chip

                        required property var modelData
                        required property int index

                        objectName: "attached-" + modelData.name
                        width: (chips.width - 8) / 2
                        height: 44
                        radius: 8
                        color: Theme.accentSoft
                        border.color: Theme.focus
                        border.width: activeFocus ? 3 : 0
                        activeFocusOnTab: true
                        onActiveFocusChanged: {
                            if (activeFocus)
                                attached.contentY = Math.max(0, Math.min(y, attached.contentHeight
                                                                            - attached.height))
                        }

                        Keys.onPressed: event => {
                            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                                    || event.key === Qt.Key_Space || event.key === Qt.Key_Delete
                                    || event.key === Qt.Key_Backspace) {
                                if (!event.isAutoRepeat)
                                    compose.removeFile(modelData.path)
                            } else if (event.key === Qt.Key_Left && index > 0) {
                                fileRow.itemAt(index - 1).forceActiveFocus()
                            } else if (event.key === Qt.Key_Right && index < fileRow.count - 1) {
                                fileRow.itemAt(index + 1).forceActiveFocus()
                            } else if (event.key === Qt.Key_Up) {
                                (fileRow.itemAt(index - 2) ?? textArea).forceActiveFocus()
                            } else if (event.key === Qt.Key_Down) {
                                (fileRow.itemAt(index + 2) ?? attachButton).forceActiveFocus()
                            } else {
                                return
                            }
                            event.accepted = true
                        }

                        Image {
                            x: 10
                            anchors.verticalCenter: parent.verticalCenter
                            source: Paths.fileIcon(chip.modelData.name)
                            sourceSize: Qt.size(28, 28)
                        }
                        Text {
                            x: 46
                            width: parent.width - x - fileSize.width - cross.width - 8
                            anchors.verticalCenter: parent.verticalCenter
                            elide: Text.ElideMiddle
                            text: chip.modelData.name
                            textFormat: Text.PlainText
                            color: Theme.text
                            font.pixelSize: 16
                        }
                        Text {
                            id: fileSize

                            anchors.right: cross.left
                            anchors.verticalCenter: parent.verticalCenter
                            text: Paths.sizeText(chip.modelData.size)
                            color: Theme.muted
                            font.pixelSize: 14
                        }
                        // Takes the file out of the mail, not off the computer.
                        Item {
                            id: cross

                            objectName: "detach-" + chip.modelData.name
                            anchors.right: parent.right
                            width: 44
                            height: parent.height

                            Text {
                                anchors.centerIn: parent
                                text: "✕"
                                color: crossArea.containsMouse || chip.activeFocus ? Theme.danger
                                                                                   : Theme.label
                                font.pixelSize: 17
                            }
                            MouseArea {
                                id: crossArea

                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: compose.removeFile(chip.modelData.path)
                            }
                        }
                    }
                }
            }
        }
        Text {
            id: composeNotice

            objectName: "composeNotice"
            anchors.bottom: buttons.top
            anchors.bottomMargin: 8
            width: parent.width
            height: text === "" ? 0 : 22
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            text: compose.problem || box.notice
            textFormat: Text.PlainText
            color: compose.problem !== "" ? Theme.danger : Theme.text
            font.pixelSize: 15
        }
        Row {
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: attachButton

                objectName: "attachFile"
                picture: "images/editor/clip.svg"
                text: "Attach"
                onClicked: compose.attach()
                Keys.onUpPressed: (fileRow.itemAt(fileRow.count - 1) ?? textArea).forceActiveFocus()
                Keys.onRightPressed: signButton.forceActiveFocus()
            }
            BarButton {
                id: signButton

                objectName: "signMail"
                picture: "images/editor/signature.svg"
                checked: compose.signedAt >= 0
                text: "Signature"
                onClicked: compose.sign()
                Keys.onUpPressed: (fileRow.itemAt(fileRow.count - 1) ?? textArea).forceActiveFocus()
                Keys.onLeftPressed: attachButton.forceActiveFocus()
                Keys.onRightPressed: (spellButton.visible ? spellButton : discardButton).forceActiveFocus()
            }
            BarButton {
                id: spellButton

                objectName: "spellMail"
                visible: Spelling.active
                picture: "images/editor/spelling.svg"
                checked: compose.spelling
                text: "Spelling"
                onClicked: compose.spelling ? compose.closeSpelling() : compose.openSpelling()
                Keys.onUpPressed: (fileRow.itemAt(fileRow.count - 1) ?? textArea).forceActiveFocus()
                Keys.onLeftPressed: signButton.forceActiveFocus()
                Keys.onRightPressed: discardButton.forceActiveFocus()
            }
        }
        Row {
            id: buttons

            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: discardButton

                objectName: "discardMail"
                text: "Discard"
                Keys.onUpPressed: textArea.forceActiveFocus()
                Keys.onLeftPressed: (spellButton.visible ? spellButton : signButton).forceActiveFocus()
                Keys.onRightPressed: sendButton.forceActiveFocus()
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
                onClicked: {
                    compose.problem = ""
                    box.send(toField.text, subjectField.text, textArea.text, compose.inReplyTo,
                             compose.files.map(file => file.path))
                }
                Keys.onUpPressed: textArea.forceActiveFocus()
                Keys.onLeftPressed: discardButton.forceActiveFocus()
            }
        }
    }

    // Made the first time that something is attached, and then kept: it has the copies
    // of files from cloud drives until the mail is sent.
    Loader {
        id: attaching

        anchors.fill: parent
        z: 20
        active: false
        sourceComponent: AttachSheet {
            onPicked: paths => {
                compose.addFiles(paths)
                attachButton.forceActiveFocus()
            }
            onDismissed: attachButton.forceActiveFocus()
        }
    }

    Sheet {
        id: noSignature

        function enter() {
            toSettings.forceActiveFocus()
        }

        function close() {
            visible = false
            signButton.forceActiveFocus()
        }

        objectName: "noSignature"
        title: "You have no signature yet"
        panelWidth: 560
        panelHeight: 240
        onDismissed: close()

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Write your sign-off in Settings. This email stays here."
            color: Theme.text
            font.pixelSize: 17
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: notNow

                objectName: "noSignatureCancel"
                text: "Cancel"
                onClicked: noSignature.close()
                Keys.onRightPressed: toSettings.forceActiveFocus()
            }
            BarButton {
                id: toSettings

                objectName: "noSignatureSettings"
                primary: true
                text: "Open Settings"
                onClicked: {
                    noSignature.visible = false
                    client.settingsAsked("Signature")
                }
                Keys.onLeftPressed: notNow.forceActiveFocus()
            }
        }
    }
}
