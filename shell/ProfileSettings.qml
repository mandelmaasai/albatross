import QtQuick

// The page in Settings about the one who is logged in. The windows for changing the
// picture and the password are in SettingsView, which covers all of Settings.
Column {
    id: page

    required property Profiles profiles
    // The password was just changed.
    property bool changed: false
    // A profile was just added, or why it was not.
    property string added: ""
    property string problem: ""
    readonly property bool full: profiles.list.length >= profiles.most

    signal pictureRequested()
    signal passwordRequested()

    // Back from one of the windows, to the button that opened it.
    function focusPicture() {
        changePicture.forceActiveFocus()
    }
    function focusPassword() {
        changePassword.forceActiveFocus()
    }

    function addProfile() {
        added = ""
        if (newPassword.text !== repeated.text) {
            problem = "The two passwords are not the same."
            return
        }
        const wanted = newName.text.trim().replace(/\s+/g, " ")
        problem = profiles.create(newName.text, newPassword.text, ownerPassword.text)
        if (problem !== "")
            return
        added = wanted + " is added."
        newName.text = ""
        newPassword.text = ""
        repeated.text = ""
        ownerPassword.text = ""
    }

    spacing: 12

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
            width: page.width - 72 - 16
            elide: Text.ElideRight
            text: "Logged in as " + page.profiles.currentName
            textFormat: Text.PlainText
            color: Theme.text
            font.pixelSize: 22
        }
    }
    BarButton {
        id: logOut

        objectName: "logOut"
        text: "Log out"
        KeyNavigation.down: changePicture
        onClicked: {
            page.profiles.logOut()
            Qt.exit(page.profiles.exitCode)
        }
    }
    BarButton {
        id: changePicture

        objectName: "changePicture"
        text: "Change picture"
        KeyNavigation.up: logOut
        KeyNavigation.down: changePassword
        onClicked: page.pictureRequested()
    }
    BarButton {
        id: changePassword

        objectName: "changePassword"
        text: "Change password"
        KeyNavigation.up: changePicture
        KeyNavigation.down: newName
        onClicked: {
            page.changed = false
            page.passwordRequested()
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

    // The profiles on this computer. The owner adds more, up to the most there can be.
    Column {
        id: profileBlock

        objectName: "profileBlock"
        width: parent.width
        topPadding: 20
        spacing: 10

        Text {
            text: "Profiles on this computer"
            color: Theme.text
            font.pixelSize: 22
        }
        Repeater {
            model: page.profiles.list

            delegate: Row {
                id: entry

                required property var modelData
                required property int index

                objectName: "profileEntry-" + modelData.name
                spacing: 12

                Avatar {
                    anchors.verticalCenter: parent.verticalCenter
                    size: 36
                    name: entry.modelData.name
                    picture: entry.modelData.avatar
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    width: page.width - 36 - 12
                    elide: Text.ElideRight
                    text: entry.modelData.name + (entry.index === 0 ? "  ·  owner" : "")
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.pixelSize: 17
                }
            }
        }
        Text {
            objectName: "profileCount"
            text: page.profiles.list.length + " of " + page.profiles.most + " profiles."
            color: Theme.muted
            font.pixelSize: 15
        }

        // Only the owner adds profiles, with their own password.
        Text {
            objectName: "ownerOnly"
            visible: !page.profiles.owner
            width: parent.width
            wrapMode: Text.Wrap
            text: "Only " + (page.profiles.list.length > 0 ? page.profiles.list[0].name : "the owner")
                  + " can add a profile."
            textFormat: Text.PlainText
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

        Column {
            visible: page.profiles.owner && !page.full
            width: parent.width
            spacing: 10

            Text {
                topPadding: 8
                text: "Add a profile"
                color: Theme.text
                font.pixelSize: 19
            }
            Field {
                id: newName

                inputName: "newName"
                width: parent.width
                placeholder: "Name"
                onAccepted: newPassword.forceActiveFocus()
                KeyNavigation.up: changePassword
                KeyNavigation.down: newPassword
            }
            Field {
                id: newPassword

                inputName: "newPassword"
                width: parent.width
                secret: true
                placeholder: "Password"
                onAccepted: repeated.forceActiveFocus()
                KeyNavigation.up: newName
                KeyNavigation.down: repeated
            }
            Field {
                id: repeated

                inputName: "repeatedPassword"
                width: parent.width
                secret: true
                placeholder: "Password once more"
                onAccepted: ownerPassword.forceActiveFocus()
                KeyNavigation.up: newPassword
                KeyNavigation.down: ownerPassword
            }
            Field {
                id: ownerPassword

                inputName: "ownerPassword"
                width: parent.width
                secret: true
                placeholder: "Your password, to allow it"
                onAccepted: page.addProfile()
                KeyNavigation.up: repeated
                KeyNavigation.down: addButton
            }
            Text {
                objectName: "addProfileProblem"
                visible: page.problem !== ""
                width: parent.width
                wrapMode: Text.Wrap
                text: page.problem
                textFormat: Text.PlainText
                color: Theme.danger
                font.pixelSize: 16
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
                primary: true
                text: "Add profile"
                KeyNavigation.up: ownerPassword
                onClicked: page.addProfile()
            }
        }
    }

    Text {
        topPadding: 20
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
