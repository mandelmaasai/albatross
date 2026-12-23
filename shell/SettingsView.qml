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
        if (topic === "Files and folders")
            Storage.refresh()
        else if (topic === "Time and Date")
            TimeZones.refresh()
        else if (topic === "Apps") {
            Flathub.refresh()
            Packages.refresh()
        }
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
        })
    }

    // After a window about Bluetooth: Search, or the switch when Bluetooth is off.
    function bluetoothFocus() {
        if (bluetoothSearch.enabled)
            bluetoothSearch.forceActiveFocus()
        else
            bluetoothToggle.forceActiveFocus()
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

        // The room around the page, which the banner of About goes over.
        readonly property int padding: 24

        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: sidebar.right
        anchors.right: parent.right
        contentWidth: width
        contentHeight: pages.y + pages.height + padding
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        // About begins with the aurora, from edge to edge, with the bird and the name
        // on it. It moves with the page.
        Item {
            id: aboutBanner

            objectName: "aboutBanner"
            visible: settings.topic === "About"
            width: page.width
            height: Math.round(Math.max(170, Math.min(260, width * 0.24)))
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
        }

        Item {
            id: pages

            x: page.padding
            y: settings.topic === "About" ? aboutBanner.height + page.padding : page.padding
            // About has two cards side by side, and room for them.
            width: Math.min(settings.topic === "About" ? 1000 : 640, page.width - 2 * page.padding)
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
                        checked: Prefs.classicScroll
                        onToggled: Prefs.classicScroll = !Prefs.classicScroll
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
                        text: "A button for it shows by the albatross when you search. Turn on Auto "
                              + "on the keyboard, and it comes up by itself when there is something "
                              + "to write, in the browser too."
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
                // What the buttons of a game controller do, with the letters of the one
                // connected. Nothing to set up: SDL knows the buttons.
                SettingsBlock {
                    objectName: "gamepadBlock"
                    width: parent.width
                    title: "Game controller"
                    icon: "images/settings/controls.svg"

                    Text {
                        objectName: "gamepadConnected"
                        width: parent.width
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        text: Gamepad.connected.length === 0 ? "No game controller is connected."
                              : Gamepad.connected.map(pad => pad.name).join(" and ")
                                + (Gamepad.connected.length === 1 ? " is connected." : " are connected.")
                        color: Theme.text
                        font.pixelSize: 16
                    }
                    LinkButton {
                        objectName: "gamepadPair"
                        visible: Gamepad.connected.length === 0
                        text: "Pair one under Bluetooth"
                        // On Bluetooth in the list, from where Right goes into it.
                        onClicked: {
                            settings.topic = "Bluetooth"
                            topicList.forceActiveFocus()
                        }
                    }
                    GamepadPicture {
                        objectName: "gamepadPicture"
                        width: parent.width
                        kind: Gamepad.connected.length > 0 ? Gamepad.connected[0].kind : "other"
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "In a game or another program the buttons are its own, except the "
                              + "middle button held."
                        color: Theme.muted
                        font.pixelSize: 15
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

            // The same for every profile on the computer.
            Column {
                id: timePage

                property date now: new Date()

                width: parent.width
                spacing: 16
                visible: settings.topic === "Time and Date"

                Timer {
                    interval: 2000
                    running: timePage.visible
                    repeat: true
                    onTriggered: timePage.now = new Date()
                }

                SettingsBlock {
                    width: parent.width
                    title: "Time zone"
                    icon: "images/settings/time-and-date.svg"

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
                              + " on " + timePage.now.toLocaleDateString(Qt.locale("en_GB"),
                                                                         "dddd d MMMM yyyy") + "."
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
                            onToggled: Prefs[modelData.key] = !Prefs[modelData.key]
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

                    // The whole disk, for an owner, not on the USB stick where nothing is kept.
                    // Each profile is encrypted on its own under Profile.
                    Rectangle {
                        visible: account.owner && !Machine.fromStick
                        width: parent.width
                        height: 1
                        color: Theme.line
                    }
                    Toggle {
                        id: diskToggle

                        objectName: "toggle-encryptStorage"
                        visible: account.owner && !Machine.fromStick
                        width: parent.width
                        text: "Encrypt storage"
                        checked: false
                        onToggled: diskSheet.begin()
                    }
                    Text {
                        visible: account.owner && !Machine.fromStick
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Not encrypted. Turn this on to encrypt everything on the computer, so "
                              + "that nobody can read it without a password, also if it is stolen. "
                              + "Each profile can also be encrypted on its own, under Profile."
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
                        text: "What you end your email with. Press Signature when you write an "
                              + "email, and it is put there."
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

                // What Squid is: its picture over the aurora, and one line.
                SettingsBlock {
                    objectName: "squidBlock"
                    width: parent.width
                    title: "Albatross Squid"
                    icon: "images/apps/squid.png"

                    Item {
                        width: parent.width
                        height: Math.round(width * 0.32)
                        clip: true

                        Image {
                            anchors.fill: parent
                            source: "images/background-aurora.jpg"
                            sourceSize.width: 900
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                        }
                        Rectangle {
                            anchors.fill: parent
                            color: "#4d000000"
                        }
                        Image {
                            objectName: "squidPicture"
                            anchors.centerIn: parent
                            width: Math.round(parent.height * 0.78)
                            height: width
                            source: "images/apps/squid.png"
                            sourceSize: Qt.size(256, 256)
                            smooth: true
                        }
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
                    // WhatsApp linked in Albatross's own view is unlinked here.
                    Row {
                        objectName: "whatsappLinked"
                        // Known only while it runs, which it does once Squid has been opened.
                        visible: WhatsApp.available
                                 && ["connecting", "connected", "offline"].includes(WhatsApp.state)
                        spacing: 12

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: "WhatsApp is linked to this computer."
                            color: Theme.text
                            font.pixelSize: 16
                        }
                        LinkButton {
                            id: unlinkWhatsApp

                            objectName: "unlinkChat"
                            danger: true
                            text: "Unlink"
                            onClicked: unlinkSheet.ask()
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
                            width: parent.width - x - 96
                            text: "Name"
                            color: Theme.muted
                            font.pixelSize: 15
                            font.bold: true
                        }
                        Text {
                            width: 84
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
                                width: parent.width - x - 96
                                anchors.verticalCenter: parent.verticalCenter
                                elide: Text.ElideRight
                                textFormat: Text.PlainText
                                text: noticeRow.modelData.name
                                color: Theme.text
                                font.pixelSize: 17
                            }
                            Rectangle {
                                anchors.right: parent.right
                                anchors.rightMargin: 14
                                anchors.verticalCenter: parent.verticalCenter
                                width: 56
                                height: 30
                                radius: 15
                                color: noticeRow.checked ? Theme.accent : Theme.edge

                                Rectangle {
                                    x: noticeRow.checked ? parent.width - width - 3 : 3
                                    y: 3
                                    width: 24
                                    height: 24
                                    radius: 12
                                    color: Theme.panel
                                }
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

                SettingsBlock {
                    width: parent.width
                    title: "Flathub"
                    icon: "images/settings/flathub.svg"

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
                        text: "Turning on Flathub adds it under Apps on the home screen. The apps there are made "
                              + "by others, and only reach your files in Files and folders. Flathub sees your network "
                              + "address and what you fetch. Nothing is contacted until you search or "
                              + "install. Apps you have installed stay when it is turned off."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                SettingsBlock {
                    width: parent.width
                    title: "Debian packages"
                    icon: "images/settings/debian.svg"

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
                              : steamBlock.installed ? "Steam is under Apps on the home screen."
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
                // Not built yet: on, it is under Apps on the home screen and only says so.
                SettingsBlock {
                    width: parent.width
                    title: "Cloud games"
                    icon: "images/apps/cloud-gaming.svg"

                    Toggle {
                        objectName: "toggle-xcloud"
                        width: parent.width
                        text: "Play Xbox games over the internet"
                        checked: Prefs.xcloud
                        onToggled: Prefs.xcloud = !Prefs.xcloud
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: "Not ready yet. Turned on, Cloud games is shown under Apps on the "
                              + "home screen, but does nothing."
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                // What is installed, from both stores: removed from here.
                SettingsBlock {
                    objectName: "installedBlock"
                    width: parent.width
                    title: "Installed apps"
                    icon: "images/apps/software.svg"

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
                              + "starting Firefox, at most once an hour, to look for a new Firefox, "
                              + "unless that is turned off there.\n\n"
                              + "A clock of Debian's on the internet is asked for the time now and then, "
                              + "unless that is turned off under Time and Date."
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
    // Unlinking WhatsApp removes what is kept of it on this computer.
    Sheet {
        id: unlinkSheet

        objectName: "unlinkSheet"

        function ask() {
            visible = true
            keepChat.forceActiveFocus()
        }

        function close() {
            visible = false
            unlinkWhatsApp.forceActiveFocus()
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
                text: "Unlink"
                KeyNavigation.tab: keepChat
                Keys.onLeftPressed: keepChat.forceActiveFocus()
                onClicked: {
                    WhatsApp.unlink()
                    unlinkSheet.visible = false
                    // The link goes away with what it unlinked.
                    topicList.forceActiveFocus()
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
    DiskSheet {
        id: diskSheet

        onClosed: diskToggle.forceActiveFocus()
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
