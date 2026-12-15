pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// Apps from Flathub: the installed ones, and a search for more. One button at a
// time is highlighted; the arrows move between rows and the buttons in them.
FocusScope {
    id: view

    objectName: "software"

    // "installed" or "flathub".
    property string tab: "installed"
    readonly property var rows: tab === "installed" ? Flathub.installed : Flathub.results
    // The row and button the keyboard was last on. -1: not in the list.
    property int row: -1
    property int column: 0
    // Just started, and its window not yet there.
    property string opening: ""
    // What is about to be removed, as {id, name}.
    property var removing: null

    signal homeClicked()

    function showTab(name) {
        tab = name
        row = -1
        if (name === "flathub")
            search.forceActiveFocus()
    }

    function focusRow(index, button) {
        if (rows.length === 0)
            return false
        const at = Math.max(0, Math.min(rows.length - 1, index))
        list.currentIndex = at
        list.positionViewAtIndex(at, ListView.Contain)
        list.forceLayout()
        const item = list.itemAtIndex(at)
        if (item)
            item.take(button)
        return item !== null
    }

    function toTabs() {
        row = -1
        if (tab === "installed")
            installedTab.forceActiveFocus()
        else
            flathubTab.forceActiveFocus()
    }

    // Up from a row, or from the first one to what is above the list.
    function up(index) {
        if (index > 0) {
            focusRow(index - 1, column)
        } else if (tab === "flathub") {
            row = -1
            search.forceActiveFocus()
        } else {
            toTabs()
        }
    }

    function act(app) {
        if (Flathub.working !== "")
            return
        if (tab === "installed" || app.installed) {
            opening = app.id
            opened.restart()
            Flathub.open(app.id)
        } else {
            Flathub.install(app.id)
        }
    }

    function askToRemove(app) {
        removing = { id: app.id, name: app.name }
        sheet.visible = true
        keep.forceActiveFocus()
    }

    function closeSheet() {
        sheet.visible = false
        if (!focusRow(row, column))
            toTabs()
    }

    // A row that goes away takes the keyboard with it.
    onRowsChanged: {
        if (row >= 0)
            Qt.callLater(() => {
                if (view.row >= 0 && !sheet.visible && !view.focusRow(view.row, view.column))
                    view.toTabs()
            })
    }

    Component.onCompleted: {
        Flathub.refresh()
        installedTab.forceActiveFocus()
    }

    Keys.onEscapePressed: event => {
        if (!event.isAutoRepeat)
            topBar.homeButton.startClosing()
    }

    Timer {
        id: opened

        interval: 4000
        onTriggered: view.opening = ""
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
        title: "Apps"
        icon: "images/apps/software.svg"
        homeObjectName: "homeButton"
        following: installedTab
        previous: flathubTab
        onHomeClicked: view.homeClicked()

        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10

            BarButton {
                id: installedTab

                objectName: "tab-installed"
                text: "Installed"
                checked: view.tab === "installed"
                onClicked: {
                    forceActiveFocus()
                    view.showTab("installed")
                }
                KeyNavigation.right: flathubTab
                KeyNavigation.left: topBar.homeButton
                Keys.onDownPressed: {
                    view.tab = "installed"
                    view.focusRow(0, 0)
                }
            }
            BarButton {
                id: flathubTab

                objectName: "tab-flathub"
                text: "Flathub"
                checked: view.tab === "flathub"
                onClicked: view.showTab("flathub")
                KeyNavigation.left: installedTab
                Keys.onDownPressed: view.showTab("flathub")
            }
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
            visible: view.tab === "flathub"
            spacing: 8

            Field {
                id: search

                inputName: "storeSearch"
                width: head.width - go.width - 8
                placeholder: "Search Flathub"
                onAccepted: Flathub.search(text)
                KeyNavigation.tab: go
                Keys.onUpPressed: view.toTabs()
                Keys.onDownPressed: view.focusRow(0, 0)
            }
            BarButton {
                id: go

                objectName: "storeGo"
                text: "Search"
                onClicked: Flathub.search(search.text)
                Keys.onUpPressed: view.toTabs()
                Keys.onLeftPressed: search.forceActiveFocus()
                Keys.onDownPressed: view.focusRow(0, 0)
            }
        }
        Text {
            objectName: "storeProblem"
            width: parent.width
            wrapMode: Text.Wrap
            visible: text !== ""
            textFormat: Text.PlainText
            text: Flathub.problem
            color: Theme.danger
            font.pixelSize: 16
        }
        Text {
            objectName: "storeNote"
            width: parent.width
            wrapMode: Text.Wrap
            visible: text !== ""
            textFormat: Text.PlainText
            text: !Flathub.available ? "Apps need Flatpak, which is not on this computer."
                  : view.tab === "installed"
                    ? (Flathub.installed.length === 0 ? "No apps installed yet. Find some under Flathub." : "")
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
            readonly property bool installed: view.tab === "installed" || app.installed === true
            readonly property bool busy: Flathub.working === app.id && app.id !== undefined

            function take(button) {
                if (button === 1 && removeButton.visible)
                    removeButton.forceActiveFocus()
                else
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
                source: entry.app.icon || "images/apps/software.svg"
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
                    text: view.tab === "installed"
                          ? [entry.app.version, entry.app.size].filter(part => part).join(" · ")
                          : entry.app.summary ?? ""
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
                    text: entry.busy ? (entry.installed ? "Removing…" : "Installing…")
                          : view.opening === entry.app.id ? "Opening…"
                          : entry.installed ? "Open" : "Install"
                    onActiveFocusChanged: {
                        if (activeFocus) {
                            view.row = entry.index
                            view.column = 0
                        }
                    }
                    onClicked: view.act(entry.app)
                    Keys.onUpPressed: view.up(entry.index)
                    Keys.onDownPressed: view.focusRow(entry.index + 1, 0)
                    Keys.onRightPressed: entry.take(1)
                }
                BarButton {
                    id: removeButton

                    objectName: "remove-" + entry.app.id
                    visible: view.tab === "installed" && !entry.busy
                    text: "Remove"
                    onActiveFocusChanged: {
                        if (activeFocus) {
                            view.row = entry.index
                            view.column = 1
                        }
                    }
                    onClicked: view.askToRemove(entry.app)
                    Keys.onUpPressed: view.up(entry.index)
                    Keys.onDownPressed: view.focusRow(entry.index + 1, 1)
                    Keys.onLeftPressed: mainButton.forceActiveFocus()
                }
            }
        }
    }

    Sheet {
        id: sheet

        title: "Remove?"
        panelHeight: 210
        onDismissed: view.closeSheet()

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: "“" + (view.removing?.name ?? "") + "” is removed from this computer. "
                  + "Your files in Diggy stay."
            color: Theme.label
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: keep

                objectName: "keepApp"
                text: "Cancel"
                KeyNavigation.tab: confirm
                KeyNavigation.backtab: confirm
                KeyNavigation.right: confirm
                onClicked: view.closeSheet()
            }
            BarButton {
                id: confirm

                objectName: "confirmRemove"
                text: "Remove"
                KeyNavigation.tab: keep
                KeyNavigation.backtab: keep
                KeyNavigation.left: keep
                onClicked: {
                    Flathub.remove(view.removing.id)
                    view.closeSheet()
                }
            }
        }
    }
}
