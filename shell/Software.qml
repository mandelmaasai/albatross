pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// Apps from Flathub and from Debian's own archive: the installed ones, also those
// that were installed by hand, and a search for more in each. One button at a time is highlighted; the arrows move
// between rows and the buttons in them.
FocusScope {
    id: view

    objectName: "software"

    // "installed", "flathub" or "debian".
    property string tab: "installed"
    // Those of Flathub have no "source", which they are taken to come from.
    readonly property var installedRows: Flathub.installed
            .map(app => Object.assign({ source: "flathub" }, app)).concat(Packages.installed)
    readonly property var rows: tab === "installed" ? installedRows
                                : tab === "flathub" ? Flathub.results : Packages.results
    readonly property bool busy: Flathub.working !== "" || Packages.working !== ""
    // A restricted profile does not get here, but must not install if it did.
    readonly property bool allowed: account.role !== "restricted"
    // The row the keyboard was last on. -1: not in the list.
    property int row: -1
    // What is about to be removed, as {id, name}.
    property var removing: null
    // The colour and symbol chosen for apps that have no picture of their own,
    // by "flatpak:id" or "debian:id".
    readonly property var chosenIcons: {
        try {
            return JSON.parse(Prefs.appIcons) ?? {}
        } catch (error) {
            return {}
        }
    }
    // The app whose picture is about to be chosen, as {key, name}.
    property var iconFor: null

    // What is about to be done with a package of Debian's: "install", "remove" or
    // "lists", and for which, as {id, name}.
    property string debianAction: ""
    property var debianApp: null

    signal homeClicked()

    Profiles {
        id: account
    }

    function showTab(name) {
        tab = name
        row = -1
        if (name !== "installed")
            search.forceActiveFocus()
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

    function toTabs() {
        row = -1
        if (tab === "installed")
            installedTab.forceActiveFocus()
        else if (tab === "flathub")
            flathubTab.forceActiveFocus()
        else
            debianTab.forceActiveFocus()
    }

    // Up from a row, or from the first one to what is above the list.
    function up(index) {
        if (index > 0) {
            focusRow(index - 1)
        } else if (tab !== "installed") {
            row = -1
            search.forceActiveFocus()
        } else {
            toTabs()
        }
    }

    // Installing is one thing, and removing another. Opening an app is done from
    // the home screen, where it has an icon of its own.
    function act(app) {
        if (busy)
            return
        const debian = app.source === "debian" || (app.source === undefined && tab === "debian")
        if (tab === "installed" || app.installed) {
            if (debian)
                askDebian("remove", app)
            else
                askToRemove(app)
        } else if (debian) {
            askDebian("install", app)
        } else {
            Flathub.install(app.id)
        }
    }

    function askToRemove(app) {
        removing = { id: app.id, name: app.name }
        sheet.visible = true
        keep.forceActiveFocus()
    }

    function iconKey(app) {
        return (app.source === "debian" ? "debian:" : "flatpak:") + app.id
    }

    // Only an app with no picture of its own can be given one, and one for the
    // command line has no window to show it in.
    function canChangeIcon(app) {
        return tab === "installed" && !app.icon && (app.source !== "debian" || !!app.desktop)
    }

    function hasWindow(app) {
        return app.source !== "debian" || !!app.desktop || (app.parts?.length ?? 0) > 1
    }

    function askIcon(app) {
        const key = iconKey(app)
        const now = chosenIcons[key]
        iconFor = { key: key, name: app.name }
        const chooser = iconChooser
        chooser.glyph = now ? now.glyph : chooser.pictures[0]
        chooser.tint = now ? now.tint : chooser.colours[0]
        chooser.row = 0
        chooser.column = Math.max(0, chooser.colours.indexOf(chooser.tint))
        iconSheet.visible = true
        chooser.forceActiveFocus()
    }

    // Writes the choice, or with "undefined" takes it away.
    function setIcon(choice) {
        const next = Object.assign({}, chosenIcons)
        if (choice)
            next[iconFor.key] = choice
        else
            delete next[iconFor.key]
        Prefs.appIcons = JSON.stringify(next)
        closeIconSheet()
    }

    function closeIconSheet() {
        iconSheet.visible = false
        if (!focusRow(row))
            toTabs()
    }

    function closeSheet() {
        sheet.visible = false
        if (!focusRow(row))
            toTabs()
    }

    // Something of Debian's is done as administrator, so the profile's password
    // is asked for.
    function askDebian(action, app) {
        debianAction = action
        debianApp = app ? { id: app.id, name: app.name } : null
        ownerPassword.text = ""
        debianSheet.visible = true
        if (view.allowed)
            ownerPassword.forceActiveFocus()
        else
            cancelDebian.forceActiveFocus()
    }

    function closeDebianSheet() {
        debianSheet.visible = false
        ownerPassword.text = ""
        if (debianAction === "lists" || !focusRow(row))
            toTabs()
    }

    function doDebian() {
        if (!view.allowed || ownerPassword.text === "")
            return
        const password = ownerPassword.text
        if (debianAction === "install")
            Packages.install(debianApp.id, password)
        else if (debianAction === "remove")
            Packages.remove(debianApp.id, password)
        else
            Packages.updateLists(password)
        closeDebianSheet()
    }

    // A row that goes away takes the keyboard with it.
    onRowsChanged: {
        if (row >= 0)
            Qt.callLater(() => {
                // Not from the albatross: a list that is read anew while Esc is
                // held must not stop the app from closing.
                if (view.row >= 0 && !sheet.visible && !topBar.homeButton.activeFocus
                        && !view.focusRow(view.row))
                    view.toTabs()
            })
    }

    Component.onCompleted: {
        Flathub.refresh()
        Packages.refresh()
        installedTab.forceActiveFocus()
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
        title: "Apps"
        icon: "images/apps/software.svg"
        homeObjectName: "homeButton"
        following: installedTab
        previous: Prefs.debian ? debianTab : Prefs.flathub ? flathubTab : installedTab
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
                    view.focusRow(0)
                }
            }
            BarButton {
                id: flathubTab

                objectName: "tab-flathub"
                visible: Prefs.flathub
                text: "Flathub"
                icon: "flathub.svg"
                checked: view.tab === "flathub"
                onClicked: view.showTab("flathub")
                KeyNavigation.left: installedTab
                KeyNavigation.right: debianTab
                Keys.onDownPressed: view.showTab("flathub")
            }
            BarButton {
                id: debianTab

                objectName: "tab-debian"
                visible: Prefs.debian
                text: "Debian"
                icon: "debian.svg"
                checked: view.tab === "debian"
                onClicked: view.showTab("debian")
                KeyNavigation.left: flathubTab
                Keys.onDownPressed: view.showTab("debian")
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
            visible: view.tab !== "installed"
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
                onClicked: if (!view.busy) view.askDebian("lists", null)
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
            text: view.tab === "installed"
                    ? (view.installedRows.length === 0
                       ? "No apps installed yet. Find some in the stores you have turned on."
                       : "Open an app from the home screen.")
                  : view.tab === "debian"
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
            readonly property bool installed: view.tab === "installed" || app.installed === true
            readonly property bool busy: app.id !== undefined
                                         && (Flathub.working === app.id || Packages.working === app.id)
            readonly property int percent: Flathub.working === app.id ? Flathub.percent
                                                                      : Packages.percent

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

            // The colour and symbol that were chosen for an app without a picture.
            readonly property var chosen: view.tab === "installed" && !entry.app.icon
                                          ? view.chosenIcons[view.iconKey(entry.app)] : undefined

            Rectangle {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                width: 44
                height: 44
                radius: 22
                visible: entry.chosen !== undefined
                color: entry.chosen ? entry.chosen.tint : "transparent"

                Image {
                    anchors.centerIn: parent
                    source: entry.chosen ? "images/glyphs/" + entry.chosen.glyph + ".svg" : ""
                    sourceSize: Qt.size(30, 30)
                }
            }
            Image {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                visible: entry.chosen === undefined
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
                    text: view.tab === "installed"
                          ? [entry.app.version, entry.app.size,
                             entry.app.source === "debian" ? entry.app.origin : "Flathub",
                             view.hasWindow(entry.app) ? "" : "no window to open"]
                                .filter(part => part).join(" · ")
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
                    id: changeIcon

                    objectName: "icon-" + entry.app.id
                    visible: view.canChangeIcon(entry.app)
                    text: "Change icon"
                    onActiveFocusChanged: {
                        if (activeFocus)
                            view.row = entry.index
                    }
                    onClicked: view.askIcon(entry.app)
                    Keys.onUpPressed: view.up(entry.index)
                    Keys.onDownPressed: view.focusRow(entry.index + 1)
                    Keys.onRightPressed: mainButton.forceActiveFocus()
                }
                BarButton {
                    id: mainButton

                    objectName: "act-" + entry.app.id
                    text: entry.busy ? (entry.installed ? "Removing…"
                                        : entry.percent >= 0 ? "Installing… " + entry.percent + "%"
                                                             : "Installing…")
                          : entry.installed ? "Remove" : "Install"
                    onActiveFocusChanged: {
                        if (activeFocus)
                            view.row = entry.index
                    }
                    onClicked: view.act(entry.app)
                    Keys.onUpPressed: view.up(entry.index)
                    Keys.onDownPressed: view.focusRow(entry.index + 1)
                    Keys.onLeftPressed: if (changeIcon.visible) changeIcon.forceActiveFocus()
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

    Sheet {
        id: debianSheet

        objectName: "debianSheet"
        title: view.debianAction === "install" ? "Install?"
               : view.debianAction === "remove" ? "Remove?" : "Update the lists?"
        panelHeight: 360
        onDismissed: view.closeDebianSheet()

        Text {
            id: explanation

            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: view.debianAction === "install"
                  ? "“" + (view.debianApp?.name ?? "") + "” comes from Debian's own archive and is "
                    + "installed for everybody on this computer. It is not shut in: it can reach every "
                    + "file of the profile that runs it. Anyone but a restricted profile can install "
                    + "or remove it."
                  : view.debianAction === "remove"
                    ? "“" + (view.debianApp?.name ?? "") + "” is removed for everybody who uses this "
                      + "computer, and what came with it if nothing else uses it. Your files stay."
                    : "Debian's lists of apps are fetched from Debian's package servers, which see "
                      + "your network address."
            color: Theme.label
            font.pixelSize: 16
        }
        Field {
            id: ownerPassword

            inputName: "debianPassword"
            anchors.top: explanation.bottom
            anchors.topMargin: 14
            width: parent.width
            visible: view.allowed
            secret: true
            placeholder: "Your password"
            onAccepted: view.doDebian()
            KeyNavigation.down: confirmDebian
        }
        Text {
            anchors.top: explanation.bottom
            anchors.topMargin: 14
            width: parent.width
            wrapMode: Text.Wrap
            visible: !view.allowed
            text: "This profile is not allowed to do that."
            color: Theme.danger
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: cancelDebian

                objectName: "cancelDebian"
                text: "Cancel"
                KeyNavigation.right: confirmDebian
                KeyNavigation.up: ownerPassword
                onClicked: view.closeDebianSheet()
            }
            BarButton {
                id: confirmDebian

                objectName: "confirmDebian"
                visible: view.allowed
                text: view.debianAction === "install" ? "Install"
                      : view.debianAction === "remove" ? "Remove" : "Update"
                KeyNavigation.left: cancelDebian
                KeyNavigation.up: ownerPassword
                onClicked: view.doDebian()
            }
        }
    }

    Sheet {
        id: iconSheet

        objectName: "iconSheet"
        title: "Icon for " + (view.iconFor?.name ?? "")
        panelHeight: 410
        onDismissed: view.closeIconSheet()

        Text {
            id: iconNote

            width: parent.width
            wrapMode: Text.Wrap
            text: "This app has no picture of its own. Choose a colour and a symbol for it on the home screen."
            color: Theme.label
            font.pixelSize: 15
        }
        IconChooser {
            id: iconChooser

            objectName: "appIconChooser"
            anchors.top: iconNote.bottom
            anchors.topMargin: 14
            width: parent.width
            onLeftBelow: saveIcon.forceActiveFocus()
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: defaultIcon

                objectName: "defaultIcon"
                text: "Default"
                KeyNavigation.right: cancelIcon
                Keys.onUpPressed: iconChooser.forceActiveFocus()
                onClicked: view.setIcon(undefined)
            }
            BarButton {
                id: cancelIcon

                objectName: "cancelIcon"
                text: "Cancel"
                KeyNavigation.left: defaultIcon
                KeyNavigation.right: saveIcon
                Keys.onUpPressed: iconChooser.forceActiveFocus()
                onClicked: view.closeIconSheet()
            }
            BarButton {
                id: saveIcon

                objectName: "saveIcon"
                checked: true
                text: "Save"
                KeyNavigation.left: cancelIcon
                Keys.onUpPressed: iconChooser.forceActiveFocus()
                onClicked: view.setIcon({ glyph: iconChooser.glyph, tint: iconChooser.tint })
            }
        }
    }
}
