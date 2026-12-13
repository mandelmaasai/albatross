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

    // Only the prototype on Mac shows web pages itself.
    property bool embeddedBrowser: Qt.platform.os === "osx"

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

    function openFromDeck(item) {
        if (item.kind === "file") {
            open({ name: "Diggy", view: "files", path: item.path })
        } else {
            const mail = item.kind === "mail"
            // It was asked for, also if it has been removed since.
            Prefs[item.service] = true
            open({ name: mail ? "Robin Email" : "Squid", view: item.kind })
            const tabs = mail ? mailLoader.item : squidLoader.item
            // qmllint disable missing-property
            if (tabs)
                tabs.showPage(item.service, item.address ?? "")
            // qmllint enable missing-property
        }
        backToDeck = true
    }

    function showRecent(index) {
        // qmllint disable missing-property
        ring.openFan(index, recentLoader.item
                     ? recentLoader.item.recent(4, Apps.list[index].ending) : [])
        // qmllint enable missing-property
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
            switch (event.key) {
            case Qt.Key_Left: ring.move(-1, 0); break
            case Qt.Key_Right: ring.move(1, 0); break
            case Qt.Key_Up: ring.move(0, -1); break
            case Qt.Key_Down: ring.move(0, 1); break
            case Qt.Key_Tab: ring.step(1); break
            case Qt.Key_Backtab: ring.step(-1); break
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                if (!event.isAutoRepeat)
                    ring.activate()
                break
            case Qt.Key_F11:
                window.visibility = window.visibility === Window.FullScreen
                        ? Window.Windowed : Window.FullScreen
                break
            default: return
            }
            event.accepted = true
        }

        Image {
            x: 24
            y: 20
            opacity: 0.6
            source: "images/bird.svg"
            sourceSize: Qt.size(80, 40)
        }

        Ring {
            id: ring

            anchors.fill: parent
            apps: Apps.list
            backdrop: wallpaper
            onDeck: Deck.count
            // qmllint disable missing-property
            unread: squidLoader.item ? squidLoader.item.unread : 0
            // qmllint enable missing-property
            onActivated: app => window.open(app)
            onRecentRequested: index => window.showRecent(index)
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 668
            width: warning.implicitWidth + 40
            height: 40
            radius: 20
            color: "#b3261e"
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
            color: "#d0182238"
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
                    color: "white"
                    font.pixelSize: 40
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: filesLoader.status === Loader.Error
                            ? window.openedApp + " needs the built program. Start Albatross with ./run.sh"
                            : window.openedUrl !== ""
                              ? "DuckDuckGo opens in the computer's browser."
                              : "This app will start here later."
                    color: "#c8d3ea"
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
        readonly property bool listening: Prefs.notices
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

    Shortcut {
        sequences: [StandardKey.Close]
        enabled: window.openedApp !== ""
        onActivated: window.requestHome()
    }
}
