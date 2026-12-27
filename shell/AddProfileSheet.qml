import QtQuick

// An owner adds a profile, in three steps: the name and what it may do; its
// password, and whether it is encrypted; and last the owner's own password.
Sheet {
    id: sheet

    required property Profiles profiles
    // "who", "secret" or "owner".
    property string step: "who"
    property string role: ""
    property bool encrypt: true
    property string problem: ""
    readonly property string wanted: newName.text.trim().replace(/\s+/g, " ")
    readonly property string roleName: role === "owner" ? "an Owner"
                                      : role === "restricted" ? "a Restricted user" : "a User"

    // The profile was added.
    signal added(string name)
    // The window was closed, by Cancel, Esc or the adding.
    signal closed()

    function begin() {
        newName.text = ""
        newPassword.text = ""
        repeated.text = ""
        ownerPassword.text = ""
        role = ""
        encrypt = true
        problem = ""
        step = "who"
        visible = true
        newName.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    // From the name and the role to the password.
    function toSecret() {
        problem = profiles.list.length >= profiles.most
                ? "There are already " + profiles.most + " profiles, which is the most."
                : wanted === "" ? "Give the profile a name."
                : wanted.length > 40 ? "The name is too long."
                : profiles.list.some(entry => entry.name.toLowerCase() === wanted.toLowerCase())
                  ? "There is already a profile with that name."
                : role === "" ? "Choose what " + wanted + " may do."
                : ""
        if (problem !== "")
            return
        step = "secret"
        newPassword.forceActiveFocus()
    }

    // From the password to the owner's.
    function toOwner() {
        problem = profiles.check(newPassword.text, wanted)
        if (problem === "" && newPassword.text !== repeated.text)
            problem = "The two passwords are not the same."
        if (problem !== "")
            return
        step = "owner"
        ownerPassword.text = ""
        ownerPassword.forceActiveFocus()
    }

    function back() {
        problem = ""
        if (step === "owner") {
            step = "secret"
            newPassword.forceActiveFocus()
        } else {
            step = "who"
            newName.forceActiveFocus()
        }
    }

    function save() {
        problem = profiles.create(wanted, newPassword.text, ownerPassword.text, role, encrypt)
        if (problem === "") {
            added(wanted)
            close()
            return
        }
        ownerPassword.text = ""
        ownerPassword.forceActiveFocus()
    }

    objectName: "addProfileSheet"
    title: step === "who" ? "Add a profile"
           : step === "secret" ? wanted + "'s password"
           : "Your password"
    paper: step === "owner"
    // Wide enough for the round pictures beside what each role means.
    panelWidth: 700
    panelHeight: step === "who" ? 606 : step === "secret" ? 624 : 360
    onDismissed: close()

    // The name, and what the profile may do.
    Column {
        visible: sheet.step === "who"
        width: parent.width
        spacing: 12

        Field {
            id: newName

            inputName: "newName"
            width: parent.width
            placeholder: "Name"
            onAccepted: roles.focusChosen()
            Keys.onDownPressed: roles.focusChosen()
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: "What may " + (sheet.wanted || "the profile") + " do?"
            color: Theme.label
            font.pixelSize: 16
        }
        RoleChoice {
            id: roles

            width: parent.width
            role: sheet.role
            above: newName
            below: next
            onChosen: chosen => {
                sheet.role = chosen
                sheet.problem = ""
                next.forceActiveFocus()
            }
        }
    }

    // Its password, and whether it is encrypted: two parts.
    Column {
        visible: sheet.step === "secret"
        width: parent.width
        spacing: 12

        Text {
            text: "Password"
            color: Theme.text
            font.pixelSize: 19
            font.bold: true
        }
        Field {
            id: newPassword

            inputName: "newPassword"
            width: parent.width
            secret: true
            showable: true
            placeholder: "Password"
            onAccepted: repeated.forceActiveFocus()
            KeyNavigation.down: repeated
        }
        PasswordMeter {
            width: parent.width
            profiles: sheet.profiles
            password: newPassword.text
            who: sheet.wanted
            name: "newPasswordMeter"
        }
        Field {
            id: repeated

            inputName: "repeatedPassword"
            width: parent.width
            secret: true
            showable: true
            placeholder: "Password once more"
            onAccepted: sheet.toOwner()
            KeyNavigation.up: newPassword
            KeyNavigation.down: encryptNew
        }
        Rectangle {
            width: parent.width
            height: 1
            color: Theme.line
        }
        Text {
            text: "Encryption"
            color: Theme.text
            font.pixelSize: 19
            font.bold: true
        }
        CheckBox {
            id: encryptNew

            objectName: "encryptNew"
            width: parent.width
            checked: sheet.encrypt
            text: "Encrypt " + sheet.wanted + "'s profile"
            about: "The files are locked with this password. Without it nobody can read them, "
                   + "also if the computer is stolen. If it is forgotten, the files are lost."
            Keys.onUpPressed: repeated.forceActiveFocus()
            Keys.onDownPressed: toOwnerButton.forceActiveFocus()
            onToggled: sheet.encrypt = !sheet.encrypt
        }
    }

    // Last, the owner allows it.
    Column {
        visible: sheet.step === "owner"
        width: parent.width
        spacing: 16

        PasswordHeading {
            width: parent.width
            title: "Enter your password"
            textName: "addProfileSummary"
            text: sheet.wanted + " is added as " + sheet.roleName + "."
                  + (sheet.encrypt ? " The profile is encrypted the first time " + sheet.wanted
                                     + " signs in." : " The profile is not encrypted.")
        }
        Field {
            id: ownerPassword

            inputName: "ownerPassword"
            width: parent.width
            height: 56
            secret: true
            showable: true
            placeholder: "Your password, to allow it"
            onAccepted: sheet.save()
            KeyNavigation.down: ok
        }
    }

    Text {
        objectName: "addProfileProblem"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 60
        visible: sheet.problem !== ""
        wrapMode: Text.Wrap
        text: sheet.problem
        textFormat: Text.PlainText
        color: Theme.danger
        font.pixelSize: 15
    }

    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancel

            objectName: "cancelProfile"
            text: sheet.step === "who" ? "Cancel" : "Back"
            KeyNavigation.right: sheet.step === "who" ? next : sheet.step === "secret" ? toOwnerButton : ok
            Keys.onUpPressed: {
                if (sheet.step === "who")
                    roles.focusChosen()
                else if (sheet.step === "secret")
                    encryptNew.forceActiveFocus()
                else
                    ownerPassword.forceActiveFocus()
            }
            onClicked: {
                if (sheet.step === "who")
                    sheet.close()
                else
                    sheet.back()
            }
        }
        BarButton {
            id: next

            objectName: "nextProfile"
            visible: sheet.step === "who"
            primary: true
            text: "Next"
            KeyNavigation.left: cancel
            Keys.onUpPressed: roles.focusChosen()
            onClicked: sheet.toSecret()
        }
        BarButton {
            id: toOwnerButton

            objectName: "toOwner"
            visible: sheet.step === "secret"
            primary: true
            text: "Add profile"
            KeyNavigation.left: cancel
            Keys.onUpPressed: encryptNew.forceActiveFocus()
            onClicked: sheet.toOwner()
        }
        BarButton {
            id: ok

            objectName: "saveProfile"
            visible: sheet.step === "owner"
            primary: true
            strong: Theme.forest
            text: "Add profile"
            KeyNavigation.left: cancel
            Keys.onUpPressed: ownerPassword.forceActiveFocus()
            onClicked: sheet.save()
        }
    }
}
