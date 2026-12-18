import QtQuick

// An owner adds a profile. What it may do is chosen afterwards, by pressing it
// in the list.
Sheet {
    id: sheet

    required property Profiles profiles
    property string problem: ""

    // The profile was added.
    signal added(string name)
    // The window was closed, by Cancel, Esc or the adding.
    signal closed()

    function begin() {
        newName.text = ""
        newPassword.text = ""
        repeated.text = ""
        ownerPassword.text = ""
        problem = ""
        visible = true
        newName.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    function save() {
        if (newPassword.text !== repeated.text) {
            problem = "The two passwords are not the same."
            return
        }
        const wanted = newName.text.trim().replace(/\s+/g, " ")
        problem = profiles.create(newName.text, newPassword.text, ownerPassword.text)
        if (problem === "") {
            added(wanted)
            close()
        }
    }

    objectName: "addProfileSheet"
    title: "Add a profile"
    panelWidth: 480
    panelHeight: 480
    onDismissed: close()

    Column {
        width: parent.width
        spacing: 12

        Field {
            id: newName

            inputName: "newName"
            width: parent.width
            placeholder: "Name"
            onAccepted: newPassword.forceActiveFocus()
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
            onAccepted: sheet.save()
            KeyNavigation.up: repeated
            KeyNavigation.down: ok
        }
        Text {
            objectName: "addProfileProblem"
            visible: sheet.problem !== ""
            width: parent.width
            wrapMode: Text.Wrap
            text: sheet.problem
            textFormat: Text.PlainText
            color: Theme.danger
            font.pixelSize: 15
        }
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancel

            objectName: "cancelProfile"
            text: "Cancel"
            KeyNavigation.right: ok
            Keys.onUpPressed: ownerPassword.forceActiveFocus()
            onClicked: sheet.close()
        }
        BarButton {
            id: ok

            objectName: "saveProfile"
            checked: true
            text: "Add profile"
            KeyNavigation.left: cancel
            Keys.onUpPressed: ownerPassword.forceActiveFocus()
            onClicked: sheet.save()
        }
    }
}
