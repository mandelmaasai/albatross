pragma ComponentBehavior: Bound

import QtQuick
import "chats.js" as Chats

// Services on the web that are turned on, one tab each, and "+" which adds more:
// the chats of Squid and the mail of Emails.
FocusScope {
    id: tabbed

    // The app's name and icon, and everything that can be added to it, in the
    // form of chats.js.
    property string title
    property url icon
    property var services: []
    // Whether one of them is turned on.
    property var isOn: key => Prefs[key] === true
    // A button for Settings in the top right corner, where the services are chosen
    // instead of with "+". Then there is no addName.
    property bool cornerSettings: false
    property string addName
    property string adderTitle
    property string emptyText
    // What On Deck calls something from here: "chat" or "mail".
    property string deckKind
    // Loads all that are on at once, to count what is unread.
    property bool keepAll: false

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

    signal homeClicked()
    // To Settings, and to the block there with this title unless it is empty.
    signal settingsClicked(string block)
    // A service has more unread than before: {key, name, icon, ...} as in chats.js.
    signal grew(var service, int count)

    function select(key) {
        current = key
        seen = Object.assign({ [key]: true }, seen)
    }

    // Called when the app comes into view. It may have been running unseen.
    function open() {
        adder.visible = false
        focusCurrent()
    }

    // Shows the chosen service, or the first one, and puts the keyboard on its tab.
    function focusCurrent() {
        if (added.length === 0) {
            settingsButton.forceActiveFocus()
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

    function openAdder() {
        adder.visible = true
        choices.itemAt(0).forceActiveFocus()
    }

    function closeAdder() {
        adder.visible = false
        focusCurrent()
    }

    // Turns a service on or off. A new one is shown once the list is closed.
    function toggle(key) {
        Prefs[key] = !Prefs[key]
        if (Prefs[key])
            current = key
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

    // The white bar, as AppBar has.
    Rectangle {
        width: parent.width
        height: Theme.barHeight
        color: Theme.panel

        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 2
            color: Theme.line
        }
    }

    Row {
        id: heading

        x: 8
        y: Math.floor((Theme.barHeight - 52) / 2)
        spacing: 10

        HomeButton {
            id: homeButton

            objectName: "homeButton"
            onClicked: tabbed.homeClicked()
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
            color: Theme.text
            font.pixelSize: 22
            font.bold: true
        }
    }

    // The tabs and "+". They scroll sideways when the window is too narrow.
    Flickable {
        id: bar

        anchors.left: heading.right
        anchors.right: tabbed.cornerSettings ? cornerButton.left
                       : !deckButton.visible ? parent.right
                       : tabbed.hasClient(tabbed.current) ? parent.right : deckButton.left
        anchors.rightMargin: tabbed.cornerSettings || !deckButton.visible
                             || !tabbed.hasClient(tabbed.current) ? 8 : 360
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
            BarButton {
                objectName: tabbed.addName
                visible: tabbed.addName !== ""
                y: 4
                text: "+"
                onActiveFocusChanged: if (activeFocus) bar.reveal(this)
                onClicked: tabbed.openAdder()
            }
        }
    }

    // A gear, as Settings has on the home screen.
    ToolButton {
        id: cornerButton

        objectName: "cornerSettings"
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: heading.verticalCenter
        implicitWidth: 52
        implicitHeight: 52
        visible: tabbed.cornerSettings
        icon: "images/gear.svg"
        onClicked: tabbed.settingsClicked("")
    }

    BarButton {
        id: deckButton

        // Says for a moment that it was done.
        property bool added: false

        objectName: "addToDeck"
        picture: "images/apps/ondeck.svg"
        anchors.right: parent.right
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
        // A web page is drawn on top of everything, so it steps aside for the list.
        visible: !adder.visible && !deckSheet.visible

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
                    // All of them, when they are to tell about new messages.
                    active: tabbed.embedded && service.turnedOn && service.clientFile === ""
                            && (tabbed.keepAll || tabbed.seen[service.modelData.key] === true)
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
                        item.settingsAsked?.connect(block => tabbed.settingsClicked(block))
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

        Column {
            anchors.centerIn: parent
            spacing: 16
            visible: tabbed.added.length === 0

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: tabbed.emptyText
                color: Theme.muted
                font.pixelSize: 20
            }
            BarButton {
                id: settingsButton

                objectName: "openSettings"
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Open Settings"
                onClicked: tabbed.settingsClicked("")
            }
        }
    }

    DeckSheet {
        id: deckSheet

        onAccepted: text => {
            Deck.add({ kind: tabbed.deckKind, title: text, service: tabbed.current,
                       address: tabbed.marked })
            deckButton.added = true
            addedTimer.restart()
            tabbed.focusCurrent()
        }
        onCancelled: tabbed.focusCurrent()
    }

    Sheet {
        id: adder

        objectName: "adder"
        title: tabbed.adderTitle
        panelWidth: 600
        panelHeight: 420
        onDismissed: tabbed.closeAdder()

        Column {
            anchors.fill: parent
            spacing: 16

            Grid {
                id: grid

                width: parent.width
                columns: 2
                spacing: 10

                Repeater {
                    id: choices

                    model: tabbed.services

                    delegate: Toggle {
                        required property int index
                        required property var modelData

                        objectName: "add-" + modelData.key
                        icon: modelData.icon
                        width: (grid.width - grid.spacing) / 2
                        text: modelData.name
                        checked: tabbed.isOn(modelData.key)
                        onToggled: tabbed.toggle(modelData.key)

                        // Arrows as in the grid, Tab through everything.
                        Keys.onLeftPressed: adder.focusChoice(index - 1)
                        Keys.onRightPressed: adder.focusChoice(index + 1)
                        Keys.onUpPressed: adder.focusChoice(index - grid.columns)
                        Keys.onDownPressed: adder.focusChoice(index + grid.columns)
                        Keys.onTabPressed: adder.focusChoice(index + 1)
                        Keys.onBacktabPressed: adder.focusChoice(index - 1)
                    }
                }
            }
            BarButton {
                id: done

                objectName: "addDone"
                anchors.right: parent.right
                text: "Done"
                onClicked: tabbed.closeAdder()
                Keys.onUpPressed: adder.focusChoice(choices.count - 1)
                Keys.onLeftPressed: adder.focusChoice(choices.count - 1)
                Keys.onTabPressed: adder.focusChoice(0)
                Keys.onBacktabPressed: adder.focusChoice(choices.count - 1)
            }
        }

        // Past either end of the list is the Done button.
        function focusChoice(i) {
            if (i < 0 || i >= choices.count)
                done.forceActiveFocus()
            else
                choices.itemAt(i).forceActiveFocus()
        }
    }
}
