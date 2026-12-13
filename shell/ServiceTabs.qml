pragma ComponentBehavior: Bound

import QtQuick
import "chats.js" as Chats

// Services on the web that are turned on, one tab each, and "+" which adds more:
// the chats of Squid and the mail of Robin Email.
FocusScope {
    id: tabbed

    // The app's name and icon, and everything that can be added to it, in the
    // form of chats.js.
    property string title
    property url icon
    property var services: []
    property string addName
    property string adderTitle
    property string emptyText
    // Loads all that are on at once, to count what is unread.
    property bool keepAll: false

    // Set by Main: whether web pages can be shown inside the window.
    property bool embedded: false
    readonly property var added: tabbed.services.filter(entry => Prefs[entry.key])
    property string current: added.length > 0 ? added[0].key : ""
    // What has been looked at stays loaded while the app is open.
    property var seen: ({})

    // Unread messages per service, and in all that are turned on.
    property var counts: ({})
    readonly property int unread: added.reduce((sum, entry) => sum + (counts[entry.key] ?? 0), 0)

    signal homeClicked()
    signal settingsClicked()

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

    function report(key, count) {
        counts = Object.assign({}, counts, { [key]: count })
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
        color: "#1b2742"

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    Row {
        id: heading

        x: 8
        y: 6
        spacing: 10

        HomeButton {
            id: homeButton

            objectName: "homeButton"
            onClicked: tabbed.homeClicked()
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
            color: "white"
            font.pixelSize: 22
            font.bold: true
        }
    }

    // The tabs and "+". They scroll sideways when the window is too narrow.
    Flickable {
        id: bar

        anchors.left: heading.right
        anchors.right: parent.right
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
                }
            }
            BarButton {
                objectName: tabbed.addName
                y: 4
                text: "+"
                onActiveFocusChanged: if (activeFocus) bar.reveal(this)
                onClicked: tabbed.openAdder()
            }
        }
    }

    Item {
        id: page

        anchors.fill: parent
        anchors.topMargin: 64
        // A web page is drawn on top of everything, so it steps aside for the list.
        visible: !adder.visible

        // All services, so that turning one on does not reload the others.
        Repeater {
            model: tabbed.services

            delegate: Item {
                id: service

                required property var modelData
                readonly property bool turnedOn: Prefs[modelData.key] === true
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
                    active: tabbed.embedded && service.turnedOn
                            && (tabbed.keepAll || tabbed.seen[service.modelData.key] === true)
                    source: "WebPage.qml"
                    // The type is unknown here, so as not to depend on QtWebView.
                    // qmllint disable missing-property
                    onLoaded: {
                        // Before the address, which starts the loading.
                        if (service.modelData.agent)
                            item.httpUserAgent = service.modelData.agent
                        item.start = service.modelData.url
                    }
                    // qmllint enable missing-property
                }

                Column {
                    anchors.centerIn: parent
                    spacing: 16
                    visible: !tabbed.embedded || view.status === Loader.Error

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: service.modelData.name + " opens in the computer's browser."
                        color: "#c8d3ea"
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
                color: "#c8d3ea"
                font.pixelSize: 20
            }
            BarButton {
                id: settingsButton

                objectName: "openSettings"
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Open Settings"
                onClicked: tabbed.settingsClicked()
            }
        }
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
                        checked: Prefs[modelData.key]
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
