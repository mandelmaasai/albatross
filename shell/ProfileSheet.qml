import QtQuick

// What is done to a profile, in steps. First the choices: for another profile, an
// owner chooses what it may do; anybody can encrypt their own, and an owner
// another's. Then, after Save, the password of the one asking, in a step of its
// own. Removing another profile asks once more before that, and giving it a new
// password asks for the new one first.
Sheet {
    id: sheet

    required property Profiles profiles
    property string profileId: ""
    property string profileName: ""
    // As it was, and as it is chosen.
    property string startRole: "user"
    property string role: "user"
    property string encryption: ""
    property bool encrypt: false
    // "choose", "remove", "reset" or "password".
    property string step: "choose"
    // What the password is for: "save", "remove" or "reset".
    property string action: "save"
    property string problem: ""
    readonly property bool own: profileId === profiles.currentId
    readonly property bool roleChanged: !own && role !== startRole
    readonly property bool encryptionChanged: encrypt !== (encryption !== "")

    // The window was closed, by Cancel, Esc or a change.
    signal closed()

    function begin(profile) {
        profileId = profile.id
        profileName = profile.name
        startRole = profile.role
        role = profile.role
        encryption = profile.encryption || ""
        encrypt = encryption !== ""
        step = "choose"
        problem = ""
        password.text = ""
        visible = true
        Qt.callLater(() => {
            if (sheet.own)
                encryptBox.forceActiveFocus()
            else
                roles.focusChosen()
        })
    }

    function close() {
        visible = false
        closed()
    }

    function save() {
        if (!roleChanged && !encryptionChanged) {
            close()
            return
        }
        ask("save")
    }

    function ask(what) {
        action = what
        step = "password"
        problem = ""
        password.text = ""
        password.forceActiveFocus()
    }

    function back() {
        problem = ""
        // From the password back to the step before it; from that, to the choices.
        if (step === "password" && action === "remove") {
            step = "remove"
            keep.forceActiveFocus()
        } else if (step === "password" && action === "reset") {
            step = "reset"
            newPassword.forceActiveFocus()
        } else {
            step = "choose"
            if (own)
                encryptBox.forceActiveFocus()
            else
                roles.focusChosen()
        }
    }

    // From the new password to the owner's.
    function toOwner() {
        problem = profiles.check(newPassword.text, profileId)
        if (problem === "" && newPassword.text !== newAgain.text)
            problem = "The two passwords are not the same."
        if (problem === "")
            ask("reset")
    }

    function apply() {
        if (action === "remove") {
            problem = profiles.remove(profileId, password.text)
        } else if (action === "reset") {
            problem = profiles.resetPassword(profileId, newPassword.text, password.text)
            if (problem === "" && encryption === "on")
                encryption = "pending"
        } else {
            problem = roleChanged ? profiles.setRole(profileId, role, password.text) : ""
            if (problem === "")
                startRole = role
            if (problem === "" && encryptionChanged) {
                problem = profiles.setEncryption(profileId, encrypt, password.text)
                if (problem === "")
                    encryption = encrypt ? "pending" : ""
            }
        }
        if (problem === "") {
            close()
            return
        }
        password.text = ""
        password.forceActiveFocus()
    }

    // What is about to happen, said once more before the password.
    function summary() {
        if (action === "remove")
            return profileName + " is removed, with all of its files."
        if (action === "reset")
            return encryption === "on"
                    ? profileName + " gets a new password. " + profileName
                      + "'s files are removed, and the profile starts over empty."
                    : profileName + " gets a new password. Apps ask " + profileName
                      + " to sign in again."
        const lines = []
        if (roleChanged)
            lines.push(profileName + " becomes " + (role === "owner" ? "an Owner"
                        : role === "user" ? "a User" : "a Restricted user") + ".")
        if (encryptionChanged)
            lines.push(encrypt ? (own ? "Your profile is encrypted the next time you sign in."
                                      : profileName + "'s profile is encrypted the next time "
                                        + profileName + " signs in.")
                               : (own ? "Your profile is not encrypted after all."
                                      : profileName + "'s profile is not encrypted after all."))
        return lines.join("\n")
    }

    objectName: "profileSheet"
    title: step === "remove" ? "Remove " + profileName + "?"
           : step === "reset" ? "A new password for " + profileName
           : step === "password" ? "Your password"
           : own ? "Your profile" : profileName
    paper: step === "reset" || step === "password"
    // As wide as Add a profile, for the same boxes.
    panelWidth: 700
    panelHeight: step === "choose" ? (own ? 290 : 636) : step === "remove" ? 300
                 : step === "reset" ? (encryption === "on" ? 554 : 474) : 380
    onDismissed: close()

    // The choices.
    Column {
        visible: sheet.step === "choose"
        width: parent.width
        spacing: 12

        Text {
            visible: !sheet.own
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: "What may " + sheet.profileName + " do?"
            color: Theme.label
            font.pixelSize: 16
        }
        RoleChoice {
            id: roles

            visible: !sheet.own
            width: parent.width
            role: sheet.role
            below: encryptBox
            onChosen: chosen => sheet.role = chosen
        }
        CheckBox {
            id: encryptBox

            objectName: "encryptProfile"
            width: parent.width
            enabled: sheet.encryption !== "on"
            checked: sheet.encrypt
            text: sheet.own ? "Encrypt your profile" : "Encrypt " + sheet.profileName + "'s profile"
            about: sheet.encryption === "on"
                   ? "It is encrypted. That cannot be turned off."
                   : "The files are locked with " + (sheet.own ? "your" : sheet.profileName + "'s")
                     + " password, the next time " + (sheet.own ? "you sign" : "they sign")
                     + " in. Without the password nobody can read them, also if the "
                     + "computer is stolen. If the password is forgotten, the files are lost."
            Keys.onUpPressed: {
                if (!sheet.own)
                    roles.focusChosen()
            }
            Keys.onDownPressed: (saveRole.enabled ? saveRole : cancel).forceActiveFocus()
            onToggled: sheet.encrypt = !sheet.encrypt
        }
    }

    // Asking once more before removing.
    Text {
        objectName: "removeWarning"
        visible: sheet.step === "remove"
        width: parent.width
        wrapMode: Text.Wrap
        text: "The documents, settings, accounts and chats of " + sheet.profileName
              + " are removed for good. They cannot be put back."
        textFormat: Text.PlainText
        color: Theme.text
        font.pixelSize: 17
    }

    // A new password for another profile.
    Column {
        visible: sheet.step === "reset"
        width: parent.width
        spacing: 12

        PasswordHeading {
            width: parent.width
            bottomPadding: 4
            title: "A new password"
            text: "For " + sheet.profileName + ", who signs in with it from now on."
        }
        Field {
            id: newPassword

            inputName: "resetPassword"
            width: parent.width
            secret: true
            showable: true
            placeholder: "New password"
            onAccepted: newAgain.forceActiveFocus()
            KeyNavigation.down: newAgain
        }
        PasswordMeter {
            width: parent.width
            profiles: sheet.profiles
            password: newPassword.text
            who: sheet.profileId
            name: "resetPasswordMeter"
        }
        Field {
            id: newAgain

            inputName: "resetAgain"
            width: parent.width
            secret: true
            showable: true
            placeholder: "New password once more"
            onAccepted: sheet.toOwner()
            KeyNavigation.up: newPassword
            KeyNavigation.down: resetNext
        }
        // The files of an encrypted profile are locked with the old password.
        Rectangle {
            objectName: "resetWarning"
            visible: sheet.encryption === "on"
            width: parent.width
            height: resetWords.height + 24
            radius: 10
            color: Theme.dangerSoft

            Text {
                id: resetWords

                x: 14
                y: 12
                width: parent.width - 28
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                text: sheet.profileName + "'s profile is encrypted with the old password. With a "
                      + "new one, " + sheet.profileName + "'s files are lost for good, and the "
                      + "profile starts over empty."
                color: Theme.danger
                font.pixelSize: 15
            }
        }
        Text {
            visible: sheet.step === "reset" && sheet.problem !== ""
            width: parent.width
            wrapMode: Text.Wrap
            text: sheet.problem
            textFormat: Text.PlainText
            color: Theme.danger
            font.pixelSize: 15
        }
    }

    // The password, last.
    Column {
        visible: sheet.step === "password"
        width: parent.width
        spacing: 16

        PasswordHeading {
            width: parent.width
            title: "Enter your password"
            textName: "profileSummary"
            text: sheet.step === "password" ? sheet.summary() : ""
        }
        Field {
            id: password

            inputName: "approvePassword"
            width: parent.width
            height: 56
            secret: true
            showable: true
            placeholder: "Your password, to allow it"
            onAccepted: sheet.apply()
            Keys.onDownPressed: confirm.forceActiveFocus()
        }
        Text {
            objectName: "profileProblem"
            visible: sheet.problem !== ""
            width: parent.width
            wrapMode: Text.Wrap
            text: sheet.problem
            textFormat: Text.PlainText
            color: Theme.danger
            font.pixelSize: 15
        }
    }

    BarButton {
        id: askRemove

        objectName: "removeProfile"
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        visible: sheet.step === "choose" && !sheet.own
        danger: true
        text: "Remove"
        KeyNavigation.right: askReset
        Keys.onUpPressed: encryptBox.forceActiveFocus()
        onClicked: {
            sheet.step = "remove"
            sheet.action = "remove"
            keep.forceActiveFocus()
        }
    }
    BarButton {
        id: askReset

        objectName: "resetProfilePassword"
        anchors.left: askRemove.right
        anchors.leftMargin: 8
        anchors.bottom: parent.bottom
        visible: sheet.step === "choose" && !sheet.own
        text: "New password"
        KeyNavigation.left: askRemove
        KeyNavigation.right: cancel
        Keys.onUpPressed: encryptBox.forceActiveFocus()
        onClicked: {
            sheet.step = "reset"
            sheet.action = "reset"
            sheet.problem = ""
            newPassword.text = ""
            newAgain.text = ""
            newPassword.forceActiveFocus()
        }
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: sheet.step === "choose"
        spacing: 8

        BarButton {
            id: cancel

            objectName: "cancelRole"
            text: "Cancel"
            KeyNavigation.left: askReset.visible ? askReset : null
            KeyNavigation.right: saveRole
            Keys.onUpPressed: encryptBox.forceActiveFocus()
            onClicked: sheet.close()
        }
        BarButton {
            id: saveRole

            objectName: "saveRole"
            primary: true
            // One's own profile has only the box, which is ticked by choice first.
            text: sheet.own ? "Turn on" : "Save"
            enabled: !sheet.own || sheet.encryptionChanged
            KeyNavigation.left: cancel
            Keys.onUpPressed: encryptBox.forceActiveFocus()
            onClicked: sheet.save()
        }
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: sheet.step === "remove"
        spacing: 8

        BarButton {
            id: keep

            objectName: "keepProfile"
            text: "Keep"
            KeyNavigation.right: removeForGood
            onClicked: sheet.close()
        }
        BarButton {
            id: removeForGood

            objectName: "removeForGood"
            danger: true
            text: "Remove"
            KeyNavigation.left: keep
            onClicked: sheet.ask("remove")
        }
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: sheet.step === "reset"
        spacing: 8

        BarButton {
            id: resetBack

            objectName: "resetBack"
            text: "Back"
            KeyNavigation.right: resetNext
            Keys.onUpPressed: newAgain.forceActiveFocus()
            onClicked: sheet.back()
        }
        BarButton {
            id: resetNext

            objectName: "resetNext"
            primary: true
            strong: Theme.forest
            text: "Next"
            KeyNavigation.left: resetBack
            Keys.onUpPressed: newAgain.forceActiveFocus()
            onClicked: sheet.toOwner()
        }
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: sheet.step === "password"
        spacing: 8

        BarButton {
            id: backButton

            objectName: "backProfile"
            text: "Back"
            KeyNavigation.right: confirm
            Keys.onUpPressed: password.forceActiveFocus()
            onClicked: sheet.back()
        }
        BarButton {
            id: confirm

            objectName: "confirmProfile"
            primary: true
            strong: Theme.forest
            danger: sheet.action === "remove" || (sheet.action === "reset" && sheet.encryption === "on")
            text: sheet.action === "remove" ? "Remove" : "Save"
            KeyNavigation.left: backButton
            Keys.onUpPressed: password.forceActiveFocus()
            onClicked: sheet.apply()
        }
    }
}
