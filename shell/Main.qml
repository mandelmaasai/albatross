import QtQuick
import QtQuick.Window
import "apps.js" as Apps
import "chats.js" as Chats

Window {
    id: window

    width: 1280
    height: 720
    minimumWidth: 640
    minimumHeight: 360
    visible: true
    title: "Albatross"
    color: "#5d7fb8"

    // The apps in the ring now.
    readonly property var apps: Apps.list.filter(app => !app.needs || Prefs[app.needs])

    // The name of the opened app. Empty means the home screen is shown.
    property string openedApp: ""
    property string openedView: ""
    property string openedUrl: ""
    property string openedTopic: ""
    // The document chosen on the home screen, or empty for a new one.
    property string openedDocument: ""
    // The file or folder chosen in On Deck.
    property string openedPath: ""
    // Set when something was opened from On Deck, which is then where going
    // back leads.
    property bool backToDeck: false
    property alias currentIndex: ring.currentIndex
    property alias browser: browserLoader.item

    // Started with Qt's "qml" tool, the C++ part is missing: no Diggy or Inks.
    readonly property bool withoutProgram: Qt.application.name === "Qml Runtime"

    // Only the prototype on Mac shows web pages itself. What one signs in to on
    // them is kept by macOS under the program's name, so they are shown only
    // when this profile has a name of its own (see Profiles::programFor).
    property bool embeddedBrowser: Qt.platform.os === "osx"
                                   && account.ownWebData

    Profiles {
        id: account
    }

    Power {
        id: machine
        objectName: "power"
    }

    function open(app) {
        openedApp = app.name
        openedUrl = app.url ?? ""
        openedTopic = app.topic ?? ""
        openedDocument = app.document ?? ""
        openedPath = app.path ?? ""
        ring.closeFan()
        // Set last: this creates the view, which needs the URL.
        openedView = app.view ?? ""
        if (openedUrl !== "" && !embeddedBrowser)
            Qt.openUrlExternally(openedUrl)
    }

    // WhatsApp connects when Albatross starts, to tell about new messages. If
    // those are not to be shown, only while Squid is open.
    Binding {
        target: WhatsApp
        property: "wanted"
        value: Prefs.whatsapp && !Prefs.whatsappWeb && WhatsApp.available
               && (Prefs.showUnread || window.openedView === "chat")
    }

    function openFromDeck(item) {
        if (item.kind === "file") {
            open({ name: "Diggy", view: "files", path: item.path })
        } else if (item.kind === "cloud") {
            Prefs[item.service] = true
            open({ name: "Diggy", view: "files" })
            // qmllint disable missing-property
            if (filesLoader.item)
                filesLoader.item.showCloud(item)
            // qmllint enable missing-property
        } else {
            const mail = item.kind === "mail"
            // It was asked for, also if it has been removed since.
            Prefs[item.service] = true
            open({ name: mail ? "Robin Email" : "Squid", view: item.kind })
            const tabs = mail ? mailLoader.item : squidLoader.item
            // qmllint disable missing-property
            if (tabs)
                tabs.showItem(item)
            // qmllint enable missing-property
        }
        backToDeck = true
    }

    function showRecent(index) {
        if (apps[index].view === "ondeck") {
            ring.openFan(index, Deck.latest(6))
            return
        }
        // qmllint disable missing-property
        ring.openFan(index, recentLoader.item
                     ? recentLoader.item.recent(4, apps[index].endings) : [])
        // qmllint enable missing-property
    }

    // Straight from the home screen to one thing on deck. A note is only there.
    function openDeckItem(item) {
        if (item.kind === "note") {
            open(Apps.list.find(app => app.view === "ondeck"))
            return
        }
        openFromDeck(item)
        // Going back leads home, where one came from.
        backToDeck = false
    }

    // Other programs have no albatross button, so a strip with one lies above them.
    WindowStrip {}

    // A web page opened from the home screen is in the computer's browser. When
    // that is no longer in front, one is back, and so goes home.
    Connections {
        target: OtherWindows

        function onInFrontChanged() {
            if (!OtherWindows.inFront && window.openedUrl !== "" && !window.embeddedBrowser)
                window.goHome()
        }
    }

    Loader {
        id: recentLoader

        source: "RecentDocuments.qml"
    }

    // Goes home, or first closes an open document.
    function requestHome() {
        // qmllint disable missing-property
        if (filesLoader.item && filesLoader.item.editing)
            filesLoader.item.requestLeave(() => {})
        else
            goHome()
        // qmllint enable missing-property
    }

    // Installed, Albatross is all there is on the screen.
    Component.onCompleted: {
        if (account.system)
            showFullScreen()
    }

    // Quitting saves an open document, and waits if that fails.
    onClosing: close => {
        // qmllint disable missing-property
        if (filesLoader.item && !filesLoader.item.flush()) {
            close.accepted = false
            filesLoader.item.requestLeave(() => Qt.quit())
        }
        // qmllint enable missing-property
    }

    function goHome() {
        if (backToDeck) {
            backToDeck = false
            window.requestActivate()
            open(Apps.list.find(app => app.view === "ondeck"))
            return
        }
        openedApp = ""
        openedView = ""
        openedUrl = ""
        // A chat page that is now hidden must not keep the keyboard.
        window.requestActivate()
        stage.forceActiveFocus()
    }

    Image {
        id: wallpaper

        anchors.fill: parent
        source: "images/background-" + Prefs.wallpaper + (Prefs.wallpaper === "aurora" ? ".jpg" : ".svg")
        // Drawings are made at the size of the home screen; a photograph is used as it is.
        sourceSize: Prefs.wallpaper === "aurora" ? undefined : Qt.size(1280, 720)
        fillMode: Image.PreserveAspectCrop
    }

    // Everything is drawn on a 1280×720 surface that is scaled to the window.
    Item {
        id: stage

        width: 1280
        height: 720
        anchors.centerIn: parent
        scale: Math.min(window.width / width, window.height / height)
        focus: true

        // How far the window reaches beyond this surface, for what belongs in
        // its corners.
        readonly property size edge: Qt.size((window.width / scale - width) / 2,
                                             (window.height / scale - height) / 2)
        // Enter or Space has gone down on an icon, and not yet up.
        property bool pressing: false

        // Held a moment, Enter takes the icon up to be moved with the arrows.
        Timer {
            id: hold

            interval: 600
            onTriggered: {
                stage.pressing = false
                ring.lift(ring.currentIndex)
            }
        }

        onActiveFocusChanged: {
            if (!activeFocus) {
                hold.stop()
                pressing = false
                ring.moved = -1
            }
        }

        Keys.onReleased: event => {
            if (!pressing || event.isAutoRepeat || (event.key !== Qt.Key_Return
                    && event.key !== Qt.Key_Enter && event.key !== Qt.Key_Space))
                return
            pressing = false
            hold.stop()
            ring.activate()
            event.accepted = true
        }

        // Past the outermost icon to the left is Settings, and downwards the
        // power button, the two ends of the arc of buttons around the bird.
        function arrow(dx, dy) {
            const before = ring.currentIndex
            ring.move(dx, dy)
            if (ring.currentIndex !== before)
                return
            if (dx < 0)
                buttons.enterSettings()
            else if (dy > 0)
                buttons.enterPower()
        }

        Keys.onPressed: event => {
            if (window.openedApp !== "") {
                if (!event.isAutoRepeat && event.key === Qt.Key_Escape)
                    placeholderHome.startClosing()
                else if (!event.isAutoRepeat && (event.key === Qt.Key_Return
                         || event.key === Qt.Key_Enter || event.key === Qt.Key_Space))
                    window.goHome()
                event.accepted = true
                return
            }
            if (ring.fanOpen) {
                switch (event.key) {
                case Qt.Key_Left: ring.moveFan(-1, 0); break
                case Qt.Key_Right: ring.moveFan(1, 0); break
                case Qt.Key_Up: ring.moveFan(0, -1); break
                case Qt.Key_Down: ring.moveFan(0, 1); break
                case Qt.Key_Tab: ring.stepFan(1); break
                case Qt.Key_Backtab: ring.stepFan(-1); break
                case Qt.Key_Escape:
                case Qt.Key_Backspace:
                    if (!event.isAutoRepeat)
                        ring.closeFan()
                    break
                case Qt.Key_Return:
                case Qt.Key_Enter:
                case Qt.Key_Space:
                    if (!event.isAutoRepeat)
                        ring.activate()
                    break
                default: return
                }
                event.accepted = true
                return
            }
            // An icon that is held: arrows move it, Enter puts it down.
            if (ring.moved >= 0) {
                switch (event.key) {
                case Qt.Key_Left: ring.push(-1, 0); break
                case Qt.Key_Right: ring.push(1, 0); break
                case Qt.Key_Up: ring.push(0, -1); break
                case Qt.Key_Down: ring.push(0, 1); break
                case Qt.Key_Escape: ring.moved = -1; break
                case Qt.Key_Return:
                case Qt.Key_Enter:
                case Qt.Key_Space:
                    if (!event.isAutoRepeat)
                        ring.drop()
                    break
                }
                event.accepted = true
                return
            }
            switch (event.key) {
            case Qt.Key_Left: stage.arrow(-1, 0); break
            case Qt.Key_Right: ring.move(1, 0); break
            case Qt.Key_Up: ring.move(0, -1); break
            case Qt.Key_Down: stage.arrow(0, 1); break
            case Qt.Key_Tab:
                if (ring.currentIndex === ring.apps.length - 1) {
                    ring.currentIndex = 0
                    buttons.enterSettings()
                } else {
                    ring.step(1)
                }
                break
            case Qt.Key_Backtab:
                if (ring.currentIndex === 0) {
                    ring.currentIndex = ring.apps.length - 1
                    buttons.enterPower()
                } else {
                    ring.step(-1)
                }
                break
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                if (!event.isAutoRepeat) {
                    stage.pressing = true
                    hold.restart()
                }
                break
            case Qt.Key_F11:
                window.visibility = window.visibility === Window.FullScreen
                        ? Window.Windowed : Window.FullScreen
                break
            default: return
            }
            event.accepted = true
        }

        Ring {
            id: ring

            anchors.fill: parent
            apps: window.apps
            backdrop: wallpaper
            corner: Qt.point(-stage.edge.width, stage.height + stage.edge.height)
            onDeck: Deck.count
            // qmllint disable missing-property
            unread: (squidLoader.item ? squidLoader.item.unread : 0) + WhatsApp.unread
            // qmllint enable missing-property
            elsewhere: buttons.activeFocus ? buttons.label : ""
            onActivated: app => window.open(app)
            onRecentRequested: index => window.showRecent(index)
            onDeckPicked: item => window.openDeckItem(item)
            onTouched: stage.forceActiveFocus()
        }

        CornerButtons {
            id: buttons

            anchors.fill: parent
            hub: ring.hubCentre
            backdrop: wallpaper
            onHandedBack: stage.forceActiveFocus()
            onSettingsWanted: window.open({ name: "Settings", view: "settings" })
            onNetworkWanted: window.open({ name: "Wi-Fi", view: "wifi" })
            onChosen: key => {
                if (key === "logout") {
                    account.logOut()
                    Qt.exit(account.exitCode)
                } else if (key === "restart") {
                    machine.restart()
                } else {
                    machine.shutDown()
                }
            }
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 668
            width: warning.implicitWidth + 40
            height: 40
            radius: 20
            color: Theme.danger
            visible: window.withoutProgram

            Text {
                id: warning

                anchors.centerIn: parent
                text: "Diggy and Inks do not work this way. Quit, then start with ./run.sh"
                color: "white"
                font.pixelSize: 18
                font.bold: true
            }
        }

        // Placeholder until real programs can be started (step 3).
        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 2
            height: parent.height * 2
            color: "#f2f5f5f4"
            visible: window.openedApp !== ""

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
            }

            Column {
                anchors.centerIn: parent
                spacing: 24

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: window.openedApp
                    color: Theme.text
                    font.pixelSize: 40
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: filesLoader.status === Loader.Error
                            ? window.openedApp + " needs the built program. Start Albatross with ./run.sh"
                            : window.openedUrl !== ""
                              ? "DuckDuckGo opens in the computer's browser."
                              : "This app will start here later."
                    color: Theme.muted
                    font.pixelSize: 18
                }
            }

            HomeButton {
                id: placeholderHome

                objectName: "placeholderHome"

                x: parent.width / 4 + 12
                y: parent.height / 4 + 12
                onClicked: window.goHome()
            }
        }
    }

    // Loaded only when opened, so that the web engine costs nothing otherwise.
    Loader {
        id: browserLoader

        anchors.fill: parent
        active: window.embeddedBrowser && window.openedView === "web"
        source: "Browser.qml"
        // The type is unknown here, because Main must not depend on QtWebView.
        // qmllint disable missing-property
        onLoaded: {
            item.url = window.openedUrl
            item.homeClicked.connect(window.goHome)
        }
        // qmllint enable missing-property
        // Without the web component the computer's browser is used.
        onStatusChanged: {
            if (status === Loader.Error)
                Qt.openUrlExternally(window.openedUrl)
        }
    }

    Loader {
        id: filesLoader

        anchors.fill: parent
        // Inks and Cells live in Diggy too, which is where their files are kept.
        active: ["files", "inks", "cells"].includes(window.openedView)
        source: "FileManager.qml"
        // qmllint disable missing-property
        onLoaded: {
            item.embedded = window.embeddedBrowser
            item.homeClicked.connect(window.goHome)
            if (window.openedView !== "files")
                item.startEditor(window.openedView, window.openedDocument)
            else if (window.openedPath !== "")
                item.openPath(window.openedPath)
        }
        // qmllint enable missing-property
    }

    Loader {
        anchors.fill: parent
        active: window.openedView === "settings"
        source: "SettingsView.qml"
        // qmllint disable missing-property
        onLoaded: {
            item.homeClicked.connect(window.goHome)
            if (window.openedTopic !== "")
                item.topic = window.openedTopic
        }
        // qmllint enable missing-property
    }

    Loader {
        anchors.fill: parent
        active: window.openedView === "apps"
        source: "Software.qml"
        // qmllint disable missing-property
        onLoaded: item.homeClicked.connect(window.goHome)
        // qmllint enable missing-property
    }

    Loader {
        anchors.fill: parent
        active: window.openedView === "wifi"
        source: "WifiView.qml"
        // qmllint disable missing-property
        onLoaded: item.homeClicked.connect(window.goHome)
        // qmllint enable missing-property
    }

    Loader {
        anchors.fill: parent
        active: window.openedView === "ondeck"
        source: "OnDeck.qml"
        // qmllint disable missing-property
        onLoaded: {
            item.homeClicked.connect(window.goHome)
            item.openRequested.connect(window.openFromDeck)
        }
        // qmllint enable missing-property
    }

    Loader {
        anchors.fill: parent
        active: window.openedView === "terminal"
        source: "TerminalView.qml"
        // qmllint disable missing-property
        onLoaded: item.homeClicked.connect(window.goHome)
        // qmllint enable missing-property
    }

    Loader {
        id: mailLoader

        anchors.fill: parent
        active: window.openedView === "mail"
        source: "Robin.qml"
        // qmllint disable missing-property
        onLoaded: {
            item.embedded = window.embeddedBrowser
            item.homeClicked.connect(window.goHome)
            item.settingsClicked.connect(() => {
                window.goHome()
                window.open({ name: "Settings", view: "settings", topic: "Robin Email" })
            })
            item.open()
        }
        // qmllint enable missing-property
    }

    Loader {
        id: squidLoader

        // With new messages on the home screen, the chats also run unseen.
        readonly property bool shown: window.openedView === "chat"
        readonly property bool listening: Prefs.showUnread
                && Chats.list.some(chat => Prefs[chat.key])

        anchors.fill: parent
        active: shown || listening
        visible: shown
        source: "Squid.qml"
        // qmllint disable missing-property
        onLoaded: {
            item.embedded = window.embeddedBrowser
            item.homeClicked.connect(window.goHome)
            item.settingsClicked.connect(() => {
                window.goHome()
                window.open({ name: "Settings", view: "settings", topic: "Squid" })
            })
            if (visible)
                item.open()
        }
        onVisibleChanged: {
            if (visible && item)
                item.open()
        }
        // qmllint enable missing-property
    }

    // Above all of Albatross's own: it shows when the volume keys are used.
    VolumeBar {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 16
    }

    // Installed, the window manager takes these keys before they get here.
    Shortcut {
        sequence: "Volume Up"
        context: Qt.ApplicationShortcut
        onActivated: Sound.change("up")
    }
    Shortcut {
        sequence: "Volume Down"
        context: Qt.ApplicationShortcut
        onActivated: Sound.change("down")
    }
    Shortcut {
        sequence: "Volume Mute"
        context: Qt.ApplicationShortcut
        onActivated: Sound.change("mute")
    }

    Shortcut {
        sequences: [StandardKey.Close]
        // In a terminal, Ctrl+W takes away a word.
        enabled: window.openedApp !== "" && window.openedView !== "terminal"
        onActivated: window.requestHome()
    }
}
