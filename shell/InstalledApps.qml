pragma ComponentBehavior: Bound

import QtQuick

// The apps installed from Flathub and Debian, under Settings, Apps: also those
// installed by hand. Each can be removed, and one without a picture of its own
// can be given a colour and a symbol for the home screen. The windows that ask
// first lie over the whole of Settings (cover).
Column {
    id: installed

    // What the windows cover, and where the keyboard goes when no row is left.
    property Item cover: parent
    property Item fallback: null
    // A restricted profile does not get here, but must not remove if it did.
    property bool allowed: true

    // Those of Flathub have no "source", which they are taken to come from.
    readonly property var rows: Flathub.installed.map(app => Object.assign({ source: "flathub" }, app))
                                 .concat(Packages.installed)
    // The colour and symbol chosen for apps that have no picture of their own,
    // by "flatpak:id" or "debian:id".
    readonly property var chosenIcons: {
        try {
            return JSON.parse(Prefs.appIcons) ?? {}
        } catch (error) {
            return {}
        }
    }
    // The row the keyboard was on before a window opened.
    property int row: -1
    // What is about to be removed, or given an icon, as {id, name, key}.
    property var removing: null
    property var iconFor: null

    function iconKey(app) {
        return (app.source === "debian" ? "debian:" : "flatpak:") + app.id
    }

    function hasWindow(app) {
        return app.source !== "debian" || !!app.desktop || (app.parts?.length ?? 0) > 1
    }

    // Only an app with no picture of its own can be given one, and one for the
    // command line has no window to show it in.
    function canChangeIcon(app) {
        return !app.icon && (app.source !== "debian" || !!app.desktop)
    }

    // Back to the row, or the one now in its place, after a window.
    function back() {
        const at = Math.min(row, repeater.count - 1)
        const item = at >= 0 ? repeater.itemAt(at) : null
        if (item)
            item.take()
        else if (fallback)
            fallback.forceActiveFocus()
    }

    function remove(app, index) {
        if (Flathub.working !== "" || Packages.working !== "")
            return
        row = index
        if (app.source === "debian") {
            debianSheet.ask("remove", app)
            return
        }
        removing = { id: app.id, name: app.name }
        removeSheet.visible = true
        keep.forceActiveFocus()
    }

    function askIcon(app, index) {
        row = index
        const key = iconKey(app)
        const now = chosenIcons[key]
        iconFor = { key: key, name: app.name }
        iconChooser.glyph = now ? now.glyph : iconChooser.pictures[0]
        iconChooser.tint = now ? now.tint : iconChooser.colours[0]
        iconChooser.row = 0
        iconChooser.column = Math.max(0, iconChooser.colours.indexOf(iconChooser.tint))
        iconSheet.visible = true
        iconChooser.forceActiveFocus()
    }

    // Writes the choice, or with "undefined" takes it away.
    function setIcon(choice) {
        const next = Object.assign({}, chosenIcons)
        if (choice)
            next[iconFor.key] = choice
        else
            delete next[iconFor.key]
        Prefs.appIcons = JSON.stringify(next)
        iconSheet.visible = false
        back()
    }

    spacing: 8

    Text {
        objectName: "installedNone"
        visible: installed.rows.length === 0
        width: parent.width
        wrapMode: Text.Wrap
        text: "No apps installed yet. Find some under Apps on the home screen."
        // The grey of other notes is too faint on the granite card (SettingsView).
        color: Theme.text
        font.pixelSize: 16
    }

    Repeater {
        id: repeater

        model: installed.rows

        delegate: Rectangle {
            id: entry

            required property var modelData
            required property int index
            readonly property bool busy: Flathub.working === modelData.id || Packages.working === modelData.id
            // The colour and symbol that were chosen for an app without a picture.
            readonly property var chosen: !modelData.icon ? installed.chosenIcons[installed.iconKey(modelData)]
                                                          : undefined

            function take() {
                removeLink.forceActiveFocus()
            }

            objectName: "installed-" + modelData.id
            width: installed.width
            height: 68
            radius: 12
            color: Theme.panel
            border.color: Theme.line
            border.width: 2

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
                source: entry.modelData.icon ? RoundIcons.of(entry.modelData.icon) : "images/apps/software.svg"
                sourceSize: Qt.size(44, 44)
                width: 44
                height: 44
            }
            Column {
                anchors.left: parent.left
                anchors.leftMargin: 70
                anchors.right: links.left
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter

                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    // Written by whoever made the app.
                    textFormat: Text.PlainText
                    text: entry.modelData.name ?? ""
                    color: Theme.text
                    font.pixelSize: 17
                }
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: entry.busy ? "Removing…"
                          : [entry.modelData.version, entry.modelData.size,
                             entry.modelData.source === "debian" ? entry.modelData.origin : "Flathub",
                             installed.hasWindow(entry.modelData) ? "" : "no window to open"]
                                .filter(part => part).join(" · ")
                    color: Theme.muted
                    font.pixelSize: 14
                }
            }
            Row {
                id: links

                anchors.right: parent.right
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter

                LinkButton {
                    objectName: "icon-" + entry.modelData.id
                    visible: installed.canChangeIcon(entry.modelData)
                    text: "Change icon"
                    onClicked: installed.askIcon(entry.modelData, entry.index)
                }
                LinkButton {
                    id: removeLink

                    objectName: "act-" + entry.modelData.id
                    visible: installed.allowed
                    danger: true
                    text: "Remove"
                    onClicked: installed.remove(entry.modelData, entry.index)
                }
            }
        }
    }

    Sheet {
        id: removeSheet

        parent: installed.cover
        objectName: "removeAppSheet"
        title: "Remove?"
        panelHeight: 210
        onDismissed: {
            visible = false
            installed.back()
        }

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: "“" + (installed.removing?.name ?? "") + "” is removed from this computer. "
                  + "Your files stay."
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
                onClicked: removeSheet.dismissed()
            }
            BarButton {
                id: confirm

                objectName: "confirmRemove"
                danger: true
                text: "Remove"
                KeyNavigation.tab: keep
                KeyNavigation.backtab: keep
                KeyNavigation.left: keep
                onClicked: {
                    Flathub.remove(installed.removing.id)
                    removeSheet.dismissed()
                }
            }
        }
    }

    DebianSheet {
        id: debianSheet

        parent: installed.cover
        allowed: installed.allowed
        onClosed: installed.back()
    }

    Sheet {
        id: iconSheet

        parent: installed.cover
        objectName: "iconSheet"
        title: "Icon for " + (installed.iconFor?.name ?? "")
        panelHeight: 410
        onDismissed: {
            visible = false
            installed.back()
        }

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
                onClicked: installed.setIcon(undefined)
            }
            BarButton {
                id: cancelIcon

                objectName: "cancelIcon"
                text: "Cancel"
                KeyNavigation.left: defaultIcon
                KeyNavigation.right: saveIcon
                Keys.onUpPressed: iconChooser.forceActiveFocus()
                onClicked: iconSheet.dismissed()
            }
            BarButton {
                id: saveIcon

                objectName: "saveIcon"
                checked: true
                text: "Save"
                KeyNavigation.left: cancelIcon
                Keys.onUpPressed: iconChooser.forceActiveFocus()
                onClicked: installed.setIcon({ glyph: iconChooser.glyph, tint: iconChooser.tint })
            }
        }
    }
}
