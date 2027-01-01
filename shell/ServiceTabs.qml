pragma ComponentBehavior: Bound

import QtQuick
import "chats.js" as Chats

// Services on the web that are turned on, one tab each, and a gear in the corner
// with a list where they are added and removed: the chats of Squid and the mail of
// Emails.
FocusScope {
    id: tabbed

    // The app's name and icon, and everything that can be added to it, in the
    // form of chats.js.
    property string title
    property url icon
    property var services: []
    // Whether one of them is turned on.
    property var isOn: key => Prefs[key] === true
    // What the app is, in two sentences to the user: shown under its picture while
    // nothing is added, and in About.
    property string welcome
    // For the picture (ServiceBanner): the services as {key, icon, color}, what they say,
    // and the app's own picture in the middle.
    property var bannerServices: []
    property var bannerLines: []
    property url bannerCenter: icon
    // What On Deck calls something from here: "chat" or "mail".
    property string deckKind
    // Which of those that are on are loaded at once, unseen, to count what is unread.
    property var keep: key => false

    // Set by Main: whether web pages can be shown inside the window.
    property bool embedded: false
    readonly property var added: tabbed.services.filter(entry => isOn(entry.key))
    property string current: added.length > 0 ? added[0].key : ""
    // What has been looked at stays loaded while the app is open.
    property var seen: ({})

    // Unread messages per service, and in all that are turned on.
    property var counts: ({})
    readonly property int unread: added.reduce((sum, entry) => sum + (counts[entry.key] ?? 0), 0)

    // The file with Albatross's own view of a service, or empty for its web
    // page. And whether there is one to go back to.
    property var clientFor: key => ""
    property var hasClient: key => false
    readonly property bool ownClient: current !== "" && clientFor(current) !== ""

    // Where a page is to go once it has been loaded.
    property var wanted: ({})
    // What a view of our own is to show once it has been loaded.
    property var wantedItems: ({})
    // The address of the page that is being put on deck.
    property string marked: ""

    // The gear's list, {key, label}, such as Add account; the app does what is chosen.
    property var gearMenu: []

    // The picture the app greets with as it is started (Welcome.qml), its key in
    // Prefs.quietWelcomes, and where in it the buttons are drawn; none for no greeting.
    property url welcomePicture: ""
    // For an app without a painted picture (Welcome.qml).
    property string welcomeTitle: ""
    property string welcomeTagline: ""
    property url welcomeIcon: ""
    property string welcomeKey: ""
    property rect welcomeTourPlace: Qt.rect(646, 652, 380, 90)
    property rect welcomeNeverPlace: Qt.rect(666, 816, 336, 60)
    // About shows this picture, of this size, in place of the moving one, if there is one.
    property url aboutPicture: ""
    property size aboutDrawn: Qt.size(1332, 560)
    // Take a tour under the ?, as steps for Tour.qml; none for no tour.
    property var tourSteps: []
    // Getting started under the ?, as steps for GettingStarted.qml; none for no list.
    property var startSteps: []
    // For the tour to point at.
    readonly property alias gearButton: cornerButton
    readonly property alias tabsRow: tabRow
    readonly property alias firstAccountButton: addFirstButton
    readonly property alias questionButton: helpButton
    // Greeted since the app was started: it may stay loaded unseen when it is left.
    property bool greeted: false

    signal homeClicked()
    // Chosen in the gear's list.
    signal gearChosen(string key)
    // A step of Getting started that is done from here was chosen.
    signal startChosen(string key)
    // A mail being written asks for the signature, which there is none of yet.
    signal signatureAsked()
    // A service has more unread than before: {key, name, icon, ...} as in chats.js.
    signal grew(var service, int count)

    function select(key) {
        current = key
        seen = Object.assign({ [key]: true }, seen)
    }

    // Called when the app comes into view. It may have been running unseen.
    function open() {
        focusCurrent()
        if (!greeted && welcomeKey !== "") {
            greeted = true
            welcome.greet()
        }
    }

    // Shows the chosen service, or the first one, and puts the keyboard on its tab.
    function focusCurrent() {
        // The welcome or the tour keeps the keys while it is there.
        if (welcome.visible) {
            welcome.forceActiveFocus()
            return
        }
        if (tour.visible)
            return
        if (added.length === 0) {
            addFirstButton.forceActiveFocus()
            return
        }
        const index = Math.max(0, added.findIndex(entry => entry.key === current))
        select(added[index].key)
        tabs.itemAt(index).forceActiveFocus()
    }

    // Albatross's own view of a service, or null if it is not loaded.
    function clientOf(key) {
        for (let i = 0; i < pages.count; ++i) {
            const service = pages.itemAt(i)
            if (service.modelData.key === key)
                return service.own
        }
        return null
    }

    // Shows what On Deck points at.
    function showItem(item) {
        // It may have been removed since.
        if (!isOn(item.service)) {
            focusCurrent()
            return
        }
        if (clientFor(item.service) === "" || (!item.ref && !item.chat)) {
            showPage(item.service, item.address ?? "")
            return
        }
        current = item.service
        focusCurrent()
        const client = clientOf(item.service)
        if (client)
            client.show(item)
        else
            wantedItems[item.service] = item
    }

    // The web page of a service, or null if it is not loaded.
    function webOf(key) {
        for (let i = 0; i < pages.count; ++i) {
            const service = pages.itemAt(i)
            if (service.modelData.key === key)
                return service.web
        }
        return null
    }

    // Puts what is shown on deck. What is selected on the page is suggested as
    // the text, otherwise the page's title.
    function askForDeck() {
        const web = webOf(current)
        marked = ""
        if (!web) {
            deckSheet.ask("")
            return
        }
        const address = web.url.toString()
        marked = address.startsWith("https://") ? address : ""
        web.runJavaScript("window.getSelection().toString()", selected => {
            // Without the number of unread, and on one line.
            const text = String(selected || web.title).replace(/^\(\d+\+?\)\s*/, "")
            deckSheet.ask(text.replace(/\s+/g, " ").trim().slice(0, 200))
        })
    }

    // Shows a service at an address that On Deck has kept.
    function showPage(key, address) {
        const web = webOf(key)
        if (address.startsWith("https://")) {
            if (!web)
                wanted[key] = address
            else if (web.url.toString() !== address)
                web.url = address
        }
        current = key
        focusCurrent()
    }

    function report(key, count) {
        const before = counts[key] ?? 0
        counts = Object.assign({}, counts, { [key]: count })
        if (count > before)
            grew(services.find(entry => entry.key === key), count)
    }

    Keys.onEscapePressed: event => {
        if (!event.isAutoRepeat)
            homeButton.startClosing()
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.page

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    // The dark green bar, as AppBar has.
    Rectangle {
        width: parent.width
        height: Theme.barHeight
        color: Theme.bar
    }

    Row {
        id: heading

        x: 8
        y: Math.floor((Theme.barHeight - 52) / 2)
        spacing: 10

        HomeButton {
            id: homeButton

            objectName: "homeButton"
            onClicked: {
                // Left: started again, it greets again.
                tabbed.greeted = false
                tabbed.homeClicked()
            }
        }
        SwitchButton {
            objectName: "switchButton"
            onClicked: Switching.asked()
        }
        Image {
            anchors.verticalCenter: parent.verticalCenter
            source: tabbed.icon
            sourceSize: Qt.size(40, 40)
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            rightPadding: 16
            text: tabbed.title
            color: Theme.onDark
            font.pixelSize: 22
            font.bold: true
        }
    }

    // The tabs. They scroll sideways when the window is too narrow.
    Flickable {
        id: bar

        anchors.left: heading.right
        anchors.right: deckButton.visible ? (ownViewButton.visible ? ownViewButton.left : deckButton.left)
                       : cornerButton.left
        anchors.rightMargin: 8
        y: 4
        height: 56
        clip: true
        contentWidth: tabRow.width + 8
        boundsBehavior: Flickable.StopAtBounds

        function reveal(item) {
            if (item.x < contentX)
                contentX = Math.max(0, item.x - 4)
            else if (item.x + item.width + 8 > contentX + width)
                contentX = item.x + item.width + 8 - width
        }

        Row {
            id: tabRow

            x: 4
            height: parent.height
            spacing: 10

            Repeater {
                id: tabs

                model: tabbed.added

                delegate: BarButton {
                    required property var modelData

                    objectName: "tab-" + modelData.key
                    y: 4
                    text: modelData.name
                    icon: modelData.icon
                    checked: tabbed.current === modelData.key
                    onActiveFocusChanged: if (activeFocus) bar.reveal(this)
                    onClicked: tabbed.select(modelData.key)
                    Keys.onDownPressed: {
                        tabbed.select(modelData.key)
                        tabbed.clientOf(modelData.key)?.enter()
                    }
                }
            }
        }
    }

    // A gear, as Settings has on the home screen.
    ToolButton {
        id: cornerButton

        objectName: "cornerSettings"
        anchors.right: helpButton.left
        anchors.rightMargin: 8
        anchors.verticalCenter: heading.verticalCenter
        implicitWidth: 52
        implicitHeight: 52
        icon: "images/gear.svg"
        Keys.onRightPressed: helpButton.forceActiveFocus()
        Keys.onDownPressed: gearList.open()
        onClicked: gearList.visible ? gearList.close() : gearList.open()

        DropMenu {
            id: gearList

            objectName: "gearMenu"
            from: cornerButton
            entries: tabbed.gearMenu
            onChosen: key => tabbed.gearChosen(key)
        }
    }

    // The ? for help at the far right, as in AppBar.
    HelpButton {
        id: helpButton

        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: heading.verticalCenter
        app: tabbed.title
        hasAbout: tabbed.welcome !== ""
        hasTour: tabbed.tourSteps.length > 0
        hasStart: tabbed.startSteps.length > 0
        Keys.onLeftPressed: cornerButton.forceActiveFocus()
        onChosen: key => {
            if (key === "about")
                aboutSheet.begin()
            else if (key === "tour")
                tour.begin(helpButton)
            else if (key === "start")
                gettingStarted.begin(helpButton)
        }
    }

    BarButton {
        id: deckButton

        // Says for a moment that it was done.
        property bool added: false

        objectName: "addToDeck"
        picture: "images/apps/ondeck.png"
        anchors.right: cornerButton.left
        anchors.rightMargin: 8
        y: 8
        // A view of our own puts single messages on deck itself.
        visible: tabbed.added.length > 0 && !tabbed.ownClient
        implicitWidth: 150
        text: added ? "✓ Added" : "On Deck"
        onClicked: tabbed.askForDeck()

        Timer {
            id: addedTimer

            interval: 2000
            onTriggered: deckButton.added = false
        }
    }

    BarButton {
        id: ownViewButton

        objectName: "ownView"
        anchors.right: deckButton.left
        anchors.rightMargin: 8
        y: 8
        visible: deckButton.visible && tabbed.hasClient(tabbed.current)
        text: "Use Albatross's view"
        onClicked: Prefs[tabbed.current + "Web"] = false
    }

    Item {
        id: page

        anchors.fill: parent
        anchors.topMargin: Theme.barHeight
        // A web page is drawn on top of everything, so it steps aside for the list, and
        // for the welcome, the tour and the help.
        visible: !deckSheet.visible && (tabbed.ownClient || tabbed.added.length === 0
                                        || !(welcome.visible || tour.visible || helpButton.showing
                                             || gettingStarted.visible))

        // All services, so that turning one on does not reload the others.
        Repeater {
            id: pages

            model: tabbed.services

            delegate: Item {
                id: service

                readonly property Item web: view.item as Item
                readonly property Item own: client.item as Item
                readonly property string clientFile: tabbed.clientFor(modelData.key)

                required property var modelData
                readonly property bool turnedOn: tabbed.isOn(modelData.key)
                // qmllint disable missing-property
                readonly property int unread: Chats.unreadIn(view.item?.title ?? "")
                // qmllint enable missing-property

                anchors.fill: parent
                visible: turnedOn && tabbed.current === modelData.key
                onUnreadChanged: tabbed.report(modelData.key, unread)

                Loader {
                    id: view

                    anchors.fill: parent
                    // Also unseen, for those that are to tell about new messages.
                    active: tabbed.embedded && service.turnedOn && service.clientFile === ""
                            && (tabbed.keep(service.modelData.key)
                                || tabbed.seen[service.modelData.key] === true)
                    source: "WebPage.qml"
                    // The type is unknown here, so as not to depend on QtWebView.
                    // qmllint disable missing-property
                    onLoaded: {
                        // Before the address, which starts the loading.
                        if (service.modelData.agent)
                            item.httpUserAgent = service.modelData.agent
                        const key = service.modelData.key
                        item.start = tabbed.wanted[key] ?? service.modelData.url
                        delete tabbed.wanted[key]
                    }
                    // qmllint enable missing-property
                }
                Loader {
                    id: client

                    anchors.fill: parent
                    active: service.turnedOn && service.clientFile !== ""
                            && tabbed.seen[service.modelData.key] === true
                    source: service.clientFile
                    onLoaded: {
                        const key = service.modelData.key
                        // The type differs from service to service.
                        // qmllint disable missing-property
                        item.service = key
                        item.signatureAsked?.connect(() => tabbed.signatureAsked())
                        if (tabbed.wantedItems[key]) {
                            item.show(tabbed.wantedItems[key])
                            delete tabbed.wantedItems[key]
                        }
                        // qmllint enable missing-property
                    }
                }
                Column {
                    anchors.centerIn: parent
                    spacing: 16
                    visible: service.clientFile === ""
                             && (!tabbed.embedded || view.status === Loader.Error)

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: service.modelData.name + " opens in the computer's browser."
                        color: Theme.muted
                        font.pixelSize: 18
                    }
                    BarButton {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "Open"
                        onClicked: Qt.openUrlExternally(service.modelData.url)
                    }
                }
            }
        }

        // Nothing added yet: what the app is, and the way on.
        Column {
            objectName: "welcome"
            anchors.centerIn: parent
            width: Math.min(720, parent.width - 64)
            spacing: 18
            visible: tabbed.added.length === 0

            ServiceBanner {
                objectName: "welcomeBanner"
                width: parent.width
                services: tabbed.bannerServices
                lines: tabbed.bannerLines
                center: tabbed.bannerCenter
            }
            Text {
                objectName: "welcomeTitle"
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: "Welcome to " + tabbed.title
                color: Theme.text
                font.pixelSize: 26
                font.bold: true
            }
            Text {
                objectName: "welcomeText"
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: tabbed.welcome
                color: Theme.label
                font.pixelSize: 18
            }
            BarButton {
                id: addFirstButton

                objectName: "addFirstAccount"
                anchors.horizontalCenter: parent.horizontalCenter
                primary: true
                text: "Add account…"
                onClicked: tabbed.gearChosen("add")
            }
        }
    }

    DeckSheet {
        id: deckSheet

        onAccepted: text => {
            Deck.add({ kind: tabbed.deckKind, title: text, service: tabbed.current,
                       address: tabbed.marked })
            Prefs.finishStep(tabbed.objectName + "/deck")
            deckButton.added = true
            addedTimer.restart()
            tabbed.focusCurrent()
        }
        onCancelled: tabbed.focusCurrent()
    }

    // About the app, from the ?: the same picture and words as the welcome.
    Sheet {
        id: aboutSheet

        function begin() {
            visible = true
            forceActiveFocus()
        }

        objectName: "aboutSheet"
        title: "About " + tabbed.title
        closable: true
        panelWidth: tabbed.aboutPicture.toString() !== "" ? 760 : 640
        panelHeight: 64 + aboutContent.implicitHeight + 24
        onDismissed: {
            visible = false
            helpButton.forceActiveFocus()
        }

        Column {
            id: aboutContent

            width: parent.width
            spacing: 16

            ServiceBanner {
                objectName: "aboutBanner"
                visible: tabbed.aboutPicture.toString() === ""
                width: parent.width
                services: tabbed.bannerServices
                lines: tabbed.bannerLines
                center: tabbed.bannerCenter
            }
            // The picture the app greets with, without its buttons.
            Rectangle {
                visible: tabbed.aboutPicture.toString() !== ""
                width: parent.width
                height: visible ? Math.round(width * tabbed.aboutDrawn.height / tabbed.aboutDrawn.width) : 0
                clip: true
                color: Theme.night

                Image {
                    objectName: "aboutPicture"
                    anchors.fill: parent
                    // Read only while shown, and not kept afterwards.
                    source: aboutSheet.visible ? tabbed.aboutPicture : ""
                    asynchronous: true
                    cache: false
                    smooth: true
                    fillMode: Image.PreserveAspectCrop
                }
            }
            Text {
                objectName: "aboutText"
                width: parent.width
                wrapMode: Text.Wrap
                text: tabbed.welcome
                color: Theme.text
                font.pixelSize: 18
            }
        }
    }

    // Getting started, under the ?, with the app's steps.
    GettingStarted {
        id: gettingStarted

        app: tabbed.title
        steps: tabbed.startSteps
        onChosen: key => tabbed.startChosen(key)
    }

    // Take a tour, under the ?, with the app's steps.
    Tour {
        id: tour

        objectName: tabbed.objectName + "Tour"
        steps: tabbed.tourSteps
        onEnded: {
            if (!helpButton.activeFocus)
                tabbed.focusCurrent()
        }
    }

    // As the app is started, until it is turned off.
    Welcome {
        id: welcome

        objectName: tabbed.objectName + "Welcome"
        picture: tabbed.welcomePicture
        app: tabbed.welcomeKey
        title: tabbed.welcomeTitle
        tagline: tabbed.welcomeTagline
        icon: tabbed.welcomeIcon
        tourPlace: tabbed.welcomeTourPlace
        neverPlace: tabbed.welcomeNeverPlace
        onTourWanted: tour.begin(null)
        onDismissed: tabbed.focusCurrent()
    }
}
