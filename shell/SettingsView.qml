pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import "chats.js" as Chats
import "drives.js" as Drives
import "mail.js" as Mail
import "topics.js" as Topics
import "keyboards.js" as Layouts
import "languages.js" as Languages
import "ports.js" as Ports
import "dates.js" as Dates

// Settings: topics to the left, the choices for the chosen topic to the right.
FocusScope {
    id: settings

    objectName: "settings"

    readonly property var topics: Topics.list(account.currentId !== "", account.role)
    property string topic: topics[0]
    property string wallpaperProblem: ""
    // The disk is measured when Diggy is shown.
    onTopicChanged: {
        scrollToBlock.stop()
        page.contentY = 0
        aimed = -1
        sideRow = -1
        blocks = []
        gatherLater.restart()
        Qt.callLater(keepSideInView)
        topicFade.restart()
        if (topic === "Files and folders")
            Storage.refresh()
        else if (topic === "Regional settings") {
            TimeZones.refresh()
            Spelling.rescan()
        }
        else if (topic === "Apps") {
            Flathub.refresh()
            Packages.refresh()
        }
    }

    // A new topic comes softly, without anything waiting for it.
    NumberAnimation {
        id: topicFade

        target: page
        property: "opacity"
        from: 0
        to: 1
        duration: 220
        easing.type: Easing.OutQuad
    }

    // The clocks of Albatross follow a new time zone at once.
    Connections {
        target: TimeZones

        function onChanged() {
            Date.timeZoneUpdated()
            timePage.now = new Date()
        }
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

    // The blocks of the page that is shown, in order down it, which are listed under its topic
    // at the side; none when the page has only one.
    property var blocks: []
    // The block chosen at the side, until the page is moved otherwise, and where it was then.
    property int aimed: -1
    property real aimedY: 0
    // The block that is shown as current at the side: the one with the keyboard, the one
    // chosen, or else the one at the top of what is in view.
    property int shownBlock: -1
    // The row at the side that the keyboard is on: -1 for the topic, or one of its blocks.
    property int sideRow: -1

    function within(item, outer) {
        for (let up = item; up; up = up.parent) {
            if (up === outer)
                return true
        }
        return false
    }

    function gatherBlocks() {
        const found = []
        const walk = item => {
            for (const child of item.children) {
                if (!child.visible || child.height <= 0)
                    continue
                if (child.settingsBlock === true) {
                    if (child.title !== "")
                        found.push({ item: child, at: child.mapToItem(pages, 0, 0) })
                    continue
                }
                walk(child)
            }
        }
        walk(pages)
        // Side by side, the left one first.
        found.sort((a, b) => Math.round(a.at.y - b.at.y) || a.at.x - b.at.x)
        const list = found.length > 1 ? found.map(entry => entry.item) : []
        if (list.length !== blocks.length || list.some((item, i) => item !== blocks[i]
                                                       || item.title !== blockTitles[i])) {
            blocks = list
            blockTitles = list.map(item => item.title)
            sideRow = Math.min(sideRow, blocks.length - 1)
        }
        followPage()
    }
    // The titles as they were gathered, which may change with what the page says.
    property var blockTitles: []

    // Blocks come and go as the page changes: gathered again a moment after.
    Timer {
        id: gatherLater

        interval: 30
        onTriggered: settings.gatherBlocks()
    }

    function followPage() {
        if (blocks.length === 0) {
            shownBlock = -1
            return
        }
        const focused = Window.activeFocusItem
        for (let i = 0; i < blocks.length; ++i) {
            if (within(focused, blocks[i])) {
                shownBlock = i
                return
            }
        }
        if (aimed >= 0 && aimed < blocks.length) {
            shownBlock = aimed
            return
        }
        // The last whose top is above a third of the way down what is in view.
        const line = page.contentY + page.height / 3
        let at = 0
        for (let i = 0; i < blocks.length; ++i) {
            if (blocks[i].mapToItem(page.contentItem, 0, 0).y <= line)
                at = i
        }
        shownBlock = at
    }

    // Moves the page softly to a block chosen at the side; the first is at the top.
    function goToBlock(index) {
        const block = blocks[index]
        if (!block)
            return
        const top = index === 0 ? 0 : block.mapToItem(page.contentItem, 0, 0).y - 8 - page.padding
        const target = Math.max(0, Math.min(top, page.contentHeight - page.height))
        aimed = index
        aimedY = target
        scrollToBlock.to = target
        scrollToBlock.restart()
        followPage()
    }

    NumberAnimation {
        id: scrollToBlock

        target: page
        property: "contentY"
        duration: 260
        easing.type: Easing.OutCubic
    }

    // The chosen topic, and the block the keyboard is on under it, in view at the side,
    // which moves when it does not all fit.
    function keepSideInView() {
        let row = null
        for (const entry of topicList.children) {
            for (const child of entry.children) {
                if (child.objectName === "topic-" + topic)
                    row = child
            }
        }
        if (!row)
            return
        const top = row.mapToItem(topicList, 0, 0).y + topicList.y - 6
        const below = sideRow >= 0 ? (sideRow + 1) * (sidebar.blockHeight + topicList.spacing) : 0
        const bottom = top + row.height + below + 12
        if (top < sideScroll.contentY)
            sideScroll.contentY = Math.max(0, top)
        else if (bottom > sideScroll.contentY + sideScroll.height)
            sideScroll.contentY = bottom - sideScroll.height
    }
    onSideRowChanged: keepSideInView()

    // Right or Enter at the side, on a block: its first choice. A block with nothing to
    // choose keeps the keyboard at the side, rather than going elsewhere on the page.
    function enterBlock(index) {
        const block = blocks[index]
        let item = topicList
        for (let i = 0; block && i < 1000; ++i) {
            item = item.nextItemInFocusChain(true)
            if (!item || item === topicList)
                break
            if (item.visible && within(item, block)) {
                item.forceActiveFocus()
                return
            }
        }
    }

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
            const top = found.mapToItem(page.contentItem, 0, 0).y - 8 - page.padding
            page.contentY = Math.max(0, Math.min(top, page.contentHeight - page.height))
            blockShown = true
            // A block that is listed at the side is current there.
            gatherBlocks()
            aimed = blocks.indexOf(found)
            aimedY = page.contentY
            followPage()
        })
    }

    // After a window about Bluetooth: Search, or the switch when Bluetooth is off.
    function bluetoothFocus() {
        if (bluetoothSearch.enabled)
            bluetoothSearch.forceActiveFocus()
        else
            bluetoothToggle.forceActiveFocus()
    }

    // Back on a chat's switch in Settings, Squid, after a window about it.
    function focusChat(key) {
        const toggle = chatToggles.itemAt(Chats.list.findIndex(chat => chat.key === key))
        if (toggle)
            toggle.forceActiveFocus()
        else
            topicList.forceActiveFocus()
    }

    // A chat is turned off in Settings, Squid.
    function chatRemoved(key) {
        Prefs[key] = false
        const chat = Chats.list.find(entry => entry.key === key)
        Notices.post({ source: "", icon: chat?.icon ?? "", title: chat?.name ?? "", text: "Removed from Squid." })
    }

    // Moves the keyboard to the first choice on the page, if there is one.
    function enterPage() {
        const next = topicList.nextItemInFocusChain(true)
        if (next && next !== homeButton)
            next.forceActiveFocus()
    }

    Component.onCompleted: {
        topicList.forceActiveFocus()
        gatherLater.start()
    }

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

    // Security Control is darker, under its banner.
    Rectangle {
        id: ground

        anchors.fill: parent
        color: settings.topic === "Security Control" ? Theme.controlPage : Theme.page

        Behavior on color {
            ColorAnimation {
                duration: 220
            }
        }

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

        // The blocks of the chosen topic are listed under it, lower than a topic.
        readonly property int blockHeight: 34
        readonly property int topicHeight: Math.max(36, Math.min(48,
                (height - 12 - settings.blocks.length * (blockHeight + topicList.spacing))
                / settings.topics.length - topicList.spacing))

        // Moves when it does not all fit, as on a small screen.
        Flickable {
            id: sideScroll

            anchors.fill: parent
            contentHeight: topicList.height + 12
            interactive: contentHeight > height
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            Column {
                id: topicList

                objectName: "topicList"
                x: 6
                y: 6
                width: parent.width - 12
                spacing: 4
                activeFocusOnTab: true

                // Up and Down go through the topics, and through the blocks of the chosen one,
                // which moves the page to them. Right or Enter goes into the page, or the block.
                Keys.onPressed: event => {
                    if (event.key === Qt.Key_Up) {
                        if (settings.sideRow > 0) {
                            settings.sideRow -= 1
                            settings.goToBlock(settings.sideRow)
                        } else if (settings.sideRow === 0) {
                            settings.sideRow = -1
                            settings.goToBlock(0)
                        } else {
                            settings.step(-1)
                        }
                    } else if (event.key === Qt.Key_Down) {
                        if (settings.sideRow < settings.blocks.length - 1) {
                            settings.sideRow += 1
                            settings.goToBlock(settings.sideRow)
                        } else {
                            settings.step(1)
                        }
                    } else if (event.key === Qt.Key_Right || event.key === Qt.Key_Return
                               || event.key === Qt.Key_Enter) {
                        if (settings.sideRow >= 0)
                            settings.enterBlock(settings.sideRow)
                        else
                            settings.enterPage()
                    } else {
                        return
                    }
                    event.accepted = true
                }

                Repeater {
                    model: settings.topics

                    delegate: Column {
                        id: topicEntry

                        required property string modelData
                        readonly property bool current: settings.topic === modelData

                        width: topicList.width
                        spacing: topicList.spacing

                        Rectangle {
                            id: row

                            readonly property bool current: topicEntry.current

                            objectName: "topic-" + topicEntry.modelData
                            width: topicList.width
                            // Lower when all the topics would not fit, as on a small screen.
                            height: sidebar.topicHeight
                            // The chosen topic is filled in Spruce Forest, round at the ends.
                            radius: height / 2
                            color: topicEntry.current ? Theme.accent : "transparent"

                            Behavior on color {
                                ColorAnimation {
                                    duration: Theme.quick
                                }
                            }

                            // The ring of the keyboard lies around it, where it is seen.
                            Rectangle {
                                anchors.fill: parent
                                anchors.margins: -4
                                radius: height / 2
                                color: "transparent"
                                border.color: Theme.focus
                                border.width: 3
                                visible: topicEntry.current && topicList.activeFocus
                                         && settings.sideRow < 0
                            }

                            // Profile has the picture of the one who is logged in.
                            Image {
                                x: 10
                                anchors.verticalCenter: parent.verticalCenter
                                visible: topicEntry.modelData !== "Profile"
                                source: visible ? Topics.icon(topicEntry.modelData) : ""
                                sourceSize: Qt.size(32, 32)
                            }
                            Avatar {
                                objectName: "topicPicture"
                                x: 10
                                anchors.verticalCenter: parent.verticalCenter
                                visible: topicEntry.modelData === "Profile"
                                size: 32
                                name: account.currentName
                                picture: account.currentAvatar
                            }
                            Text {
                                x: 52
                                width: parent.width - x - 8
                                anchors.verticalCenter: parent.verticalCenter
                                elide: Text.ElideRight
                                text: topicEntry.modelData
                                color: topicEntry.current ? Theme.onDark : Theme.label
                                font.pixelSize: 18
                                font.weight: topicEntry.current ? Font.Medium : Font.Normal
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    settings.topic = topicEntry.modelData
                                    settings.sideRow = -1
                                    settings.aimed = -1
                                    scrollToBlock.stop()
                                    page.contentY = 0
                                    topicList.forceActiveFocus()
                                }
                            }
                        }

                        // The blocks of the chosen topic, opening softly under it.
                        Column {
                            width: topicList.width
                            height: topicEntry.current ? implicitHeight : 0
                            spacing: topicList.spacing
                            clip: true
                            visible: height > 0

                            Behavior on height {
                                NumberAnimation {
                                    duration: 200
                                    easing.type: Easing.OutQuad
                                }
                            }

                            Repeater {
                                model: topicEntry.current ? settings.blocks : []

                                Rectangle {
                                    id: blockRow

                                    required property var modelData
                                    required property int index
                                    readonly property bool shown: settings.shownBlock === index

                                    objectName: "topicBlock-" + modelData.title
                                    width: topicList.width
                                    height: sidebar.blockHeight
                                    radius: 8
                                    color: blockHover.hovered ? Theme.hover : "transparent"
                                    border.color: Theme.focus
                                    border.width: topicList.activeFocus && settings.sideRow === index
                                                  ? 3 : 0

                                    // Where on the page one is.
                                    Rectangle {
                                        x: 40
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 3
                                        height: parent.height - 14
                                        radius: 1.5
                                        color: blockRow.shown ? Theme.accent : Theme.line
                                    }
                                    Text {
                                        x: 52
                                        width: parent.width - x - 8
                                        anchors.verticalCenter: parent.verticalCenter
                                        elide: Text.ElideRight
                                        textFormat: Text.PlainText
                                        text: blockRow.modelData.title
                                        color: blockRow.shown ? Theme.accent : Theme.muted
                                        font.pixelSize: 15
                                        font.weight: blockRow.shown ? Font.Medium : Font.Normal
                                    }
                                    HoverHandler {
                                        id: blockHover

                                        cursorShape: Qt.PointingHandCursor
                                    }
                                    TapHandler {
                                        onTapped: {
                                            settings.sideRow = blockRow.index
                                            settings.goToBlock(blockRow.index)
                                            topicList.forceActiveFocus()
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Keeps the choice that has the keyboard in view.
    readonly property Item focusItem: Window.activeFocusItem
    onFocusItemChanged: {
        followPage()
        let parentItem = focusItem
        while (parentItem && parentItem !== pages)
            parentItem = parentItem.parent
        if (!parentItem)
            return
        // With room around it, as the page has at the top.
        const top = focusItem.mapToItem(page.contentItem, 0, 0).y - page.padding
        const bottom = top + focusItem.height + 2 * page.padding
        if (top < page.contentY)
            page.contentY = Math.max(0, top)
        else if (bottom > page.contentY + page.height)
            page.contentY = bottom - page.height
    }

    Flickable {
        id: page

        objectName: "settingsPage"

        // The room around the page, and around the banners of About and Security Control.
        readonly property int padding: 24

        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: sidebar.right
        anchors.right: parent.right
        contentWidth: width
        contentHeight: pages.y + pages.height + padding
        // Moved by the wheel, a finger or the keyboard, it is no longer at the chosen block.
        onContentYChanged: {
            if (settings.aimed >= 0 && !scrollToBlock.running
                    && Math.abs(contentY - settings.aimedY) > 2)
                settings.aimed = -1
            settings.followPage()
        }
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        // About begins with the aurora, a card as wide as the page, with the bird and
        // the name on it. It moves with the page.
        Item {
            id: aboutBanner

            objectName: "aboutBanner"
            visible: settings.topic === "About"
            x: page.padding
            y: page.padding
            // As wide as the cards under it.
            width: Math.min(1000, page.width - 2 * page.padding)
            height: Math.round(Math.max(150, Math.min(240, width * 0.24)))
            clip: true

            Image {
                anchors.fill: parent
                source: "images/background-aurora.jpg"
                sourceSize.width: 1360
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
            }
            // Darker, so that the name stands out.
            Rectangle {
                anchors.fill: parent
                color: "#4d000000"
            }
            Image {
                objectName: "aboutLogo"
                anchors.centerIn: parent
                width: Math.min(320, parent.width * 0.48)
                height: width * 180 / 699
                source: "images/logo-white.svg"
                sourceSize: Qt.size(2 * width, 2 * height)
                fillMode: Image.PreserveAspectFit
                smooth: true
            }
            CornerCaps {
                color: ground.color
            }
        }

        // Security Control begins with the albatross over the sea, a card as About has
        // with the aurora, and its name in the colour of Pine.
        Item {
            id: securityBanner

            objectName: "securityBanner"
            visible: settings.topic === "Security Control"
            x: page.padding
            y: page.padding
            width: page.width - 2 * page.padding
            height: Math.round(Math.max(150, Math.min(240, width * 0.24)))
            clip: true

            Image {
                anchors.fill: parent
                source: "images/security-banner.jpg"
                sourceSize.width: 1600
                fillMode: Image.PreserveAspectCrop
                // The bird is a little above the middle.
                verticalAlignment: Image.AlignTop
                asynchronous: true
            }
            // Darker on the left, where the name is, so that it stands out.
            Rectangle {
                anchors.fill: parent
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: "#a6000000" }
                    GradientStop { position: 0.55; color: "#33000000" }
                    GradientStop { position: 1.0; color: "#00000000" }
                }
            }
            Text {
                objectName: "securityTitle"
                x: 32
                anchors.verticalCenter: parent.verticalCenter
                text: "Security Control"
                color: Theme.pine
                font.pixelSize: Math.round(Math.max(34, Math.min(52, securityBanner.width * 0.05)))
                font.weight: Font.Bold
                style: Text.Raised
                styleColor: "#66000000"
            }
            CornerCaps {
                color: ground.color
            }
        }

        Item {
            id: pages

            x: page.padding
            y: settings.topic === "About" ? aboutBanner.y + aboutBanner.height + page.padding
             : settings.topic === "Security Control"
               ? securityBanner.y + securityBanner.height + page.padding
             : page.padding
            // About has two cards side by side, and room for them.
            // Security Control fills the width, as its banner does.
            width: settings.topic === "Security Control" ? page.width - 2 * page.padding
                 : Math.min(settings.topic === "About" ? 1000 : 640, page.width - 2 * page.padding)
            height: childrenRect.height
            onHeightChanged: gatherLater.restart()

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

            SecurityControl {
                id: securityControl

                width: parent.width
                visible: settings.topic === "Security Control"
                profiles: account
                onProfilesRequested: {
                    settings.topic = "Profile"
                    settings.showBlock("Profiles on this computer")
                }
                onUpdatesRequested: block => {
                    settings.topic = "About"
                    settings.showBlock(block)
                }
                // Back on its row when the window closes.
                onDiskRequested: {
                    diskSheet.back = () => securityControl.focusAction("disk")
                    diskSheet.begin()
                }
                // In Devices, where the window comes back to the screen's box.
                onScreenRequested: {
                    settings.topic = "Devices"
                    deviceSheet.begin("screen")
                }
                onRuleRequested: direction => firewallSheet.begin(direction)
                onFirewallOffRequested: firewallOffSheet.ask()
                // Down to the firewall's block, on its switch.
                onFirewallRequested: {
                    settings.showBlock("Firewall")
                    securityControl.focusFirewall()
                }
                onChangeRequested: (index, rule) => firewallSheet.beginChange(index, rule)
                onEverythingRequested: {
                    firewallPasswordSheet.back = () => securityControl.focusArrow("out")
                    firewallPasswordSheet.begin("Outgoing: allow all outgoing traffic",
                                                password => Firewall.letEverythingOut(password))
                }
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
                onEncryptRequested: profileSheet.begin(profilePage.own)
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Appearance"

                SettingsBlock {
                    width: parent.width
                    title: "Background"
                    icon: "images/settings/appearance.svg"

                    // The four that come with Albatross, and one of the user's own.
                    Flow {
                        width: parent.width
                        spacing: 12

                        Repeater {
                            model: [
                                { label: "Aurora", value: "aurora", file: "background-aurora.jpg" },
                                { label: "Dawn", value: "dawn", file: "background-dawn.svg" },
                                { label: "Night", value: "night", file: "background-night.svg" },
                                { label: "Forest", value: "forest", file: "background-forest.svg" }
                            ]

                            delegate: PictureChoice {
                                required property var modelData

                                objectName: "choice-" + modelData.value
                                text: modelData.label
                                source: "images/" + modelData.file
                                checked: Prefs.wallpaper === modelData.value
                                onClicked: Prefs.wallpaper = modelData.value
                            }
                        }
                        // Empty until a picture has been chosen: pressing it then looks
                        // for one in the files.
                        PictureChoice {
                            id: customWallpaper

                            objectName: "choice-custom"
                            text: Prefs.wallpaperFile !== "" ? "Your picture" : "Choose a picture"
                            source: Prefs.wallpaperFile
                            checked: Prefs.wallpaper === "custom"
                            onClicked: {
                                if (Prefs.wallpaperFile !== "")
                                    Prefs.wallpaper = "custom"
                                else
                                    wallpaperPicker.openAt(wallpaperFolder.documentsPath)
                            }

                            Rectangle {
                                anchors.centerIn: parent
                                visible: Prefs.wallpaperFile === ""
                                width: 52
                                height: 52
                                radius: 26
                                color: Theme.accent

                                Image {
                                    anchors.centerIn: parent
                                    source: "images/glyphs/camera.svg"
                                    sourceSize: Qt.size(26 * Pixels.stage, 26 * Pixels.stage)
                                    width: 26
                                    height: 26
                                }
                            }
                        }
                    }
                    LinkButton {
                        objectName: "chooseWallpaper"
                        visible: Prefs.wallpaperFile !== ""
                        text: "Choose another picture…"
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
                    id: arrangeBlock

                    width: parent.width
                    title: "Arrange icons"
                    icon: "images/settings/home.svg"

                    // What is chosen here, which Save puts on the home screen. Icons that
                    // have been moved by hand go back in their places too.
                    property string layout: Prefs.iconLayout
                    readonly property bool changed: layout !== Prefs.iconLayout || Prefs.iconPlaces !== "{}"
                    readonly property var icons: window.apps ?? []

                    Row {
                        spacing: 24

                        // The home screen in small, as it will look.
                        Rectangle {
                            id: preview

                            objectName: "layoutPreview"
                            width: 280
                            height: 160
                            radius: 8
                            clip: true
                            color: Theme.aurora

                            readonly property real middleX: width / 2
                            readonly property real middleY: 64

                            function spot(i) {
                                const count = arrangeBlock.icons.length
                                if (arrangeBlock.layout === "rows") {
                                    const first = Math.ceil(count / 2)
                                    const second = i >= first
                                    const inRow = second ? count - first : first
                                    const column = second ? i - first : i
                                    const gap = Math.min(30, 240 / Math.max(1, first))
                                    return Qt.point(middleX + (column - (inRow - 1) / 2) * gap,
                                                    middleY + (second ? 17 : -17))
                                }
                                const angle = Math.PI / count + 2 * Math.PI * i / count
                                return Qt.point(middleX + 100 * Math.sin(angle),
                                                middleY - 50 * Math.cos(angle))
                            }

                            Image {
                                anchors.fill: parent
                                source: "images/background-aurora.jpg"
                                sourceSize: Qt.size(width * Pixels.stage, height * Pixels.stage)
                                fillMode: Image.PreserveAspectCrop
                                opacity: 0.8
                            }
                            // The half circle at the foot, with the bird.
                            Rectangle {
                                x: preview.middleX - 28
                                y: preview.height - 28
                                width: 56
                                height: 56
                                radius: 28
                                color: Theme.night
                            }
                            Repeater {
                                model: arrangeBlock.icons

                                delegate: Rectangle {
                                    required property var modelData
                                    required property int index

                                    readonly property point at: preview.spot(index)

                                    x: at.x - width / 2
                                    y: at.y - height / 2
                                    width: 22
                                    height: 22
                                    radius: 11
                                    color: modelData.tint ?? Theme.panel

                                    Behavior on x { NumberAnimation { duration: 300; easing.type: Easing.InOutQuad } }
                                    Behavior on y { NumberAnimation { duration: 300; easing.type: Easing.InOutQuad } }

                                    Image {
                                        anchors.centerIn: parent
                                        visible: source !== ""
                                        source: modelData.picture ? modelData.picture
                                                : modelData.icon && modelData.icon !== "clock"
                                                ? "images/apps/" + modelData.icon : ""
                                        width: 18
                                        height: 18
                                        sourceSize: Qt.size(18 * Pixels.stage, 18 * Pixels.stage)
                                        fillMode: Image.PreserveAspectFit
                                    }
                                }
                            }
                        }
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 12

                            BarButton {
                                objectName: "layout-circle"
                                width: 170
                                text: "Circle"
                                checked: arrangeBlock.layout === "circle"
                                onClicked: arrangeBlock.layout = "circle"
                            }
                            BarButton {
                                objectName: "layout-rows"
                                width: 170
                                text: "Two rows"
                                checked: arrangeBlock.layout === "rows"
                                onClicked: arrangeBlock.layout = "rows"
                            }
                        }
                    }
                    BarButton {
                        objectName: "saveLayout"
                        text: "Save"
                        primary: enabled
                        enabled: arrangeBlock.changed
                        onClicked: {
                            Prefs.iconLayout = arrangeBlock.layout
                            Prefs.iconPlaces = "{}"
                            Notices.post({ source: "", picture: "images/settings/home.svg",
                                           title: "Home screen",
                                           text: arrangeBlock.layout === "rows"
                                                 ? "The icons are now in two rows."
                                                 : "The icons are now in a circle." })
                        }
                    }
                }
            }

            // The devices, as boxes that show how each is set; each opens a window.
            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Devices"

                SettingsBlock {
                    objectName: "devicesBlock"
                    width: parent.width
                    title: "Devices"
                    icon: "images/settings/devices.svg"

                    DeviceBoxes {
                        id: deviceBoxes

                        objectName: "deviceBoxes"
                        width: parent.width
                        page: pages
                        onChosen: device => deviceSheet.begin(device)
                    }
                }
            }

            // The screens that are connected, and what they show.
            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Display"

                SettingsBlock {
                    objectName: "displayBlock"
                    width: parent.width
                    title: "External screen"
                    icon: "images/settings/display.svg"

                    DisplaySettings {
                        width: parent.width
                    }
                }
            }

            // Bluetooth, the same for every profile: on or off, Search, and the
            // devices paired with the computer, the connected first.
            Column {
                id: bluetoothPage

                width: parent.width
                spacing: 16
                visible: settings.topic === "Bluetooth"

                // Looked at every few seconds while shown, so that a device that is
                // turned on shows as connected.
                Binding {
                    target: Bluetooth
                    property: "watching"
                    value: bluetoothPage.visible && settings.visible
                }
                // A Binding is not undone when Settings is closed and made away with.
                Component.onDestruction: Bluetooth.watching = false

                SettingsBlock {
                    objectName: "bluetoothBlock"
                    width: parent.width
                    title: "Bluetooth"
                    icon: "images/settings/bluetooth.svg"

                    Text {
                        objectName: "bluetoothMissing"
                        visible: !Bluetooth.present
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "This computer has no Bluetooth, or it could not be reached."
                        color: Theme.muted
                        font.pixelSize: 16
                    }
                    Toggle {
                        id: bluetoothToggle

                        objectName: "toggle-bluetooth"
                        visible: Bluetooth.present
                        width: parent.width
                        text: "Bluetooth"
                        checked: Bluetooth.powered
                        onToggled: Bluetooth.setPowered(!Bluetooth.powered)
                    }
                    BarButton {
                        id: bluetoothSearch

                        objectName: "bluetoothSearch"
                        visible: Bluetooth.present
                        enabled: Bluetooth.powered
                        text: "Search"
                        onClicked: bluetoothSheet.open()
                    }
                    Text {
                        objectName: "bluetoothTrouble"
                        width: parent.width
                        wrapMode: Text.Wrap
                        visible: text !== "" && !bluetoothSheet.visible
                        textFormat: Text.PlainText
                        text: Bluetooth.problem
                        color: Theme.danger
                        font.pixelSize: 16
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        visible: Bluetooth.present
                        text: Bluetooth.powered
                              ? "Search finds devices nearby, such as a game controller, headphones or a "
                                + "keyboard, to pair with this computer."
                              : "Bluetooth is off. Turn it on to search for devices and to use those paired."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    objectName: "pairedBlock"
                    visible: Bluetooth.present
                    width: parent.width
                    title: "Paired devices"
                    icon: "images/settings/bluetooth.svg"

                    Text {
                        objectName: "pairedNone"
                        visible: Bluetooth.paired.length === 0
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "No devices yet. Press Search to find one nearby."
                        color: Theme.muted
                        font.pixelSize: 16
                    }
                    Repeater {
                        model: Bluetooth.paired

                        delegate: Rectangle {
                            id: pairedRow

                            required property var modelData
                            readonly property bool busy: Bluetooth.working === modelData.address

                            objectName: "paired-" + modelData.address
                            width: parent.width
                            height: 68
                            radius: 12
                            color: Theme.panel
                            border.color: Theme.line
                            border.width: 2

                            Image {
                                id: pairedPicture

                                x: 12
                                anchors.verticalCenter: parent.verticalCenter
                                width: 40
                                height: 40
                                source: bluetoothSheet.picture(pairedRow.modelData.kind)
                                sourceSize: Qt.size(40 * Pixels.stage, 40 * Pixels.stage)
                            }
                            Column {
                                anchors.left: pairedPicture.right
                                anchors.leftMargin: 14
                                anchors.right: pairedLinks.left
                                anchors.rightMargin: 8
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 2

                                Text {
                                    width: parent.width
                                    elide: Text.ElideRight
                                    textFormat: Text.PlainText
                                    text: pairedRow.modelData.name
                                    color: Theme.text
                                    font.pixelSize: 17
                                }
                                Text {
                                    objectName: "pairedState-" + pairedRow.modelData.address
                                    text: pairedRow.busy ? "Wait…"
                                          : pairedRow.modelData.connected ? "Connected" : "Not connected"
                                    color: pairedRow.modelData.connected && !pairedRow.busy ? Theme.ok : Theme.muted
                                    font.pixelSize: 15
                                    font.bold: pairedRow.modelData.connected
                                }
                            }
                            Row {
                                id: pairedLinks

                                anchors.right: parent.right
                                anchors.rightMargin: 8
                                anchors.verticalCenter: parent.verticalCenter

                                LinkButton {
                                    objectName: "connect-" + pairedRow.modelData.address
                                    visible: Bluetooth.powered
                                    text: pairedRow.modelData.connected ? "Disconnect" : "Connect"
                                    onClicked: {
                                        if (pairedRow.modelData.connected)
                                            Bluetooth.disconnectFrom(pairedRow.modelData.address)
                                        else
                                            Bluetooth.connectTo(pairedRow.modelData.address)
                                    }
                                }
                                LinkButton {
                                    objectName: "remove-" + pairedRow.modelData.address
                                    danger: true
                                    text: "Remove"
                                    onClicked: forgetSheet.ask(pairedRow.modelData)
                                }
                            }
                        }
                    }
                }
            }

            // The time zone and the clock are the same for every profile on the computer;
            // the keyboard, the spell check and how time and dates are written are the
            // profile's own.
            Column {
                id: timePage

                property date now: new Date()
                // What is suggested for the country of the time zone, where it would change
                // something and was not turned down for this zone with Not now.
                readonly property var suggestion: Languages.suggestion(TimeZones.countryOf(TimeZones.zone))
                readonly property var spellChosen: Languages.chosen(Prefs.spellLanguages)
                readonly property bool keyboardSuggested: suggestion.keyboard !== ""
                    && suggestion.keyboard !== (Prefs.keyboard || Keyboards.computer)
                readonly property bool spellSuggested: Spelling.available && suggestion.spell !== ""
                    && !spellChosen.includes(suggestion.spell)
                readonly property bool suggesting: (keyboardSuggested || spellSuggested)
                    && Prefs.regionDeclined !== TimeZones.zone

                function suggestionText() {
                    const keyboard = Layouts.find(suggestion.keyboard).name
                    const spell = Languages.find(suggestion.spell).name
                    if (keyboardSuggested && spellSuggested)
                        return keyboard === spell ? keyboard + " keyboard and spell check."
                                                  : keyboard + " keyboard and " + spell + " spell check."
                    return keyboardSuggested ? keyboard + " keyboard." : spell + " spell check."
                }

                function useSuggestions() {
                    if (keyboardSuggested)
                        Prefs.keyboard = suggestion.keyboard
                    if (spellSuggested && Spelling.dictionaryFor(suggestion.spell) === "") {
                        // The highlight is in the window, and comes back to Add… after it.
                        spellLanguageSheet.download(suggestion.spell)
                        return
                    }
                    if (spellSuggested)
                        Prefs.spellLanguages = Languages.keep(spellChosen.concat([suggestion.spell]))
                    chooseZoneButton.forceActiveFocus()
                }

                function removeSpell(code) {
                    const index = spellChosen.indexOf(code)
                    Prefs.spellLanguages = Languages.keep(spellChosen.filter(other => other !== code))
                    // The highlight goes on to the one after it, or to Add….
                    Qt.callLater(() => {
                        const next = spellChips.itemAt(Math.min(index, spellChips.count - 1))
                        ;(next ? next.removeButton : addSpellButton).forceActiveFocus()
                    })
                }

                width: parent.width
                spacing: 16
                visible: settings.topic === "Regional settings"

                Timer {
                    interval: 2000
                    running: timePage.visible
                    repeat: true
                    onTriggered: timePage.now = new Date()
                }

                SettingsBlock {
                    width: parent.width
                    title: "Time zone"
                    icon: "images/settings/regional-settings.svg"

                    Text {
                        objectName: "timeZoneName"
                        width: parent.width
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        text: TimeZones.placeName(TimeZones.zone)
                        color: Theme.text
                        font.pixelSize: 20
                        font.bold: true
                    }
                    Text {
                        objectName: "timeNow"
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "It is " + (Prefs.clock24 ? Qt.formatTime(timePage.now, "HH:mm")
                                                        : Qt.formatTime(timePage.now, "h:mm AP"))
                              + " on " + timePage.now.toLocaleDateString(Qt.locale("en_GB"), "dddd")
                              + " " + Dates.format(timePage.now, Prefs.dateFormat) + "."
                        color: Theme.label
                        font.pixelSize: 17
                    }
                    BarButton {
                        id: chooseZoneButton

                        objectName: "chooseTimeZone"
                        enabled: TimeZones.available
                        text: "Choose another time zone…"
                        onClicked: timeZoneSheet.begin()
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        visible: !TimeZones.available
                        text: "This works in the installed Albatross."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                    // A keyboard and spell check for the country of the time zone.
                    Rectangle {
                        objectName: "regionSuggestion"
                        visible: timePage.suggesting
                        width: parent.width
                        height: suggestionColumn.height + 32
                        radius: 16
                        color: Theme.accentSoft

                        Column {
                            id: suggestionColumn

                            x: 16
                            y: 16
                            width: parent.width - 32
                            spacing: 12

                            Text {
                                objectName: "regionSuggestionText"
                                width: parent.width
                                wrapMode: Text.Wrap
                                text: "Suggested for your region: " + timePage.suggestionText()
                                color: Theme.text
                                font.pixelSize: 17
                            }
                            Row {
                                spacing: 8

                                BarButton {
                                    objectName: "useSuggestions"
                                    primary: true
                                    text: "Use suggestions"
                                    onClicked: timePage.useSuggestions()
                                }
                                BarButton {
                                    objectName: "declineSuggestions"
                                    text: "Not now"
                                    onClicked: {
                                        Prefs.regionDeclined = TimeZones.zone
                                        chooseZoneButton.forceActiveFocus()
                                    }
                                }
                            }
                        }
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Keyboard"
                    icon: "images/settings/keyboard.svg"

                    Options {
                        objectName: "regionKeyboard"
                        prefix: "layout-"
                        width: parent.width
                        title: "Layout"
                        value: Prefs.keyboard || Keyboards.computer
                        choices: Layouts.all.map(entry => ({ label: entry.flag + "  " + entry.name, value: entry.code }))
                        onChosen: value => Prefs.keyboard = value
                    }
                    TouchKeyboardToggle {
                        objectName: "regionScreenKeyboard"
                        width: parent.width
                        checked: Prefs.screenKeyboard
                        onToggled: Prefs.screenKeyboard = !Prefs.screenKeyboard
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "A keyboard on the screen, for a touch screen. The sign-in screen keeps "
                              + "the keyboard that the computer was set up with."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Spell check"
                    icon: "images/settings/spell-check.svg"

                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Inks marks misspelt words in all of these languages at once. Nothing "
                              + "leaves the computer."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                    Flow {
                        width: parent.width
                        spacing: 8

                        Repeater {
                            id: spellChips

                            model: timePage.spellChosen

                            delegate: Rectangle {
                                id: chip

                                required property string modelData
                                readonly property var language: Languages.find(modelData)
                                readonly property bool here: Spelling.dictionaryFor(modelData) !== ""
                                property alias removeButton: remove

                                objectName: "spellChip-" + modelData
                                width: chipRow.width + 8
                                height: 48
                                radius: 24
                                color: Theme.accentSoft
                                border.color: Theme.accent
                                border.width: 2

                                Row {
                                    id: chipRow

                                    x: 18
                                    anchors.verticalCenter: parent.verticalCenter
                                    spacing: 8

                                    Text {
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: chip.language.flag + "  " + chip.language.name
                                              + (chip.here || !Spelling.available ? "" : " (not on this computer)")
                                        color: Theme.text
                                        font.pixelSize: 17
                                    }
                                    BarButton {
                                        id: remove

                                        objectName: "removeSpell-" + chip.modelData
                                        anchors.verticalCenter: parent.verticalCenter
                                        implicitWidth: 40
                                        height: 40
                                        danger: true
                                        text: "×"
                                        onClicked: timePage.removeSpell(chip.modelData)
                                    }
                                }
                            }
                        }
                        BarButton {
                            id: addSpellButton

                            objectName: "addSpellLanguage"
                            text: "Add…"
                            onClicked: spellLanguageSheet.begin()
                        }
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        visible: !Spelling.available
                        text: "This works in the installed Albatross."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Clock and date"
                    icon: "images/apps/clock.svg"

                    Options {
                        width: parent.width
                        title: "Time format"
                        value: Prefs.clock24
                        choices: [
                            { label: "24-hour", value: true },
                            { label: "12-hour", value: false }
                        ]
                        onChosen: value => Prefs.clock24 = value
                    }
                    Options {
                        objectName: "dateFormat"
                        width: parent.width
                        title: "Date format"
                        value: Prefs.dateFormat
                        choices: Dates.formats.map(entry => ({ label: entry.example, value: entry.key }))
                        onChosen: value => Prefs.dateFormat = value
                    }
                    Toggle {
                        id: automaticTime

                        objectName: "toggle-automaticTime"
                        width: parent.width
                        text: "Set the time by itself"
                        checked: TimeZones.automatic
                        onToggled: {
                            if (TimeZones.available && !TimeZones.busy)
                                TimeZones.setAutomatic(!TimeZones.automatic)
                        }
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: TimeZones.automatic
                              ? "The computer asks a clock on the internet for the right time now and "
                                + "then. Only the time is asked for. That clock is Debian's, and it sees "
                                + "your network address."
                              : "The clock goes on by itself, but nothing checks that it is right. Set "
                                + "it here if it is wrong."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                    BarButton {
                        id: setTimeButton

                        objectName: "setTimeButton"
                        visible: !TimeZones.automatic
                        enabled: TimeZones.available
                        text: "Set the date and time…"
                        onClicked: timeSetSheet.begin()
                    }
                    Text {
                        objectName: "timeProblem"
                        width: parent.width
                        wrapMode: Text.Wrap
                        visible: text !== ""
                        text: TimeZones.problem
                        color: Theme.danger
                        font.pixelSize: 15
                    }
                }
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Files and folders"

                SettingsBlock {
                    width: parent.width
                    title: "Cloud drives"
                    icon: "images/apps/folders.png"

                    Repeater {
                        model: Drives.list

                        delegate: Toggle {
                            required property var modelData

                            objectName: "toggle-" + modelData.key
                            width: parent.width
                            text: modelData.name
                            icon: modelData.icon
                            checked: Prefs[modelData.key]
                            onToggled: {
                                const on = !Prefs[modelData.key]
                                Prefs[modelData.key] = on
                                Notices.post({ source: "", icon: modelData.icon, title: modelData.name,
                                               text: on ? "Added to Files and folders."
                                                        : "Removed from Files and folders." })
                            }
                        }
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "A drive that is on appears in Files and folders, where it shows the service's own web "
                              + "page. Nothing is contacted until you open it there."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Storage"
                    icon: "images/settings/storage.svg"
                    // Whether the whole disk is encrypted, not on the USB stick where nothing is
                    // kept. An owner sets it up from here. Each profile is encrypted on its own
                    // under Profile.
                    beside: [
                        Text {
                            objectName: "storageEncrypted"
                            visible: !Machine.fromStick
                            anchors.verticalCenter: parent?.verticalCenter
                            text: Storage.encrypted ? "Encrypted" : "Not encrypted"
                            color: Storage.encrypted ? Theme.ok : Theme.danger
                            font.pixelSize: 17
                            font.weight: Font.Medium
                        },
                        LinkButton {
                            id: diskLink

                            objectName: "encryptStorage"
                            visible: account.owner && !Storage.encrypted && !Machine.fromStick
                            anchors.verticalCenter: parent?.verticalCenter
                            text: "Set up"
                            onClicked: diskSheet.begin()
                        }
                    ]

                    // From the USB stick the home folder is in memory: there is no disk to
                    // share out, only room until the computer turns off.
                    Text {
                        objectName: "storageFromStick"
                        visible: Machine.fromStick
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Albatross runs from the USB stick. What you do here is kept only until the "
                              + "computer turns off." + (Storage.total > 0
                              ? " Room left until then: " + storage.human(Storage.free) + "." : "")
                        color: Theme.text
                        font.pixelSize: 16
                    }
                    Row {
                        id: storage

                        objectName: "storage"
                        visible: !Machine.fromStick
                        spacing: 28

                        readonly property var parts: [
                            { name: "Free", key: "free", color: "#d4d4d6" },
                            { name: "Albatross", key: "albatross", color: Theme.night },
                            { name: "Files and folders", key: "diggy", color: Theme.aurora },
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
                        visible: !Machine.fromStick
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Albatross is the system and its settings. Files and folders is your documents and "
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
                    icon: "images/settings/signature.svg"

                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Your sign-off, ready to add to any email."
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
                            text: "Name, phone number…"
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
                            // Down from the last line goes on to the box below.
                            Keys.onDownPressed: event => {
                                event.accepted = cursorRectangle.y + cursorRectangle.height
                                                 >= contentHeight - 4
                                if (event.accepted)
                                    signatureNew.forceActiveFocus()
                            }
                        }
                    }
                    Text {
                        width: parent.width
                        text: "Saved automatically."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                    CheckBox {
                        id: signatureNew

                        objectName: "signatureNew"
                        width: parent.width
                        text: "Add to new emails"
                        about: "Replies too. Signature takes it away again."
                        checked: Prefs.signatureNew
                        onToggled: Prefs.signatureNew = !Prefs.signatureNew
                    }
                }
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Squid"

                // What Squid is: the chats' bubbles meeting in the squid, and one line.
                SettingsBlock {
                    objectName: "squidBlock"
                    width: parent.width

                    SquidBanner {
                        objectName: "squidBanner"
                        width: parent.width
                    }
                    Text {
                        objectName: "squidAbout"
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "The squid keeps all your conversations in one place."
                        color: Theme.text
                        font.pixelSize: 17
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Chats"
                    icon: "images/settings/chats.svg"

                    // Two columns, so that the chats are seen together.
                    Grid {
                        width: parent.width
                        columns: 2
                        spacing: 10

                        Repeater {
                            id: chatToggles

                            model: Chats.list

                            // On opens a window that leads through turning it on; off for a
                            // linked WhatsApp asks first, as it unlinks the computer. Left and
                            // Right go along a row, Up and Down between the rows and out.
                            delegate: Toggle {
                                required property var modelData
                                required property int index

                                function go(to) {
                                    if (to >= 0 && to < chatToggles.count) {
                                        chatToggles.itemAt(to).forceActiveFocus()
                                    } else {
                                        const edge = chatToggles.itemAt(to < 0 ? 0 : chatToggles.count - 1)
                                        // Only to a choice on the page.
                                        const next = edge.nextItemInFocusChain(to >= 0)
                                        for (let item = next; item; item = item.parent) {
                                            if (item === pages) {
                                                next.forceActiveFocus()
                                                break
                                            }
                                        }
                                    }
                                }

                                Keys.onLeftPressed: event => {
                                    // From the left column, out to the topics.
                                    event.accepted = index % 2 === 1
                                    if (event.accepted)
                                        go(index - 1)
                                }
                                Keys.onRightPressed: go(index + 1)
                                Keys.onUpPressed: go(index - 2)
                                Keys.onDownPressed: go(index + 2)

                                objectName: "toggle-" + modelData.key
                                width: (parent.width - 10) / 2
                                text: modelData.name
                                icon: modelData.icon
                                checked: Prefs[modelData.key]
                                onToggled: {
                                    const key = modelData.key
                                    if (!Prefs[key])
                                        chatSheet.begin(key)
                                    else if (key === "whatsapp" && WhatsApp.available && !Prefs.whatsappWeb
                                             && WhatsApp.state !== "unlinked")
                                        unlinkSheet.ask()
                                    else
                                        settings.chatRemoved(key)
                                }
                            }
                        }
                    }
                }
            }

            // What may tell about itself in the corner: each email account and chat
            // that is on, and the app stores, as one table. Above it, a notice
            // shown as it comes.
            Column {
                id: noticesPage

                readonly property var rows: Mails.list.map(entry => ({ app: "Emails", key: entry.key,
                                                                         name: entry.name, icon: entry.icon }))
                    .concat(Chats.list.filter(entry => Prefs[entry.key])
                                      .map(entry => ({ app: "Squid", key: entry.key, name: entry.name,
                                                       icon: entry.icon })))
                    .concat(account.role === "restricted" ? []
                            : [{ app: "Apps", key: "flathub", name: "Flathub", icon: "flathub.svg" },
                               { app: "Apps", key: "debian", name: "Debian", icon: "debian.svg" }])

                width: parent.width
                spacing: 16
                visible: settings.topic === "Notices"

                SettingsBlock {
                    objectName: "noticesBlock"
                    width: parent.width
                    title: "Notices"
                    icon: "images/settings/notices.svg"

                    // A notice glides in over a picture of the screen, stays a while
                    // and fades. Only while the page is shown: one small card moving
                    // for less than a second, every five.
                    Item {
                        id: example

                        objectName: "noticeExample"
                        width: parent.width
                        height: Math.round(width * 315 / 900)
                        clip: true

                        Image {
                            anchors.fill: parent
                            source: "images/settings/notice-example.jpg"
                            sourceSize.width: 900
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                        }
                        Rectangle {
                            id: exampleCard

                            objectName: "noticeExampleCard"
                            readonly property real scale: example.width / 900

                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.margins: 24 * scale
                            width: 560 * scale
                            height: exampleWords.height + 40 * scale
                            radius: 18 * scale
                            color: Theme.panel
                            border.color: Theme.edge
                            border.width: 1

                            transform: Translate {
                                id: exampleShift
                            }

                            Column {
                                id: exampleWords

                                x: 26 * exampleCard.scale
                                y: 20 * exampleCard.scale
                                width: parent.width - 2 * x
                                spacing: 4 * exampleCard.scale

                                Text {
                                    text: "Keyboard"
                                    color: Theme.text
                                    font.pixelSize: Math.max(11, 26 * exampleCard.scale)
                                    font.bold: true
                                }
                                Text {
                                    width: parent.width
                                    wrapMode: Text.Wrap
                                    text: "It will now come up by itself when there is something to write."
                                    color: Theme.label
                                    font.pixelSize: Math.max(10, 22 * exampleCard.scale)
                                }
                            }
                        }
                        SequentialAnimation {
                            running: noticesPage.visible && Qt.application.state === Qt.ApplicationActive
                            loops: Animation.Infinite
                            onRunningChanged: {
                                if (!running) {
                                    exampleCard.opacity = 1
                                    exampleShift.x = 0
                                }
                            }

                            PropertyAction {
                                target: exampleCard
                                property: "opacity"
                                value: 0
                            }
                            PauseAnimation {
                                duration: 600
                            }
                            ParallelAnimation {
                                NumberAnimation {
                                    target: exampleCard
                                    property: "opacity"
                                    to: 1
                                    duration: 260
                                    easing.type: Easing.OutQuad
                                }
                                NumberAnimation {
                                    target: exampleShift
                                    property: "x"
                                    from: 40
                                    to: 0
                                    duration: 420
                                    easing.type: Easing.OutCubic
                                }
                            }
                            PauseAnimation {
                                duration: 3200
                            }
                            NumberAnimation {
                                target: exampleCard
                                property: "opacity"
                                to: 0
                                duration: 300
                            }
                            PauseAnimation {
                                duration: 600
                            }
                        }
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "A notice comes for a moment in the corner of the screen."
                        color: Theme.label
                        font.pixelSize: 17
                    }

                    // The table: what it comes from, and whether it may show one.
                    Row {
                        visible: noticesPage.rows.length > 0
                        width: parent.width
                        spacing: 12

                        Text {
                            width: Math.round(parent.width * 0.3)
                            text: "App"
                            color: Theme.muted
                            font.pixelSize: 15
                            font.bold: true
                        }
                        Text {
                            width: parent.width - x - 116
                            text: "Name"
                            color: Theme.muted
                            font.pixelSize: 15
                            font.bold: true
                        }
                        Text {
                            width: 104
                            horizontalAlignment: Text.AlignRight
                            text: "On"
                            color: Theme.muted
                            font.pixelSize: 15
                            font.bold: true
                        }
                    }
                    Repeater {
                        model: noticesPage.rows

                        delegate: Rectangle {
                            id: noticeRow

                            required property var modelData
                            readonly property bool checked: Notices.allowed(modelData.key)

                            function flip() {
                                Notices.allow(modelData.key, !checked)
                            }

                            objectName: "notice-" + modelData.key
                            width: parent.width
                            height: 52
                            radius: 10
                            color: rowArea.containsMouse ? Theme.hover : Theme.panel
                            border.color: activeFocus ? Theme.focus : Theme.line
                            border.width: activeFocus ? 4 : 1
                            activeFocusOnTab: true

                            Keys.onPressed: event => {
                                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                                        || event.key === Qt.Key_Space) {
                                    if (!event.isAutoRepeat)
                                        noticeRow.flip()
                                    event.accepted = true
                                }
                            }

                            Text {
                                x: 12
                                width: Math.round(parent.width * 0.3) - 12
                                anchors.verticalCenter: parent.verticalCenter
                                elide: Text.ElideRight
                                text: noticeRow.modelData.app
                                color: Theme.label
                                font.pixelSize: 16
                            }
                            ServiceIcon {
                                id: rowIcon

                                x: Math.round(parent.width * 0.3) + 12
                                anchors.verticalCenter: parent.verticalCenter
                                icon: noticeRow.modelData.icon || ""
                                size: 28
                            }
                            Text {
                                x: rowIcon.x + rowIcon.width + 10
                                width: parent.width - x - 116
                                anchors.verticalCenter: parent.verticalCenter
                                elide: Text.ElideRight
                                textFormat: Text.PlainText
                                text: noticeRow.modelData.name
                                color: Theme.text
                                font.pixelSize: 17
                            }
                            OnOff {
                                anchors.right: parent.right
                                anchors.rightMargin: 14
                                anchors.verticalCenter: parent.verticalCenter
                                on: noticeRow.checked
                            }
                            MouseArea {
                                id: rowArea

                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: {
                                    noticeRow.forceActiveFocus()
                                    noticeRow.flip()
                                }
                            }
                        }
                    }
                    // What a chat's notices cost.
                    Text {
                        objectName: "chatNoticesNote"
                        width: parent.width
                        visible: Chats.list.some(chat => Prefs[chat.key])
                        wrapMode: Text.Wrap
                        text: "A chat with notices on stays connected to count new messages, which "
                              + "uses more memory. With them off, it connects when Squid is opened."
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
                    objectName: "searchBlock"
                    width: parent.width
                    title: "Search"
                    icon: "images/settings/search.svg"

                    // A word is typed in the search box on the home screen, and what
                    // is found comes under it: on this computer, and on the internet.
                    // Only while the page is shown: a few letters and one list moving,
                    // every seven seconds.
                    Item {
                        id: searchExample

                        objectName: "searchExample"
                        readonly property real scale: width / 900
                        readonly property string word: "search"
                        property int typed: 0
                        readonly property var suggestions: ["search", "search console",
                                                            "search culture", "search form"]

                        width: parent.width
                        height: Math.round(width * 330 / 900)
                        clip: true

                        Image {
                            anchors.fill: parent
                            source: "images/background-aurora.jpg"
                            sourceSize.width: 900
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                        }
                        // The search box, as on the home screen.
                        Rectangle {
                            id: exampleBox

                            readonly property real scale: searchExample.scale

                            x: Math.round((parent.width - width) / 2)
                            y: 18 * scale
                            width: 520 * scale
                            height: 52 * scale
                            radius: height / 2
                            color: Theme.panel
                            border.color: Theme.edge
                            border.width: 1

                            Image {
                                id: boxGlass

                                x: 20 * exampleBox.scale
                                anchors.verticalCenter: parent.verticalCenter
                                width: 22 * exampleBox.scale
                                height: width
                                source: "images/search.svg"
                                sourceSize: Qt.size(44, 44)
                            }
                            Text {
                                objectName: "searchExampleWord"
                                x: boxGlass.x + boxGlass.width + 14 * exampleBox.scale
                                anchors.verticalCenter: parent.verticalCenter
                                text: searchExample.typed > 0
                                      ? searchExample.word.substring(0, searchExample.typed)
                                      : "Search"
                                color: searchExample.typed > 0 ? Theme.text : Theme.muted
                                font.pixelSize: Math.max(11, 22 * exampleBox.scale)
                            }
                        }
                        // What is found, under it.
                        Rectangle {
                            id: exampleList

                            objectName: "searchExampleList"
                            readonly property real scale: searchExample.scale

                            x: exampleBox.x
                            y: exampleBox.y + exampleBox.height + 10 * scale
                            width: exampleBox.width
                            height: exampleRows.height + 20 * scale
                            radius: 16 * scale
                            color: Theme.panel
                            border.color: Theme.edge
                            border.width: 1
                            opacity: 0

                            transform: Translate {
                                id: exampleDrop
                            }

                            Column {
                                id: exampleRows

                                x: 18 * exampleList.scale
                                y: 10 * exampleList.scale
                                width: parent.width - 2 * x

                                // On this computer: the page of Settings.
                                Row {
                                    height: 52 * exampleList.scale
                                    spacing: 14 * exampleList.scale

                                    Image {
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 36 * exampleList.scale
                                        height: width
                                        source: "images/settings/search.svg"
                                        sourceSize: Qt.size(72, 72)
                                    }
                                    Column {
                                        anchors.verticalCenter: parent.verticalCenter

                                        Text {
                                            text: "Search"
                                            color: Theme.text
                                            font.pixelSize: Math.max(10, 18 * exampleList.scale)
                                        }
                                        Text {
                                            text: "Settings"
                                            color: Theme.muted
                                            font.pixelSize: Math.max(9, 13 * exampleList.scale)
                                        }
                                    }
                                }
                                Text {
                                    height: 26 * exampleList.scale
                                    verticalAlignment: Text.AlignBottom
                                    text: "On the internet"
                                    color: Theme.muted
                                    font.pixelSize: Math.max(9, 13 * exampleList.scale)
                                }
                                Repeater {
                                    model: searchExample.suggestions

                                    delegate: Rectangle {
                                        id: suggestion

                                        required property string modelData
                                        required property int index

                                        width: exampleRows.width
                                        height: 36 * exampleList.scale
                                        radius: 8 * exampleList.scale
                                        // The last is the one chosen, as with the arrows.
                                        color: index === searchExample.suggestions.length - 1
                                               ? Theme.accentSoft : "transparent"

                                        Image {
                                            x: 8 * exampleList.scale
                                            anchors.verticalCenter: parent.verticalCenter
                                            width: 18 * exampleList.scale
                                            height: width
                                            source: "images/search.svg"
                                            sourceSize: Qt.size(36, 36)
                                        }
                                        Text {
                                            x: 40 * exampleList.scale
                                            anchors.verticalCenter: parent.verticalCenter
                                            text: suggestion.modelData
                                            color: Theme.text
                                            font.pixelSize: Math.max(10, 17 * exampleList.scale)
                                        }
                                    }
                                }
                            }
                        }
                        SequentialAnimation {
                            running: searchPage.visible && Qt.application.state === Qt.ApplicationActive
                            loops: Animation.Infinite
                            onRunningChanged: {
                                // Still, it shows the whole of it.
                                if (!running) {
                                    searchExample.typed = searchExample.word.length
                                    exampleList.opacity = 1
                                    exampleDrop.y = 0
                                }
                            }

                            PropertyAction {
                                target: searchExample
                                property: "typed"
                                value: 0
                            }
                            PropertyAction {
                                target: exampleList
                                property: "opacity"
                                value: 0
                            }
                            PauseAnimation {
                                duration: 700
                            }
                            NumberAnimation {
                                target: searchExample
                                property: "typed"
                                from: 0
                                to: searchExample.word.length
                                duration: 900
                            }
                            PauseAnimation {
                                duration: 250
                            }
                            ParallelAnimation {
                                NumberAnimation {
                                    target: exampleList
                                    property: "opacity"
                                    to: 1
                                    duration: 240
                                    easing.type: Easing.OutQuad
                                }
                                NumberAnimation {
                                    target: exampleDrop
                                    property: "y"
                                    from: -12
                                    to: 0
                                    duration: 360
                                    easing.type: Easing.OutCubic
                                }
                            }
                            PauseAnimation {
                                duration: 3800
                            }
                            NumberAnimation {
                                target: exampleList
                                property: "opacity"
                                to: 0
                                duration: 300
                            }
                        }
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "When you search on the home screen, you can also get searches from the "
                              + "internet to choose from."
                        color: Theme.label
                        font.pixelSize: 17
                    }

                    Toggle {
                        objectName: "toggle-webSearch"
                        width: parent.width
                        text: "Add internet search to desktop search"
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
                visible: settings.topic === "Apps"

                // The stores as four boxes; each opens a window about it (StoreSheet).
                SettingsBlock {
                    objectName: "storesBlock"
                    width: parent.width
                    title: "App stores"
                    icon: "images/apps/apps.png"

                    StoreBoxes {
                        id: storeBoxes

                        objectName: "storeBoxes"
                        width: parent.width
                        page: pages
                        onChosen: store => storeSheet.begin(store)
                    }
                    // What went wrong when Steam was installed or removed from here.
                    Text {
                        objectName: "steamNote"
                        width: parent.width
                        visible: storeSheet.steamTried && Flathub.problem !== "" && Flathub.working === ""
                        wrapMode: Text.Wrap
                        text: "Steam could not be installed or removed. Check that you are online "
                              + "and that there is room on the computer."
                        color: Theme.danger
                        font.pixelSize: 15
                    }
                }
                // What is installed, from both stores: removed from here.
                SettingsBlock {
                    objectName: "installedBlock"
                    width: parent.width
                    title: "Installed apps"
                    // Granite, without a picture; the apps keep their white boxes.
                    color: Theme.granite

                    InstalledApps {
                        objectName: "installedApps"
                        width: parent.width
                        cover: settings
                        fallback: topicList
                        allowed: account.role !== "restricted"
                    }
                }
            }

            Column {
                id: aboutPage

                width: parent.width
                spacing: 16
                visible: settings.topic === "About"

                // The two cards side by side when there is room, else one under the other.
                readonly property bool wide: width >= 760

                Grid {
                    id: aboutCards

                    width: parent.width
                    columns: aboutPage.wide ? 2 : 1
                    spacing: 16

                    readonly property real cardWidth: aboutPage.wide && updatesBlock.visible
                                                      ? (width - spacing) / 2 : width
                    readonly property real tallest: Math.max(computerBlock.implicitHeight,
                                                             updatesBlock.implicitHeight)

                    SettingsBlock {
                        id: computerBlock

                        objectName: "computerBlock"
                        width: aboutCards.cardWidth
                        height: aboutPage.wide ? aboutCards.tallest : implicitHeight
                        title: "This computer"
                        icon: "images/settings/computer.svg"

                        Repeater {
                            model: [
                                { key: "computerName", name: "Name", value: Machine.name },
                                // The version the package was made as, which main.cpp gives.
                                { key: "computerSystem", name: "OS",
                                  value: Qt.application.version
                                         ? "Albatross " + Qt.application.version : "" },
                                { key: "computerSerial", name: "Serial number", value: Machine.serial },
                                { key: "computerMemory", name: "Memory",
                                  value: Machine.memory > 0
                                         ? Math.ceil(Machine.memory / 1073741824) + " GB" : "" },
                                { key: "computerProcessor", name: "Processor", value: Machine.processor },
                                { key: "computerStorage", name: "Storage",
                                  value: Machine.disk > 0 ? Math.round(Machine.disk / 1e9) + " GB" : "" }
                            ]

                            delegate: Column {
                                id: fact

                                required property var modelData
                                required property int index

                                width: computerBlock.contentWidth
                                spacing: 12

                                // A thin line between the rows.
                                Rectangle {
                                    visible: fact.index > 0
                                    width: parent.width
                                    height: 1
                                    color: Theme.line
                                }
                                Row {
                                    width: parent.width
                                    spacing: 12

                                    Text {
                                        width: Math.round(parent.width * 0.42)
                                        wrapMode: Text.Wrap
                                        text: fact.modelData.name
                                        color: Theme.muted
                                        font.pixelSize: 17
                                    }
                                    Text {
                                        objectName: fact.modelData.key
                                        width: parent.width - x
                                        wrapMode: Text.Wrap
                                        textFormat: Text.PlainText
                                        text: fact.modelData.value || "Not known"
                                        color: fact.modelData.value ? Theme.text : Theme.muted
                                        font.pixelSize: 17
                                        font.weight: Font.Medium
                                    }
                                }
                            }
                        }
                    }

                    SettingsBlock {
                        id: updatesBlock

                        objectName: "updatesBlock"
                        visible: account.role !== "restricted"
                        width: aboutCards.cardWidth
                        height: aboutPage.wide ? aboutCards.tallest : implicitHeight
                        title: "Updates"
                        icon: "images/settings/updates.svg"

                        UpdateSettings {
                            id: updateSettings

                            width: parent.width
                            profiles: account
                            onInstallAsked: updateSheet.begin(rows)
                        }
                    }
                }

                SettingsBlock {
                    objectName: "automaticBlock"
                    visible: account.role !== "restricted"
                    width: parent.width
                    title: "Update automatically"
                    icon: "images/settings/updates.svg"

                    AutomaticUpdates {
                        width: parent.width
                        profiles: account
                    }
                }

                // What Albatross sends, and what connects to the internet.
                SettingsBlock {
                    objectName: "privacyBlock"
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
                    Text {
                        topPadding: 4
                        text: "What connects to the internet"
                        color: Theme.text
                        font.pixelSize: 15
                        font.bold: true
                    }
                    Text {
                        objectName: "privacyConnections"
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "The search box sends what you type to "
                              + (Prefs.searchEngine === "google" ? "Google" : "DuckDuckGo")
                              + ", unless that is turned off under Search.\n\n"
                              + "Web pages, email, chats and apps that you open connect to the companies behind them.\n\n"
                              + "Flathub, if turned on, is contacted when you search or install.\n\n"
                              + "Debian's package servers, if Debian packages are turned on, are contacted "
                              + "when you install, remove or update the lists.\n\n"
                              + "Check for updates, above, connects to GitHub and Debian. So does "
                              + "updating automatically, once a day, and starting Firefox, at most "
                              + "once an hour, to look for a new Firefox, unless that is turned off "
                              + "there. Updating apps automatically connects to Flathub.\n\n"
                              + "A clock of Debian's on the internet is asked for the time now and then, "
                              + "unless that is turned off under Regional settings."
                        color: Theme.label
                        font.pixelSize: 16
                    }
                }
                // Microsoft asks for such a line where its name is used.
                Text {
                    objectName: "trademarks"
                    width: parent.width
                    leftPadding: 16
                    rightPadding: 16
                    wrapMode: Text.Wrap
                    text: "Xbox is a trademark of the Microsoft group of companies. Albatross is not "
                          + "made by or connected with Microsoft."
                    color: Theme.muted
                    font.pixelSize: 14
                }
            }
        }
    }

    BluetoothSheet {
        id: bluetoothSheet

        onClosed: settings.bluetoothFocus()
    }
    // Removing a paired device: it can be paired again, but has to be made ready.
    Sheet {
        id: forgetSheet

        property var device: ({})

        objectName: "forgetSheet"

        function ask(device) {
            forgetSheet.device = device
            visible = true
            keepDevice.forceActiveFocus()
        }

        function close() {
            visible = false
            settings.bluetoothFocus()
        }

        title: "Remove " + (device.name ?? "") + "?"
        panelHeight: 200
        onDismissed: close()

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "To use it again, search for it and pair it again."
            color: Theme.text
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: keepDevice

                objectName: "keepDevice"
                text: "Cancel"
                KeyNavigation.tab: confirmForget
                Keys.onRightPressed: confirmForget.forceActiveFocus()
                onClicked: forgetSheet.close()
            }
            BarButton {
                id: confirmForget

                objectName: "confirmForget"
                danger: true
                text: "Remove"
                KeyNavigation.tab: keepDevice
                Keys.onLeftPressed: keepDevice.forceActiveFocus()
                onClicked: {
                    Bluetooth.remove(forgetSheet.device.address)
                    forgetSheet.close()
                }
            }
        }
    }
    // Turning WhatsApp off unlinks it, which removes what is kept of it on this computer.
    Sheet {
        id: unlinkSheet

        objectName: "unlinkSheet"

        function ask() {
            visible = true
            keepChat.forceActiveFocus()
        }

        function close() {
            visible = false
            settings.focusChat("whatsapp")
        }

        title: "Turn off WhatsApp?"
        panelHeight: 200
        onDismissed: close()

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "This computer is unlinked, and the messages kept on it are removed. They stay on "
                  + "your phone."
            color: Theme.text
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: keepChat

                objectName: "keepChat"
                text: "Cancel"
                KeyNavigation.tab: confirmUnlink
                Keys.onRightPressed: confirmUnlink.forceActiveFocus()
                onClicked: unlinkSheet.close()
            }
            BarButton {
                id: confirmUnlink

                objectName: "confirmUnlink"
                danger: true
                text: "Turn off"
                KeyNavigation.tab: keepChat
                Keys.onLeftPressed: keepChat.forceActiveFocus()
                onClicked: {
                    WhatsApp.unlink()
                    settings.chatRemoved("whatsapp")
                    unlinkSheet.close()
                }
            }
        }
    }
    // A rule for the firewall, from Security Control.
    FirewallSheet {
        id: firewallSheet

        onClosed: {
            if (index >= 0)
                securityControl.focusRule(index, direction)
            else
                securityControl.focusArrow(direction)
        }
        // Back on the row, which stays where it was.
        onChangeReady: (index, direction, protocol, port, from, name) => {
            const old = Firewall.rules[index]
            const same = old.direction === direction && old.from === from
            firewallPasswordSheet.back = () => securityControl.focusRule(index, direction)
            firewallPasswordSheet.begin(Ports.rule(direction, protocol, port, from, name)
                                        + (same ? " (was " + Ports.describe(old.protocol, old.port) + ")"
                                                : " (was: " + Ports.rule(old.direction, old.protocol,
                                                                         old.port, old.from, old.name) + ")"),
                                        password => Firewall.change(index, direction, protocol, port,
                                                                    from, name, password))
        }
        // Allow all outgoing traffic, and the web in its place if so chosen.
        onEverythingRemoveAsked: (index, web) => {
            firewallPasswordSheet.back = () => securityControl.focusArrow("out")
            firewallPasswordSheet.begin("Remove Allow all outgoing traffic"
                                        + (web ? ", and let out the web (TCP 80, TCP and UDP 443)" : ""),
                                        password => Firewall.removeEverything(index, web, password))
        }
        // The row is gone afterwards: back on its arrow.
        onRemoveAsked: index => {
            const rule = Firewall.rules[index]
            firewallPasswordSheet.back = () => securityControl.focusArrow(rule.direction)
            firewallPasswordSheet.begin("Remove " + rule.name + ", "
                                        + Ports.describe(rule.protocol, rule.port),
                                        password => Firewall.remove(index, password))
        }
        onReady: (direction, protocol, port, from, name) => {
            firewallPasswordSheet.back = () => securityControl.focusArrow(direction)
            firewallPasswordSheet.begin(Ports.rule(direction, protocol, port, from, name),
                                        password => Firewall.add(direction, protocol, port, from,
                                                                 name, password))
        }
    }
    // The password, last, for each change to the firewall but turning it on.
    FirewallPasswordSheet {
        id: firewallPasswordSheet

        // Where the keyboard goes back to.
        property var back: null

        onClosed: {
            if (back)
                back()
            back = null
        }
    }
    // Turning the firewall off, which lets everything in.
    Sheet {
        id: firewallOffSheet

        objectName: "firewallOffSheet"

        function ask() {
            visible = true
            keepFirewall.forceActiveFocus()
        }

        function close() {
            visible = false
            securityControl.focusFirewall()
        }

        title: "Turn off the firewall?"
        panelHeight: 230
        onDismissed: close()

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Other computers on the network, and on the internet if the router lets them, "
                  + "can then reach anything on this computer that waits for them. It stays off "
                  + "until you turn it on again."
            color: Theme.text
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: keepFirewall

                objectName: "keepFirewall"
                text: "Cancel"
                KeyNavigation.tab: confirmFirewallOff
                Keys.onRightPressed: confirmFirewallOff.forceActiveFocus()
                onClicked: firewallOffSheet.close()
            }
            BarButton {
                id: confirmFirewallOff

                objectName: "confirmFirewallOff"
                danger: true
                text: "Turn off"
                KeyNavigation.tab: keepFirewall
                Keys.onLeftPressed: keepFirewall.forceActiveFocus()
                onClicked: {
                    firewallOffSheet.visible = false
                    firewallPasswordSheet.back = () => securityControl.focusFirewall()
                    firewallPasswordSheet.begin("Turn off the firewall",
                                                password => Firewall.turn(false, password))
                }
            }
        }
    }
    // Leads through turning a chat on.
    ChatSheet {
        id: chatSheet

        onClosed: settings.focusChat(key)
    }

    // Over the whole of Settings, which the page cannot be.
    DeviceSheet {
        id: deviceSheet

        onClosed: deviceBoxes.focusDevice(device)
        // On Bluetooth in the list, from where Right goes into it.
        onPairAsked: {
            settings.topic = "Bluetooth"
            topicList.forceActiveFocus()
        }
    }
    StoreSheet {
        id: storeSheet

        readonly property string steamApp: "com.valvesoftware.Steam"
        // Steam was installed or removed from here, so that what went wrong is told.
        property bool steamTried: false

        onSteamAsked: removing => {
            storeSheet.steamTried = true
            if (removing)
                Flathub.remove(steamApp)
            else
                Flathub.install(steamApp)
        }
        onCloudGamesOff: window.signOutOfCloudGames()
        onClosed: storeBoxes.focusStore(store)
    }
    PasswordSheet {
        id: passwordSheet

        profiles: account
        onChanged: profilePage.changed = true
        onClosed: profilePage.focusPassword()
    }
    DiskSheet {
        id: diskSheet

        // Where the keyboard goes back to, when it was opened from elsewhere than Storage.
        property var back: null

        onClosed: {
            if (back)
                back()
            else
                diskLink.forceActiveFocus()
            back = null
        }
    }
    UpdateSheet {
        id: updateSheet

        onClosed: updateSettings.focusInstall()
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
    TimeZoneSheet {
        id: timeZoneSheet

        onClosed: chooseZoneButton.forceActiveFocus()
    }
    SpellLanguageSheet {
        id: spellLanguageSheet

        onClosed: addSpellButton.forceActiveFocus()
    }
    TimeSetSheet {
        id: timeSetSheet

        onClosed: setTimeButton.forceActiveFocus()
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
            customWallpaper.forceActiveFocus()
        }
        onDismissed: {
            visible = false
            customWallpaper.forceActiveFocus()
        }
    }
}
