pragma ComponentBehavior: Bound

import QtQuick
import "roles.js" as Roles

// Profiles in Settings, only for an owner: the other profiles on this computer, and
// adding one. One's own is under one's name (ProfileSettings.qml). The windows that it
// opens are in SettingsView, which covers all of Settings.
Column {
    id: page

    required property Profiles profiles
    // A profile was just added.
    property string added: ""
    readonly property bool full: profiles.list.length >= profiles.most

    signal addRequested()
    signal profileRequested(var profile)

    // Back from one of the windows, to the button that opened it. When it cannot
    // be pressed, to the first of the others.
    function focusAdd() {
        if (addButton.visible)
            addButton.forceActiveFocus()
        else if (entries.count > 0)
            entries.itemAt(0).forceActiveFocus()
    }
    // One that is gone gives the keyboard to the button that adds.
    function focusProfile(id) {
        for (let i = 0; i < entries.count; ++i) {
            const entry = entries.itemAt(i)
            // qmllint disable missing-property
            if (entry.modelData.id === id) {
                entry.forceActiveFocus()
                return
            }
            // qmllint enable missing-property
        }
        focusAdd()
    }

    // Up and down among the rows and the button under them.
    function moveFocus(from, forward) {
        const next = from.nextItemInFocusChain(forward)
        if (next)
            next.forceActiveFocus()
    }

    spacing: 16

    // The other profiles, for an owner, who adds more, up to the most there can be.
    SettingsBlock {
        id: profileBlock

        objectName: "profileBlock"
        visible: page.profiles.owner
        width: parent.width
        title: "Profiles"
        icon: "images/settings/profiles.svg"

        // An owner presses another profile to choose what it may do, to encrypt it,
        // to give it a new password or to remove it.
        Repeater {
            id: entries

            model: page.profiles.list.filter(profile => profile.id !== page.profiles.currentId)

            delegate: Rectangle {
                id: entry

                required property var modelData
                readonly property bool pressable: page.profiles.owner
                readonly property string encryption: modelData.encryption || ""
                readonly property string role: modelData.role

                objectName: "profileEntry-" + modelData.name
                width: profileBlock.contentWidth
                height: 64
                radius: 12
                color: pressable && area.containsMouse ? Theme.hover : Theme.panel
                border.color: activeFocus ? Theme.focus : pressable ? Theme.line : "transparent"
                border.width: activeFocus ? 4 : 2
                activeFocusOnTab: pressable

                Keys.onUpPressed: page.moveFocus(entry, false)
                Keys.onDownPressed: page.moveFocus(entry, true)
                Keys.onPressed: event => {
                    if (entry.pressable && (event.key === Qt.Key_Return
                            || event.key === Qt.Key_Enter || event.key === Qt.Key_Space)) {
                        if (!event.isAutoRepeat)
                            page.profileRequested(entry.modelData)
                        event.accepted = true
                    }
                }

                Avatar {
                    x: 8
                    anchors.verticalCenter: parent.verticalCenter
                    size: 36
                    name: entry.modelData.name
                    picture: entry.modelData.avatar
                }
                Column {
                    x: 56
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - x - (entry.pressable ? 100 : 12)

                    Text {
                        width: parent.width
                        elide: Text.ElideRight
                        text: entry.modelData.name + "  ·  " + Roles.name(entry.modelData.role)
                        textFormat: Text.PlainText
                        color: Theme.text
                        font.pixelSize: 17
                    }
                    Text {
                        objectName: "encryption-" + entry.modelData.name
                        width: parent.width
                        elide: Text.ElideRight
                        text: entry.encryption === "on" ? "Encrypted"
                              : entry.encryption === "pending" ? "Encrypted at the next sign-in"
                              : "Not encrypted"
                        color: entry.encryption === "on" ? Theme.ok
                               : entry.encryption === "pending" ? Theme.muted : Theme.danger
                        font.pixelSize: 14
                    }
                }
                Text {
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    visible: entry.pressable
                    text: "Change ›"
                    color: Theme.accent
                    font.pixelSize: 15
                }
                MouseArea {
                    id: area

                    anchors.fill: parent
                    enabled: entry.pressable
                    hoverEnabled: true
                    onClicked: {
                        entry.forceActiveFocus()
                        page.profileRequested(entry.modelData)
                    }
                }
            }
        }
        Text {
            objectName: "profileCount"
            text: page.profiles.list.length + " of " + page.profiles.most + " profiles."
            color: Theme.muted
            font.pixelSize: 15
        }

        Text {
            objectName: "profilesFull"
            visible: page.profiles.owner && page.full
            width: parent.width
            wrapMode: Text.Wrap
            text: "There are " + page.profiles.most + " profiles, which is the most."
            color: Theme.muted
            font.pixelSize: 15
        }
        Text {
            objectName: "addProfileResult"
            visible: page.added !== ""
            width: parent.width
            wrapMode: Text.Wrap
            text: page.added
            textFormat: Text.PlainText
            color: Theme.muted
            font.pixelSize: 15
        }
        BarButton {
            id: addButton

            objectName: "addProfile"
            visible: page.profiles.owner && !page.full
            text: "Add a profile"
            Keys.onUpPressed: page.moveFocus(addButton, false)
            onClicked: {
                page.added = ""
                page.addRequested()
            }
        }

        Text {
            topPadding: 8
            width: parent.width
            wrapMode: Text.Wrap
            text: "Each profile has its own documents, settings, accounts and chats.\n\n"
                  + (page.profiles.system
                     ? "Each profile is a user of its own on this computer, so the others cannot read "
                       + "its files. An administrator, or anyone who takes the disk, still can."
                     : "In this prototype the password closes Albatross, not the files: they can still "
                       + "be read on the computer.")
            color: Theme.muted
            font.pixelSize: 15
        }
    }
}
