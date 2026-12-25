import QtQuick

// Changing the password of the one who is logged in.
Sheet {
    id: sheet

    required property Profiles profiles
    property string problem: ""

    // The password was changed.
    signal changed()
    // The window was closed, by Cancel, Esc or the change.
    signal closed()

    function begin() {
        present.text = ""
        next.text = ""
        again.text = ""
        problem = ""
        visible = true
        present.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    function save() {
        problem = profiles.check(next.text, profiles.currentId)
        if (problem !== "")
            return
        if (next.text !== again.text) {
            problem = "The two new passwords are not the same."
            return
        }
        problem = profiles.changePassword(present.text, next.text)
        if (problem === "") {
            close()
            changed()
        }
    }

    objectName: "passwordSheet"
    title: "Change password"
    panelWidth: 480
    panelHeight: 494
    onDismissed: close()

    Column {
        width: parent.width
        spacing: 12

        Field {
            id: present

            inputName: "presentPassword"
            width: parent.width
            secret: true
            placeholder: "Present password"
            onAccepted: next.forceActiveFocus()
            KeyNavigation.down: next
        }
        Field {
            id: next

            inputName: "nextPassword"
            width: parent.width
            secret: true
            placeholder: "New password"
            onAccepted: again.forceActiveFocus()
            KeyNavigation.up: present
            KeyNavigation.down: again
        }
        PasswordMeter {
            width: parent.width
            profiles: sheet.profiles
            password: next.text
            who: sheet.profiles.currentId
            name: "nextPasswordMeter"
        }
        Field {
            id: again

            inputName: "againPassword"
            width: parent.width
            secret: true
            placeholder: "New password once more"
            onAccepted: sheet.save()
            KeyNavigation.up: next
            KeyNavigation.down: ok
        }
        Text {
            objectName: "passwordProblem"
            width: parent.width
            wrapMode: Text.Wrap
            visible: sheet.problem !== ""
            text: sheet.problem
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

            objectName: "cancelPassword"
            text: "Cancel"
            KeyNavigation.right: ok
            Keys.onUpPressed: again.forceActiveFocus()
            onClicked: sheet.close()
        }
        BarButton {
            id: ok

            objectName: "savePassword"
            checked: true
            text: "Change"
            KeyNavigation.left: cancel
            Keys.onUpPressed: again.forceActiveFocus()
            onClicked: sheet.save()
        }
    }
}
