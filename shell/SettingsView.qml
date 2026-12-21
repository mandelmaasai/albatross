pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import "chats.js" as Chats
import "drives.js" as Drives
import "mail.js" as Mail
import "topics.js" as Topics
import "keyboards.js" as Layouts

// Settings: topics to the left, the choices for the chosen topic to the right.
FocusScope {
    id: settings

    objectName: "settings"

    readonly property var topics: Topics.list(account.currentId !== "", account.role)
    property string topic: topics[0]
    property string wallpaperProblem: ""
    // The disk is measured when Diggy is shown.
    onTopicChanged: {
        page.contentY = 0
        if (topic === "Diggy")
            Storage.refresh()
    }

    signal homeClicked()

    Profiles {
        id: account
    }

    function step(direction) {
        const index = topics.indexOf(topic) + direction
        topic = topics[Math.max(0, Math.min(topics.length - 1, index))]
        page.contentY = 0
    }

    // The item on the page that has this title, a block or a choice, or null.
    function titled(item, wanted) {
        for (const child of item.children) {
            if (!child.visible)
                continue
            if (child.title === wanted)
                return child
            const inner = titled(child, wanted)
            if (inner)
                return inner
        }
        return null
    }

    // The three dots of an account, after its window has closed.
    function accountButton(key) {
        for (let i = 0; i < mailRows.count; ++i) {
            const row = mailRows.itemAt(i)
            if (row?.modelData.key === key) {
                row.menuButton.forceActiveFocus()
                return
            }
        }
        mailButton()
    }

    // Where the keyboard goes when a window about email accounts has closed.
    function mailButton() {
        if (Mails.full)
            topicList.forceActiveFocus()
        else
            addMailButton.forceActiveFocus()
    }

    // Set when a block that was searched for is in view.
    property bool blockShown: false

    // Scrolls to the block with this title, when it was searched for. The page is
    // laid out a moment after the topic changed.
    function showBlock(title) {
        blockShown = false
        if (title === "")
            return
        Qt.callLater(() => {
            const found = titled(pages, title)
            if (!found)
                return
            const top = found.mapToItem(pages, 0, 0).y - 8
            page.contentY = Math.max(0, Math.min(top, page.contentHeight - page.height))
            blockShown = true
        })
    }

    // Moves the keyboard to the first choice on the page, if there is one.
    function enterPage() {
        const next = topicList.nextItemInFocusChain(true)
        if (next && next !== homeButton)
            next.forceActiveFocus()
    }

    Component.onCompleted: topicList.forceActiveFocus()

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape) {
            if (!event.isAutoRepeat)
                homeButton.startClosing()
        } else if (event.key === Qt.Key_Left) {
            topicList.forceActiveFocus()
        } else {
            return
        }
        event.accepted = true
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.page

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    Rectangle {
        id: topBar

        width: parent.width
        height: Theme.barHeight
        color: Theme.panel

        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 2
            color: Theme.line
        }

        Row {
            x: 8
            anchors.verticalCenter: parent.verticalCenter
            spacing: 12

            HomeButton {
                id: homeButton

                objectName: "homeButton"
                onClicked: settings.homeClicked()
            }
            SwitchButton {
                objectName: "switchButton"
                onClicked: Switching.asked()
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "Settings"
                color: Theme.text
                font.pixelSize: 22
                font.bold: true
            }
        }
    }

    Rectangle {
        id: sidebar

        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        // A fifth of the window, but wide enough for the words.
        width: Math.max(170, parent.width * 0.2)
        color: Theme.panel

        Column {
            id: topicList

            objectName: "topicList"
            x: 6
            y: 6
            width: parent.width - 12
            spacing: 4
            activeFocusOnTab: true

            Keys.onPressed: event => {
                if (event.key === Qt.Key_Up)
                    settings.step(-1)
                else if (event.key === Qt.Key_Down)
                    settings.step(1)
                else if (event.key === Qt.Key_Right || event.key === Qt.Key_Return
                         || event.key === Qt.Key_Enter)
                    settings.enterPage()
                else
                    return
                event.accepted = true
            }

            Repeater {
                model: settings.topics

                delegate: Rectangle {
                    id: row

                    required property string modelData
                    readonly property bool current: settings.topic === modelData

                    objectName: "topic-" + modelData
                    width: topicList.width
                    height: 48
                    radius: 8
                    color: current ? Theme.accentSoft : "transparent"
                    border.color: Theme.focus
                    border.width: current && topicList.activeFocus ? 3 : 0

                    // Profile has the picture of the one who is logged in.
                    Image {
                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        visible: row.modelData !== "Profile"
                        source: visible ? Topics.icon(row.modelData) : ""
                        sourceSize: Qt.size(32, 32)
                    }
                    Avatar {
                        objectName: "topicPicture"
                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        visible: row.modelData === "Profile"
                        size: 32
                        name: account.currentName
                        picture: account.currentAvatar
                    }
                    Text {
                        x: 52
                        anchors.verticalCenter: parent.verticalCenter
                        text: row.modelData
                        color: row.current ? Theme.accent : Theme.label
                        font.pixelSize: 18
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            settings.topic = row.modelData
                            page.contentY = 0
                            topicList.forceActiveFocus()
                        }
                    }
                }
            }
        }
    }

    // Keeps the choice that has the keyboard in view.
    readonly property Item focusItem: Window.activeFocusItem
    onFocusItemChanged: {
        let parentItem = focusItem
        while (parentItem && parentItem !== pages)
            parentItem = parentItem.parent
        if (!parentItem)
            return
        const top = focusItem.mapToItem(pages, 0, 0).y
        if (top < page.contentY)
            page.contentY = top
        else if (top + focusItem.height > page.contentY + page.height)
            page.contentY = top + focusItem.height - page.height
    }

    Flickable {
        id: page

        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: sidebar.right
        anchors.right: parent.right
        anchors.margins: 24
        contentHeight: pages.height
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Item {
            id: pages

            width: Math.min(640, parent.width)
            height: childrenRect.height

            // Down and Right go to the next choice on the page, and Up back. What a
            // choice does with them itself comes first.
            Keys.onPressed: event => {
                const forward = event.key === Qt.Key_Down || event.key === Qt.Key_Right
                if (!forward && event.key !== Qt.Key_Up)
                    return
                const next = settings.Window.activeFocusItem.nextItemInFocusChain(forward)
                for (let item = next; item; item = item.parent) {
                    if (item === pages) {
                        next.forceActiveFocus()
                        break
                    }
                }
                event.accepted = true
            }

            ProfileSettings {
                id: profilePage

                width: parent.width
                visible: settings.topic === "Profile"
                profiles: account
                onPictureRequested: avatarSheet.begin()
                onPasswordRequested: passwordSheet.begin()
                onCodeRequested: codeSheet.begin()
                onAddRequested: addProfileSheet.begin()
                onProfileRequested: profile => profileSheet.begin(profile)
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Appearance"

                SettingsBlock {
                    width: parent.width
                    title: "Background"
                    icon: "images/settings/appearance.svg"

                    Options {
                        width: parent.width
                        value: Prefs.wallpaper
                        // "My picture" is there once one has been chosen.
                        choices: [
                            { label: "Aurora", value: "aurora" },
                            { label: "Dawn", value: "dawn" },
                            { label: "Night", value: "night" },
                            { label: "Forest", value: "forest" }
                        ].concat(Prefs.wallpaperFile !== "" ? [{ label: "My picture", value: "custom" }] : [])
                        onChosen: value => Prefs.wallpaper = value
                    }
                    BarButton {
                        id: chooseWallpaper

                        objectName: "chooseWallpaper"
                        text: "Choose a picture from Diggy…"
                        onClicked: wallpaperPicker.openAt(wallpaperFolder.documentsPath)
                    }
                    Text {
                        objectName: "wallpaperProblem"
                        width: parent.width
                        wrapMode: Text.Wrap
                        visible: text !== ""
                        text: settings.wallpaperProblem
                        color: Theme.danger
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Clock"
                    icon: "images/apps/clock.svg"

                    Options {
                        width: parent.width
                        value: Prefs.clock24
                        choices: [
                            { label: "24-hour", value: true },
                            { label: "12-hour", value: false }
                        ]
                        onChosen: value => Prefs.clock24 = value
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Home screen"
                    icon: "images/settings/home.svg"
                    visible: Prefs.iconPlaces !== "{}"

                    BarButton {
                        objectName: "resetIcons"
                        text: "Put the icons back in the ring"
                        onClicked: Prefs.iconPlaces = "{}"
                    }
                }
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Controls"

                SettingsBlock {
                    width: parent.width
                    title: "Mouse"
                    icon: "images/settings/mouse.svg"

                    Toggle {
                        objectName: "toggle-reverseScroll"
                        width: parent.width
                        text: "Scroll the other way"
                        checked: Prefs.reverseScroll
                        onToggled: Prefs.reverseScroll = !Prefs.reverseScroll
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Turn this on if the page moves the wrong way when you scroll. It goes "
                              + "for every program, and for a touchpad too."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        visible: !Scrolling.available
                        text: "This works in the installed Albatross."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Keyboards"
                    icon: "images/settings/keyboard.svg"

                    Toggle {
                        objectName: "toggle-screenKeyboard"
                        width: parent.width
                        text: "Keyboard on the screen, for touch screens"
                        checked: Prefs.screenKeyboard
                        onToggled: Prefs.screenKeyboard = !Prefs.screenKeyboard
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "A button for it shows by the albatross when you search."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                    Options {
                        width: parent.width
                        title: "Language of the keyboard"
                        value: Prefs.keyboard || Keyboards.computer
                        choices: Layouts.all.map(entry => ({ label: entry.name, value: entry.code }))
                        onChosen: value => Prefs.keyboard = value
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "The sign-in screen keeps the keyboard that the computer was set up with."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Diggy"

                SettingsBlock {
                    width: parent.width
                    title: "Cloud drives"
                    icon: "images/apps/diggy.svg"

                    Repeater {
                        model: Drives.list

                        delegate: Toggle {
                            required property var modelData

                            objectName: "toggle-" + modelData.key
                            width: parent.width
                            text: modelData.name
                            icon: modelData.icon
                            checked: Prefs[modelData.key]
                            onToggled: Prefs[modelData.key] = !Prefs[modelData.key]
                        }
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "A drive that is on appears in Diggy, where it shows the service's own web "
                              + "page. Nothing is contacted until you open it there."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Storage"
                    icon: "images/services/harddrive.svg"

                    Row {
                        id: storage

                        objectName: "storage"
                        spacing: 28

                        readonly property var parts: [
                            { name: "Free", key: "free", color: "#d4d4d6" },
                            { name: "Albatross", key: "albatross", color: Theme.night },
                            { name: "Diggy", key: "diggy", color: Theme.aurora },
                            { name: "Apps", key: "apps", color: "#b8692a" }
                        ]

                        function human(bytes) {
                            if (bytes >= 1e9)
                                return (bytes / 1e9).toFixed(1) + " GB"
                            if (bytes >= 1e6)
                                return Math.round(bytes / 1e6) + " MB"
                            return Math.round(bytes / 1e3) + " kB"
                        }

                        // The pie: each part as large as its share of the disk.
                        Canvas {
                            id: pie

                            objectName: "storagePie"
                            width: 190
                            height: 190
                            onPaint: {
                                const c = getContext("2d")
                                c.reset()
                                const total = Storage.total
                                const middle = width / 2
                                if (total <= 0) {
                                    c.fillStyle = "#d4d4d6"
                                    c.beginPath()
                                    c.arc(middle, middle, middle - 2, 0, 2 * Math.PI)
                                    c.fill()
                                    return
                                }
                                let from = -Math.PI / 2
                                for (const part of storage.parts) {
                                    const share = Math.max(0, Storage[part.key]) / total
                                    if (share <= 0)
                                        continue
                                    const to = from + share * 2 * Math.PI
                                    c.fillStyle = part.color
                                    c.beginPath()
                                    c.moveTo(middle, middle)
                                    c.arc(middle, middle, middle - 2, from, to)
                                    c.closePath()
                                    c.fill()
                                    c.strokeStyle = "#ffffff"
                                    c.lineWidth = 2
                                    // A very thin part would else stick out as a
                                    // line on the other side of the middle.
                                    c.lineJoin = "round"
                                    c.stroke()
                                    from = to
                                }
                            }
                            Connections {
                                target: Storage

                                function onChanged() {
                                    pie.requestPaint()
                                }
                            }
                            Component.onCompleted: requestPaint()
                        }

                        Column {
                            anchors.verticalCenter: pie.verticalCenter
                            spacing: 10

                            Text {
                                objectName: "storageTotal"
                                text: Storage.total > 0 ? "Disk: " + storage.human(Storage.total) : "The disk could not be read"
                                color: Theme.text
                                font.pixelSize: 17
                                font.bold: true
                            }
                            Repeater {
                                model: storage.parts

                                delegate: Row {
                                    id: legend

                                    required property var modelData

                                    spacing: 10

                                    Rectangle {
                                        width: 18
                                        height: 18
                                        radius: 4
                                        anchors.verticalCenter: parent.verticalCenter
                                        color: legend.modelData.color
                                    }
                                    Text {
                                        objectName: "storage-" + legend.modelData.key
                                        text: legend.modelData.name + ": " + (Storage.measuring
                                              && legend.modelData.key !== "free"
                                              ? "…" : storage.human(Storage[legend.modelData.key]))
                                        color: Theme.text
                                        font.pixelSize: 16
                                    }
                                }
                            }
                        }
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Albatross is the system and its settings. Diggy is your documents and "
                              + "the other files in the Albatross folder. Apps are those installed from "
                              + "Flathub, with what they need."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Emails"

                SettingsBlock {
                    width: parent.width
                    title: "Email accounts"
                    icon: "images/apps/email.svg"

                    Repeater {
                        id: mailRows

                        model: Mails.list

                        delegate: Rectangle {
                            id: mailRow

                            required property var modelData
                            readonly property alias menuButton: accountMenuButton

                            objectName: "account-" + modelData.name
                            width: parent.width
                            height: 72
                            radius: 12
                            color: Theme.panel
                            border.color: Theme.line
                            border.width: 2

                            MailBox {
                                id: mailRowBox

                                provider: mailRow.modelData.service
                                account: mailRow.modelData.key
                            }
                            Connections {
                                target: Mails

                                function onRenewed(key) {
                                    if (key === mailRow.modelData.key)
                                        mailRowBox.reload()
                                }
                            }
                            ServiceIcon {
                                x: 12
                                anchors.verticalCenter: parent.verticalCenter
                                icon: mailRow.modelData.icon
                                size: 32
                            }
                            Column {
                                x: 56
                                anchors.verticalCenter: parent.verticalCenter
                                width: accountMenuButton.x - x - 12

                                Text {
                                    width: parent.width
                                    elide: Text.ElideRight
                                    text: mailRow.modelData.name
                                    textFormat: Text.PlainText
                                    color: Theme.text
                                    font.pixelSize: 18
                                }
                                Text {
                                    width: parent.width
                                    elide: Text.ElideRight
                                    text: Mail.find(mailRow.modelData.service).name
                                          + (mailRowBox.address !== "" ? ", " + mailRowBox.address : "")
                                    textFormat: Text.PlainText
                                    color: Theme.muted
                                    font.pixelSize: 15
                                }
                            }
                            // Rename, Sign in again and Remove.
                            BarButton {
                                id: accountMenuButton

                                objectName: "accountMenu-" + mailRow.modelData.name
                                anchors.right: parent.right
                                anchors.rightMargin: 12
                                anchors.verticalCenter: parent.verticalCenter
                                width: 72
                                text: "•••"
                                onClicked: mailAccountSheet.begin(mailRow.modelData)
                            }
                        }
                    }
                    BarButton {
                        id: addMailButton

                        objectName: "addMailAccount"
                        enabled: !Mails.full
                        text: "Add Email Account"
                        onClicked: addMailSheet.begin()
                        Keys.onDownPressed: signature.forceActiveFocus()
                    }
                    Text {
                        objectName: "mailHelp"
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: (Mails.full ? "You have " + Mails.most + " accounts, which is the most. "
                                            + "Remove one to add another."
                                          : "Each account has a tab in Emails. You can have up to "
                                            + Mails.most + ".")
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Signature"
                    icon: "images/editor/signature.svg"

                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "What you end your mail with. Press Signature when you write a mail, and "
                              + "it is put there. It is the same for all your accounts."
                        color: Theme.label
                        font.pixelSize: 17
                    }
                    Rectangle {
                        width: parent.width
                        height: Math.max(130, signature.height + 24)
                        radius: 8
                        color: Theme.panel
                        border.color: signature.activeFocus ? Theme.focus : Theme.edge
                        border.width: signature.activeFocus ? 3 : 2

                        Text {
                            anchors.fill: parent
                            anchors.margins: 12
                            visible: signature.text === ""
                            wrapMode: Text.Wrap
                            text: "Your name and phone number, for example"
                            color: Theme.muted
                            font.pixelSize: 17
                        }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.IBeamCursor
                            onClicked: signature.forceActiveFocus()
                        }
                        TextEdit {
                            id: signature

                            objectName: "signatureText"
                            x: 12
                            y: 12
                            width: parent.width - 24
                            wrapMode: TextEdit.Wrap
                            textFormat: TextEdit.PlainText
                            color: Theme.text
                            selectionColor: Theme.selection
                            selectedTextColor: Theme.text
                            selectByMouse: true
                            activeFocusOnTab: true
                            font.pixelSize: 17
                            Component.onCompleted: text = Prefs.signature
                            onTextChanged: Prefs.signature = text
                            // Tab is not a letter here: it goes on.
                            Keys.onTabPressed: nextItemInFocusChain(true).forceActiveFocus()
                            Keys.onBacktabPressed: addMailButton.forceActiveFocus()
                            Keys.onUpPressed: event => {
                                event.accepted = cursorRectangle.y < 4
                                if (event.accepted)
                                    mailButton()
                            }
                        }
                    }
                    Text {
                        width: parent.width
                        text: "It is saved as you write."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Squid"

                SettingsBlock {
                    width: parent.width
                    title: "Chats"
                    icon: "images/apps/squid.svg"

                    Repeater {
                        model: Chats.list

                        delegate: Toggle {
                            required property var modelData

                            objectName: "toggle-" + modelData.key
                            width: parent.width
                            text: modelData.name
                            icon: modelData.icon
                            checked: Prefs[modelData.key]
                            onToggled: Prefs[modelData.key] = !Prefs[modelData.key]
                        }
                    }
                    Toggle {
                        objectName: "toggle-notices"
                        width: parent.width
                        text: "Show new messages on the home screen"
                        checked: Prefs.showUnread
                        onToggled: Prefs.showUnread = !Prefs.showUnread
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Each chat belongs to a company that can collect data when you use it. "
                              + "WhatsApp and Messenger belong to Meta. "
                              + (Prefs.showUnread
                                 ? "The chats that are on connect as soon as Albatross starts, and stay "
                                   + "connected to count new messages. This uses more memory."
                                 : "A chat is not contacted until Squid is opened.")
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
            }

            // What may tell about itself in the corner: each email account and chat
            // that is on, and the app stores.
            Column {
                id: noticesPage

                readonly property var chats: Chats.list.filter(entry => Prefs[entry.key])

                width: parent.width
                spacing: 16
                visible: settings.topic === "Notices"

                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: "A notice comes for a moment in the corner of the screen. Press it to go "
                          + "there. Ctrl and Enter does the same. Choose here what may show one."
                    color: Theme.label
                    font.pixelSize: 17
                }
                SettingsBlock {
                    width: parent.width
                    title: "Emails"
                    icon: "images/apps/email.svg"

                    Repeater {
                        model: Mails.list

                        delegate: Toggle {
                            required property var modelData

                            objectName: "notice-" + modelData.key
                            width: parent.width
                            text: modelData.name
                            icon: modelData.icon
                            checked: Notices.allowed(modelData.key)
                            onToggled: Notices.allow(modelData.key, !checked)
                        }
                    }
                    Text {
                        objectName: "noticeMailHelp"
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: Mails.list.length === 0
                              ? "No email yet. Add an account under Emails."
                              : "Albatross looks for new mail every 5 minutes, also when Emails is "
                                + "closed."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Squid"
                    icon: "images/apps/squid.svg"

                    Repeater {
                        model: noticesPage.chats

                        delegate: Toggle {
                            required property var modelData

                            objectName: "notice-" + modelData.key
                            width: parent.width
                            text: modelData.name
                            icon: modelData.icon
                            checked: Notices.allowed(modelData.key)
                            onToggled: Notices.allow(modelData.key, !checked)
                        }
                    }
                    Text {
                        objectName: "noticeChatHelp"
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: noticesPage.chats.length === 0
                              ? "No chats yet. Add them under Squid."
                              : Prefs.showUnread
                                ? "A new message shows who it is from. Messages in a chat you have "
                                  + "silenced in WhatsApp show nothing."
                                : "Squid can only tell you about new messages while it is open. Turn "
                                  + "on \"Show new messages on the home screen\" under Squid to hear "
                                  + "about them all the time."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    width: parent.width
                    visible: account.role !== "restricted"
                    title: "Apps"
                    icon: "images/apps/software.svg"

                    Toggle {
                        objectName: "notice-flathub"
                        width: parent.width
                        text: "Apps from Flathub"
                        icon: "flathub.svg"
                        checked: Notices.allowed("flathub")
                        onToggled: Notices.allow("flathub", !checked)
                    }
                    Toggle {
                        objectName: "notice-debian"
                        width: parent.width
                        text: "Apps from Debian"
                        icon: "debian.svg"
                        checked: Notices.allowed("debian")
                        onToggled: Notices.allow("debian", !checked)
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Says when an app is ready or removed. Press it to go to Apps. When "
                              + "something goes wrong, you are always told."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
            }

            Column {
                id: searchPage

                readonly property string engine: Prefs.searchEngine === "google" ? "Google"
                                                                                 : "DuckDuckGo"

                width: parent.width
                spacing: 16
                visible: settings.topic === "Search"

                SettingsBlock {
                    width: parent.width
                    title: "Search"
                    icon: "images/settings/search.svg"

                    Toggle {
                        objectName: "toggle-webSearch"
                        width: parent.width
                        text: "Search the internet too"
                        checked: Prefs.webSearch
                        onToggled: Prefs.webSearch = !Prefs.webSearch
                    }
                    Options {
                        width: parent.width
                        visible: Prefs.webSearch
                        title: "Search with"
                        value: searchPage.engine === "Google" ? "google" : "duckduckgo"
                        choices: [
                            { label: "DuckDuckGo", value: "duckduckgo",
                              picture: "images/apps/duckduckgo.png" },
                            { label: "Google", value: "google", picture: "images/services/google.svg" }
                        ]
                        onChosen: value => Prefs.searchEngine = value
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        objectName: "searchExplanation"
                        text: "What you type in the search box is sent to " + searchPage.engine
                              + ", which suggests searches. That also goes for the names of your own "
                              + "files, when you type them. "
                              + (searchPage.engine === "Google"
                                 ? "Google is a company that can collect data when you use it. " : "")
                              + "Turn this off to search only this computer."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "App stores"

                SettingsBlock {
                    width: parent.width
                    title: "Flathub"
                    icon: "images/services/flathub.svg"

                    Toggle {
                        objectName: "toggle-flathub"
                        width: parent.width
                        text: "Get apps from Flathub"
                        checked: Prefs.flathub
                        onToggled: Prefs.flathub = !Prefs.flathub
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Turning on Flathub adds Apps to the home screen. The apps there are made "
                              + "by others, and only reach the files in Diggy. Flathub sees your network "
                              + "address and what you fetch. Nothing is contacted until you search or "
                              + "install. Apps you have installed stay when it is turned off."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Debian packages"
                    icon: "images/services/debian.svg"

                    Toggle {
                        objectName: "toggle-debian"
                        width: parent.width
                        text: "Get apps from Debian"
                        checked: Prefs.debian
                        onToggled: Prefs.debian = !Prefs.debian
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "The apps in Debian's own archive. They are checked and signed by Debian, "
                              + "use the libraries the computer has already, and need less room than "
                              + "Flathub's. But they are not shut in: an app from here can reach every "
                              + "file of the profile that runs it, and it is installed for everybody on "
                              + "the computer. Installing or removing them needs your password. "
                              + "They are older than Flathub's, since Debian keeps its versions. "
                              + "Debian's package servers see your network address and what you fetch. "
                              + "Nothing is contacted until you install or update the lists."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                // Steam is one app from Flathub, with a switch of its own. It is
                // on when Steam is on the computer.
                SettingsBlock {
                    id: steamBlock

                    readonly property string app: "com.valvesoftware.Steam"
                    readonly property bool installed: Flathub.installed.some(found => found.id === app)
                    readonly property bool busy: Flathub.working === app
                    // Added or removed from here, so that what went wrong is told.
                    property bool asked: false

                    width: parent.width
                    visible: Flathub.steamRuns
                    title: "Steam"

                    // Above the switch, so that it is seen when the switch is in view.
                    Text {
                        objectName: "steamNote"
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: steamBlock.busy
                              ? (steamBlock.installed ? "Removing…"
                                 : "Downloading… "
                                   + (Flathub.percent >= 0 ? Flathub.percent + "%. " : "")
                                   + "This takes a while. You can go on using the computer.")
                              : Flathub.working !== "" ? "Wait until the other app is ready."
                              : steamBlock.asked && Flathub.problem !== ""
                                ? "That did not work. Check that you are online and that there is "
                                  + "room on the computer."
                              : steamBlock.installed ? "Steam is on the home screen."
                              : "A shop for games. Nothing is downloaded until you say OK."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                    Toggle {
                        id: steamToggle

                        objectName: "toggle-steam"
                        width: parent.width
                        text: "Get games from Steam"
                        // Already as it is going to be while the work is done.
                        checked: steamBlock.installed !== steamBlock.busy
                        onToggled: {
                            if (Flathub.working === "")
                                steamSheet.begin(steamBlock.installed)
                        }
                    }
                }
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Privacy"

                SettingsBlock {
                    width: parent.width
                    title: "Privacy"
                    icon: "images/settings/privacy.svg"

                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Albatross sends no telemetry and no usage statistics."
                        color: Theme.text
                        font.pixelSize: 17
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "What connects to the internet"
                    icon: "images/settings/internet.svg"

                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "The search box sends what you type to "
                              + (Prefs.searchEngine === "google" ? "Google" : "DuckDuckGo")
                              + ", unless that is turned off under Search.\n\n"
                              + "Web pages, mail, chats and apps that you open connect to the companies behind them.\n\n"
                              + "Flathub, if turned on, is contacted when you search or install.\n\n"
                              + "Debian's package servers, if Debian packages are turned on, are contacted "
                              + "when you install, remove or update the lists.\n\n"
                              + "Under About, Check for updates connects to GitHub, and installing also to "
                              + "Debian. Nothing is looked for until you ask."
                        color: Theme.text
                        font.pixelSize: 17
                    }
                }
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "About"

                SettingsBlock {
                    width: parent.width
                    title: "About"
                    icon: "images/settings/about.svg"

                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Albatross, an early prototype.\n"
                              + "Version " + (Qt.application.version || "unknown") + "\n\n"
                              + "Your documents are in the folder Albatross in your home folder."
                        color: Theme.text
                        font.pixelSize: 17
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Updates"
                    icon: "images/settings/updates.svg"
                    visible: account.role !== "restricted"

                    UpdateSettings {
                        width: parent.width
                        profiles: account
                    }
                }
            }
        }
    }

    // Over the whole of Settings, which the page cannot be.
    SteamSheet {
        id: steamSheet

        onAccepted: removing => {
            steamBlock.asked = true
            if (removing)
                Flathub.remove(steamBlock.app)
            else
                Flathub.install(steamBlock.app)
        }
        onClosed: steamToggle.forceActiveFocus()
    }
    PasswordSheet {
        id: passwordSheet

        profiles: account
        onChanged: profilePage.changed = true
        onClosed: profilePage.focusPassword()
    }
    CodeSheet {
        id: codeSheet

        profiles: account
        onClosed: profilePage.focusCode()
    }
    AddProfileSheet {
        id: addProfileSheet

        profiles: account
        onAdded: name => profilePage.added = name + " is added."
        onClosed: profilePage.focusAdd()
    }
    ProfileSheet {
        id: profileSheet

        profiles: account
        onClosed: profilePage.focusProfile(profileId)
    }
    AddMailSheet {
        id: addMailSheet

        onClosed: mailButton()
    }
    MailAccountSheet {
        id: mailAccountSheet

        onClosed: removed => {
            if (removed)
                mailButton()
            else
                accountButton(mailAccountSheet.account?.key ?? "")
        }
    }
    AvatarSheet {
        id: avatarSheet

        profiles: account
        onClosed: profilePage.focusPicture()
    }
    FolderModel {
        id: wallpaperFolder
    }
    Wallpaper {
        id: wallpaperMaker
    }
    // A picture from Diggy as the background of the home screen.
    ImagePicker {
        id: wallpaperPicker

        objectName: "wallpaperPicker"
        folderModel: wallpaperFolder
        title: "Choose a background"
        // A moving picture would stand still.
        filters: ["*.png", "*.jpg", "*.jpeg", "*.bmp"]
        onPicked: path => {
            const made = wallpaperMaker.fromFile(path)
            settings.wallpaperProblem = made.error ?? ""
            if (made.url) {
                Prefs.wallpaperFile = made.url
                Prefs.wallpaper = "custom"
            }
            wallpaperPicker.visible = false
            chooseWallpaper.forceActiveFocus()
        }
        onDismissed: {
            visible = false
            chooseWallpaper.forceActiveFocus()
        }
    }
}
