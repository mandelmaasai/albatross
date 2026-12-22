pragma ComponentBehavior: Bound

import QtQuick
import "roles.js" as Roles

// The page in Settings about the one who is logged in. The windows that it opens
// are in SettingsView, which covers all of Settings.
Column {
    id: page

    required property Profiles profiles
    // The password was just changed.
    property bool changed: false
    // A profile was just added.
    property string added: ""
    readonly property bool full: profiles.list.length >= profiles.most

    signal pictureRequested()
    signal passwordRequested()
    signal codeRequested()
    signal addRequested()
    signal profileRequested(var profile)

    // Back from one of the windows, to the button that opened it.
    function focusPicture() {
        changePicture.forceActiveFocus()
    }
    function focusPassword() {
        changePassword.forceActiveFocus()
    }
    function focusCode() {
        phoneCode.forceActiveFocus()
    }
    function focusAdd() {
        (addButton.visible ? addButton : changePassword).forceActiveFocus()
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

    // Up and down among the rows and the buttons under the password.
    function move(from, forward) {
        const next = from.nextItemInFocusChain(forward)
        if (next)
            next.forceActiveFocus()
    }

    spacing: 16

    SettingsBlock {
        id: ownBlock

        objectName: "ownBlock"
        width: parent.width
        title: "Your profile"
        icon: "images/settings/profile.svg"

        Row {
            spacing: 16

            Avatar {
                objectName: "profilePicture"
                anchors.verticalCenter: parent.verticalCenter
                size: 72
                name: page.profiles.currentName
                picture: page.profiles.currentAvatar
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: ownBlock.contentWidth - 72 - 16
                elide: Text.ElideRight
                text: "Logged in as " + page.profiles.currentName
                textFormat: Text.PlainText
                color: Theme.text
                font.pixelSize: 22
            }
        }
        Row {
            spacing: 12

            BarButton {
                id: changePicture

                objectName: "changePicture"
                text: "Change picture"
                KeyNavigation.right: changePassword
                KeyNavigation.down: changePassword
                onClicked: page.pictureRequested()
            }
            BarButton {
                id: changePassword

                objectName: "changePassword"
                text: "Change password"
                KeyNavigation.left: changePicture
                KeyNavigation.up: changePicture
                KeyNavigation.down: phoneCode
                onClicked: {
                    page.changed = false
                    page.passwordRequested()
                }
            }
        }
        Text {
            objectName: "passwordResult"
            width: parent.width
            wrapMode: Text.Wrap
            visible: page.changed
            text: "The password is changed."
            color: Theme.muted
            font.pixelSize: 15
        }
    }

    // A code from the phone as well as the password.
    SettingsBlock {
        id: mfaBlock

        objectName: "mfaBlock"
        width: parent.width
        title: "MFA"
        icon: "images/settings/mfa.svg"

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Setting up multi-factor authentication (MFA) adds a critical second layer of "
                  + "security to your profile, preventing hackers from breaking in even if they "
                  + "steal your password."
            color: Theme.label
            font.pixelSize: 17
        }
        BarButton {
            id: phoneCode

            objectName: "phoneCode"
            danger: page.profiles.code
            text: page.profiles.code ? "Remove" : "Set up"
            Keys.onUpPressed: changePassword.forceActiveFocus()
            Keys.onDownPressed: {
                if (page.profiles.owner)
                    page.move(phoneCode, true)
            }
            onClicked: {
                page.changed = false
                page.codeRequested()
            }
        }
        Text {
            objectName: "phoneCodeState"
            width: parent.width
            wrapMode: Text.Wrap
            text: page.profiles.code
                  ? "On. A code from your phone is asked for when you sign in."
                  : "Off. Set it up to also ask for a code from your phone when you sign in."
            color: Theme.muted
            font.pixelSize: 15
        }
    }

    // The profiles on this computer. The owner adds more, up to the most there can be.
    SettingsBlock {
        id: profileBlock

        objectName: "profileBlock"
        width: parent.width
        title: "Profiles on this computer"
        icon: "images/settings/profiles.svg"

        // An owner presses another profile to choose what it may do, to encrypt it
        // or to remove it. Everybody can press their own, to encrypt it.
        Repeater {
            id: entries

            model: page.profiles.list

            delegate: Rectangle {
                id: entry

                required property var modelData
                readonly property bool pressable: page.profiles.owner
                                                  || modelData.id === page.profiles.currentId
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

                Keys.onUpPressed: page.move(entry, false)
                Keys.onDownPressed: page.move(entry, true)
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
                        color: entry.encryption === "on" ? Theme.accent : Theme.muted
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

        // Only an owner adds profiles, with their own password.
        Text {
            objectName: "ownerOnly"
            visible: !page.profiles.owner
            width: parent.width
            wrapMode: Text.Wrap
            text: "Only an owner can add, change or remove profiles."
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
            Keys.onUpPressed: page.move(addButton, false)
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
