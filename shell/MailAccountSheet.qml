pragma ComponentBehavior: Bound

import QtQuick
import "mail.js" as Mail

// What can be done with an email account, from the three dots in Settings: give it
// another name, sign in to it again, or remove it.
Sheet {
    id: sheet

    // As Mails lists it.
    property var account: null
    // "menu", "rename", "signin" or "remove".
    property string step: "menu"
    property string problem
    // Said for a while on the first page, after something was done.
    property string done

    // The window was closed, and whether the account was removed.
    signal closed(bool removed)

    function begin(which) {
        account = which
        done = ""
        visible = true
        show("menu")
    }

    function show(page) {
        problem = ""
        attempt.active = page === "signin"
        step = page
        if (page === "menu") {
            renameButton.forceActiveFocus()
        } else if (page === "rename") {
            nameField.text = account.name
            nameField.forceActiveFocus()
            nameField.selectAll()
        } else if (page === "signin") {
            done = ""
            const form = attempt.item as MailSignIn
            form.enter()
        } else {
            keep.forceActiveFocus()
        }
    }

    function rename() {
        const name = nameField.text.trim()
        problem = name === "" ? "Write a name."
                : Mails.taken(name, account.key) ? "Another account has that name." : ""
        if (problem !== "") {
            nameField.forceActiveFocus()
            return
        }
        Mails.rename(account.key, name)
        account = Mails.find(account.key)
        done = "It is called " + name + " now."
        show("menu")
    }

    function signedIn() {
        if (step !== "signin")
            return
        Mails.renewed(account.key)
        done = "You are signed in again."
        show("menu")
    }

    function close(removed) {
        attempt.active = false
        visible = false
        closed(removed)
    }

    objectName: "mailAccountSheet"
    title: step === "rename" ? "Rename " + (account?.name ?? "")
           : step === "remove" ? "Remove " + (account?.name ?? "") + "?"
           : account?.name ?? ""
    panelWidth: 640
    panelHeight: step === "signin" ? 540 : step === "menu" ? 350 : 270
    closable: step === "menu"
    closeName: "closeMailAccount"
    onDismissed: {
        if (step === "menu")
            close(false)
        else
            show("menu")
    }

    // Which account it is, and the choices.
    Column {
        width: parent.width
        spacing: 12
        visible: sheet.step === "menu"

        Row {
            spacing: 12

            ServiceIcon {
                anchors.verticalCenter: parent.verticalCenter
                icon: sheet.account?.icon ?? ""
                size: 32
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: (Mail.find(sheet.account?.service ?? "")?.name ?? "")
                      + (box.address !== "" ? ", " + box.address : "")
                textFormat: Text.PlainText
                color: Theme.label
                font.pixelSize: 17
            }
        }
        BarButton {
            id: renameButton

            objectName: "renameMail"
            width: parent.width
            text: "Rename"
            onClicked: sheet.show("rename")
            Keys.onDownPressed: againButton.forceActiveFocus()
        }
        BarButton {
            id: againButton

            objectName: "signInAgain"
            width: parent.width
            text: "Sign in again"
            onClicked: sheet.show("signin")
            Keys.onUpPressed: renameButton.forceActiveFocus()
            Keys.onDownPressed: removeButton.forceActiveFocus()
        }
        BarButton {
            id: removeButton

            objectName: "removeMail"
            width: parent.width
            danger: true
            text: "Remove"
            onClicked: sheet.show("remove")
            Keys.onUpPressed: againButton.forceActiveFocus()
        }
        Text {
            objectName: "mailAccountDone"
            width: parent.width
            visible: sheet.done !== ""
            wrapMode: Text.Wrap
            text: sheet.done
            textFormat: Text.PlainText
            color: Theme.accent
            font.pixelSize: 16
        }
    }

    // What is shown on the first page, and what takes away the password when removed.
    MailBox {
        id: box

        provider: sheet.account?.service ?? ""
        account: sheet.account?.key ?? ""
    }
    Connections {
        target: Mails

        function onRenewed(key) {
            if (key === sheet.account?.key)
                box.reload()
        }
    }

    // A new name.
    Column {
        width: parent.width
        spacing: 12
        visible: sheet.step === "rename"

        Field {
            id: nameField

            inputName: "mailNewName"
            width: parent.width
            maximumLength: 24
            onAccepted: sheet.rename()
            Keys.onDownPressed: saveName.forceActiveFocus()
        }
        Text {
            objectName: "renameMailProblem"
            width: parent.width
            visible: sheet.problem !== ""
            wrapMode: Text.Wrap
            text: sheet.problem
            color: Theme.danger
            font.pixelSize: 16
        }
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8
        visible: sheet.step === "rename"

        BarButton {
            id: cancelName

            text: "Cancel"
            onClicked: sheet.show("menu")
            Keys.onUpPressed: nameField.forceActiveFocus()
            Keys.onRightPressed: saveName.forceActiveFocus()
        }
        BarButton {
            id: saveName

            objectName: "saveMailName"
            primary: true
            text: "Save"
            onClicked: sheet.rename()
            Keys.onUpPressed: nameField.forceActiveFocus()
            Keys.onLeftPressed: cancelName.forceActiveFocus()
        }
    }

    // Signing in, as when the account was added. It is kept until the window is closed,
    // as the button on the last page in the browser leads back here.
    Loader {
        id: attempt

        anchors.fill: parent
        anchors.bottomMargin: 56
        visible: sheet.step === "signin"
        active: false
        sourceComponent: MailSignIn {
            mailBox: MailBox {
                provider: sheet.account.service
                account: sheet.account.key
                home: "Settings"
                onSignedIn: sheet.signedIn()
                onBackAsked: SigningIn.backAsked("front", "")
            }
        }
    }
    BarButton {
        objectName: "signInAgainBack"
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        visible: sheet.step === "signin"
        text: "Back"
        onClicked: sheet.show("menu")
        Keys.onUpPressed: (attempt.item as MailSignIn)?.enter()
    }

    // Asks before it is removed.
    Text {
        width: parent.width
        visible: sheet.step === "remove"
        wrapMode: Text.Wrap
        text: "It goes away from Albatross. Your mail stays where it is, and you can add the "
              + "account again."
        color: Theme.text
        font.pixelSize: 17
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 10
        visible: sheet.step === "remove"

        BarButton {
            id: keep

            objectName: "keepMail"
            text: "Cancel"
            onClicked: sheet.show("menu")
            Keys.onRightPressed: removeYes.forceActiveFocus()
        }
        BarButton {
            id: removeYes

            objectName: "removeMailYes"
            danger: true
            text: "Remove"
            onClicked: {
                box.forget(sheet.account.key)
                Notices.post({ source: "", icon: sheet.account.icon, title: sheet.account.name,
                               text: "Removed from Emails." })
                Mails.remove(sheet.account.key)
                sheet.close(true)
            }
            Keys.onLeftPressed: keep.forceActiveFocus()
        }
    }
}
