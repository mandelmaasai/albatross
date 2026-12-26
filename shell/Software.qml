pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// One store, opened from the small icons around Apps on the home screen: Flathub
// or Debian's own archive. A search, and what it finds, to install. What is
// installed is looked after under Settings, Apps, which the gear in the corner
// goes to. One button at a time is highlighted; the arrows move between rows.
FocusScope {
    id: view

    objectName: "software"

    // "flathub" or "debian".
    property string tab: "flathub"
    readonly property var rows: tab === "debian" ? Packages.results : Flathub.results
    readonly property bool busy: Flathub.working !== "" || Packages.working !== ""
    // A restricted profile does not get here, but must not install if it did.
    readonly property bool allowed: account.role !== "restricted"
    // The row the keyboard was last on. -1: not in the list.
    property int row: -1

    signal homeClicked()
    // The gear: Settings, Apps.
    signal settingsClicked()

    Profiles {
        id: account
    }

    onTabChanged: {
        row = -1
        search.text = ""
    }

    function runSearch(text) {
        if (tab === "debian")
            Packages.search(text)
        else
            Flathub.search(text)
    }

    function focusRow(index) {
        if (rows.length === 0)
            return false
        const at = Math.max(0, Math.min(rows.length - 1, index))
        list.currentIndex = at
        list.positionViewAtIndex(at, ListView.Contain)
        list.forceLayout()
        const item = list.itemAtIndex(at)
        if (item)
            item.take()
        return item !== null
    }

    // Up from the search: the gear.
    function toTabs() {
        row = -1
        storeSettings.forceActiveFocus()
    }

    // Up from a row, or from the first one to the search.
    function up(index) {
        if (index > 0) {
            focusRow(index - 1)
        } else {
            row = -1
            search.forceActiveFocus()
        }
    }

    // Whether the app waits in its store's queue.
    function isQueued(app) {
        return (tab === "debian" ? Packages.queued : Flathub.queued).some(found => found.id === app.id)
    }

    // Installing is done here. What is installed already is removed under
    // Settings, Apps; opening an app is done from the home screen. While another is
    // being installed, the app is queued, and chosen again it is taken out of the queue.
    // One of Debian's queued is installed with the password already given.
    function act(app) {
        if (Flathub.working === app.id || Packages.working === app.id)
            return
        if (app.installed)
            settingsClicked()
        else if (isQueued(app))
            (tab === "debian" ? Packages : Flathub).unqueue(app.id)
        else if (tab === "debian" && Packages.working !== "")
            allowed ? Packages.enqueue(app.id) : debianSheet.ask("install", app)
        else if (tab === "debian")
            debianSheet.ask("install", app)
        else
            Flathub.install(app.id)
    }

    function afterSheet() {
        if (!focusRow(row))
            search.forceActiveFocus()
    }

    // A row that goes away takes the keyboard with it.
    onRowsChanged: {
        if (row >= 0)
            Qt.callLater(() => {
                // Not from the albatross: a list that is read anew while Esc is
                // held must not stop the app from closing.
                if (view.row >= 0 && !debianSheet.visible && !topBar.homeButton.activeFocus
                        && !view.focusRow(view.row))
                    search.forceActiveFocus()
            })
    }

    Component.onCompleted: {
        Flathub.refresh()
        Packages.refresh()
        search.forceActiveFocus()
    }

    Keys.onEscapePressed: event => {
        if (!event.isAutoRepeat)
            topBar.homeButton.startClosing()
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.page

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    AppBar {
        id: topBar

        width: parent.width
        title: view.tab === "debian" ? "Debian packages" : "Flathub"
        icon: view.tab === "debian" ? "images/services/debian.svg" : "images/services/flathub.svg"
        homeObjectName: "homeButton"
        following: storeSettings
        previous: storeSettings
        onHomeClicked: view.homeClicked()

        // A gear, as in the other apps: what is installed, and the stores, are
        // under Settings, Apps.
        ToolButton {
            id: storeSettings

            objectName: "cornerSettings"
            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            implicitWidth: 52
            implicitHeight: 52
            icon: "images/gear.svg"
            KeyNavigation.tab: topBar.homeButton
            KeyNavigation.backtab: topBar.switchButton
            Keys.onDownPressed: search.forceActiveFocus()
            onClicked: view.settingsClicked()
        }
    }

    Column {
        id: head

        anchors.top: topBar.bottom
        anchors.topMargin: 12
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(760, parent.width - 32)
        spacing: 8

        Row {
            spacing: 8

            Field {
                id: search

                inputName: "storeSearch"
                width: head.width - go.width - (lists.visible ? lists.width + 8 : 0) - 8
                placeholder: view.tab === "debian" ? "Search Debian's apps" : "Search Flathub"
                onAccepted: view.runSearch(text)
                KeyNavigation.tab: go
                Keys.onUpPressed: view.toTabs()
                Keys.onDownPressed: view.focusRow(0)
            }
            BarButton {
                id: go

                objectName: "storeGo"
                text: "Search"
                onClicked: view.runSearch(search.text)
                Keys.onUpPressed: view.toTabs()
                Keys.onLeftPressed: search.forceActiveFocus()
                Keys.onRightPressed: if (lists.visible) lists.forceActiveFocus()
                Keys.onDownPressed: view.focusRow(0)
            }
            // Debian's lists of what there is are fetched when asked for, and then
            // grow old.
            BarButton {
                id: lists

                objectName: "debianLists"
                visible: view.tab === "debian"
                text: Packages.working === "lists" ? "Updating…" : "Update lists"
                onClicked: if (!view.busy) debianSheet.ask("lists", null)
                Keys.onUpPressed: view.toTabs()
                Keys.onLeftPressed: go.forceActiveFocus()
                Keys.onDownPressed: view.focusRow(0)
            }
        }
        Text {
            objectName: "storeProblem"
            width: parent.width
            wrapMode: Text.Wrap
            visible: text !== ""
            textFormat: Text.PlainText
            text: [Flathub.problem, Packages.problem].filter(problem => problem !== "").join("\n")
            color: Theme.danger
            font.pixelSize: 16
        }
        Text {
            objectName: "storeNote"
            width: parent.width
            wrapMode: Text.Wrap
            visible: text !== ""
            textFormat: Text.PlainText
            text: view.tab === "debian"
                    ? (!Packages.available ? "Debian's apps are for the installed Albatross."
                       : Packages.searching ? "Searching…"
                       : Packages.searched === ""
                         ? "Type what you are looking for. Some of what is found is a program "
                           + "without a window, and cannot be opened from here."
                       : Packages.results.length === 0
                         ? "No apps found. The lists may be old: use Update lists." : "")
                  : !Flathub.available ? "Apps need Flatpak, which is not on this computer."
                  : Flathub.searching ? "Searching… The first search fetches the catalogue and takes a while."
                  : Flathub.searched === "" ? "Type what you are looking for."
                  : Flathub.results.length === 0 ? "No apps found." : ""
            color: Theme.muted
            font.pixelSize: 17
        }
    }

    ListView {
        id: list

        objectName: "storeList"
        anchors.top: head.bottom
        anchors.topMargin: 8
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: head.width
        clip: true
        spacing: 6
        boundsBehavior: Flickable.StopAtBounds
        // Not the list itself, which would lose the highlight when it changes.
        model: view.rows.length

        delegate: Rectangle {
            id: entry

            required property int index
            readonly property var app: view.rows[index] ?? ({})
            readonly property bool installed: app.installed === true
            readonly property bool busy: app.id !== undefined
                                         && (Flathub.working === app.id || Packages.working === app.id)
            readonly property int percent: Flathub.working === app.id ? Flathub.percent
                                                                      : Packages.percent
            readonly property bool queued: app.id !== undefined && view.isQueued(app)

            function take() {
                mainButton.forceActiveFocus()
            }

            objectName: "store-" + app.id
            width: list.width
            height: 68
            radius: 12
            color: Theme.panel
            border.color: Theme.line
            border.width: 2

            Image {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                source: entry.app.icon ? RoundIcons.of(entry.app.icon) : "images/apps/software.svg"
                sourceSize: Qt.size(44, 44)
                width: 44
                height: 44
            }
            Column {
                anchors.left: parent.left
                anchors.leftMargin: 70
                anchors.right: buttons.left
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter

                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    // Written by whoever made the app.
                    textFormat: Text.PlainText
                    text: entry.app.name ?? ""
                    color: Theme.text
                    font.pixelSize: 18
                }
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: entry.app.summary ?? ""
                    color: Theme.muted
                    font.pixelSize: 15
                }
            }
            Row {
                id: buttons

                anchors.right: parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8

                BarButton {
                    id: mainButton

                    objectName: "act-" + entry.app.id
                    // Under the pointer or the keyboard, a queued one offers to be taken out.
                    readonly property bool cancels: entry.queued && (pointedAt || activeFocus)

                    // Installed: pressed, it goes to Settings, Apps, where it is removed.
                    text: entry.busy ? (entry.installed ? "Removing…"
                                        : entry.percent >= 0 ? "Installing… " + entry.percent + "%"
                                                             : "Installing…")
                          : cancels ? "Cancel"
                          : entry.queued ? "Queued"
                          : entry.installed ? "Installed" : "Install"
                    checked: entry.installed && !entry.busy
                    danger: cancels
                    onActiveFocusChanged: {
                        if (activeFocus)
                            view.row = entry.index
                    }
                    onClicked: view.act(entry.app)
                    Keys.onUpPressed: view.up(entry.index)
                    Keys.onDownPressed: view.focusRow(entry.index + 1)
                }
            }
        }
    }

    DebianSheet {
        id: debianSheet

        allowed: view.allowed
        onClosed: {
            if (action === "lists")
                search.forceActiveFocus()
            else
                view.afterSheet()
        }
    }
}
