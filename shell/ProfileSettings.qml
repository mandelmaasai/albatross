import QtQuick

// The page in Settings about the one who is logged in. The windows for changing the
// picture and the password are in SettingsView, which covers all of Settings.
Column {
    id: page

    required property Profiles profiles
    // The password was just changed.
    property bool changed: false

    signal pictureRequested()
    signal passwordRequested()

    // Back from one of the windows, to the button that opened it.
    function focusPicture() {
        changePicture.forceActiveFocus()
    }
    function focusPassword() {
        changePassword.forceActiveFocus()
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

    Text {
        topPadding: 20
        width: parent.width
        wrapMode: Text.Wrap
        text: "Each profile has its own documents, settings, accounts and chats. New profiles are "
              + "made on the login screen.\n\n"
              + (page.profiles.system
                 ? "Each profile is a user of its own on this computer, so the others cannot read "
                   + "its files. An administrator, or anyone who takes the disk, still can."
                 : "In this prototype the password closes Albatross, not the files: they can still "
                   + "be read on the computer.")
        color: Theme.muted
        font.pixelSize: 15
    }
}
