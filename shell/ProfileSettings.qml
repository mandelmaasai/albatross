import QtQuick

// The page in Settings about the one who is logged in.
Column {
    id: page

    required property Profiles profiles
    property string problem
    property bool changed: false

    function change() {
        changed = false
        if (next.text !== again.text) {
            problem = "The two new passwords are not the same."
            return
        }
        problem = profiles.changePassword(present.text, next.text)
        if (problem === "") {
            changed = true
            present.text = ""
            next.text = ""
            again.text = ""
        }
    }

    spacing: 12

    Text {
        width: parent.width
        elide: Text.ElideRight
        text: "Logged in as " + page.profiles.currentName
        textFormat: Text.PlainText
        color: Theme.text
        font.pixelSize: 22
    }
    BarButton {
        id: logOut

        objectName: "logOut"
        text: "Log out"
        KeyNavigation.down: present
        onClicked: {
            page.profiles.logOut()
            Qt.exit(page.profiles.exitCode)
        }
    }

    Text {
        topPadding: 20
        text: "Change password"
        color: Theme.text
        font.pixelSize: 18
        font.bold: true
    }
    Field {
        id: present

        inputName: "presentPassword"
        secret: true
        placeholder: "Present password"
        onAccepted: next.forceActiveFocus()
        KeyNavigation.up: logOut
        KeyNavigation.down: next
    }
    Field {
        id: next

        inputName: "nextPassword"
        secret: true
        placeholder: "New password"
        onAccepted: again.forceActiveFocus()
        KeyNavigation.up: present
        KeyNavigation.down: again
    }
    Field {
        id: again

        inputName: "againPassword"
        secret: true
        placeholder: "New password once more"
        onAccepted: page.change()
        KeyNavigation.up: next
        KeyNavigation.down: save
    }
    Text {
        objectName: "passwordResult"
        width: parent.width
        wrapMode: Text.Wrap
        visible: text !== ""
        text: page.problem !== "" ? page.problem : page.changed ? "The password is changed." : ""
        color: page.problem !== "" ? Theme.danger : Theme.muted
        font.pixelSize: 15
    }
    BarButton {
        id: save

        objectName: "changePassword"
        text: "Change"
        Keys.onUpPressed: again.forceActiveFocus()
        onClicked: page.change()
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
