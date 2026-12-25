pragma ComponentBehavior: Bound

import QtQuick
import "mail.js" as Mail

// Adds an email account: first what to call it and where it is, then signing in there,
// and last that it is ready. Nothing is kept unless the signing in went well.
Sheet {
    id: sheet

    // "name", "signin" or "done".
    property string step: "name"
    property string service: Mail.list[0].key
    // What the account is kept under.
    property string account
    property string address
    property string problem

    // The window was closed.
    signal closed()

    function begin() {
        step = "name"
        service = Mail.list[0].key
        address = ""
        problem = ""
        nameField.text = ""
        visible = true
        nameField.forceActiveFocus()
    }

    function next() {
        const name = nameField.text.trim()
        problem = name === "" ? "Give the account a name first."
                  : Mails.taken(name) ? "Another account has that name." : ""
        if (problem !== "") {
            nameField.forceActiveFocus()
            return
        }
        account = Mails.nextKey()
        step = "signin"
        attempt.active = true
        const form = attempt.item as MailSignIn
        form.enter()
    }

    function back() {
        attempt.active = false
        step = "name"
        nameField.forceActiveFocus()
    }

    // The service accepted it.
    function finish(who) {
        if (step !== "signin")
            return
        address = who
        Mails.add(account, nameField.text, service)
        const added = Mails.find(account)
        Notices.post({ source: "", icon: added.icon, title: added.name, text: "Added to Emails." })
        step = "done"
        okButton.forceActiveFocus()
    }

    function close() {
        attempt.active = false
        visible = false
        closed()
    }

    objectName: "addMailSheet"
    title: step === "done" ? "Your email is ready" : "Add email account"
    panelWidth: 640
    // With room for the open list on the first page.
    panelHeight: step === "signin" ? 540 : step === "name" ? 460 : 230
    closable: step !== "done"
    closeName: "closeAddMail"
    onDismissed: close()

    Column {
        width: parent.width
        spacing: 14
        visible: sheet.step === "name"
        // The open list lies over the button.
        z: 1

        Field {
            id: nameField

            inputName: "mailName"
            width: parent.width
            placeholder: "What to call it, such as Work"
            maximumLength: 24
            onAccepted: system.forceActiveFocus()
            Keys.onDownPressed: system.forceActiveFocus()
        }
        // Down opens the list. Once something is chosen there, Next is highlighted.
        Choice {
            id: system

            objectName: "mailSystem"
            width: parent.width
            options: Mail.list.map(entry => entry.name)
            value: Mail.find(sheet.service).name
            onChosen: value => {
                sheet.service = Mail.list.find(entry => entry.name === value).key
                nextButton.forceActiveFocus()
            }
            Keys.onUpPressed: event => {
                // In the open list it goes to the one above.
                event.accepted = !open
                if (!open)
                    nameField.forceActiveFocus()
            }
            Keys.onRightPressed: nextButton.forceActiveFocus()
        }
        Text {
            objectName: "addMailProblem"
            width: parent.width
            visible: sheet.problem !== ""
            wrapMode: Text.Wrap
            text: sheet.problem
            color: Theme.danger
            font.pixelSize: 16
        }
    }
    BarButton {
        id: nextButton

        objectName: "addMailNext"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: sheet.step === "name"
        primary: true
        text: "Next"
        onClicked: sheet.next()
        Keys.onUpPressed: system.forceActiveFocus()
        Keys.onLeftPressed: system.forceActiveFocus()
    }

    Loader {
        id: attempt

        anchors.fill: parent
        anchors.bottomMargin: 56
        visible: sheet.step === "signin"
        // Kept until the window is closed, as the button on the last page in the browser
        // leads back here.
        active: false
        sourceComponent: MailSignIn {
            id: signIn

            mailBox: MailBox {
                provider: sheet.service
                account: sheet.account
                home: "Settings"
                onStateChanged: {
                    if (state === "ready")
                        sheet.finish(address)
                }
                onBackAsked: SigningIn.backAsked("front", "")
            }
        }
    }
    BarButton {
        objectName: "addMailBack"
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        visible: sheet.step === "signin"
        text: "Back"
        onClicked: sheet.back()
        Keys.onUpPressed: (attempt.item as MailSignIn)?.enter()
    }

    Row {
        width: parent.width
        spacing: 14
        visible: sheet.step === "done"

        ServiceIcon {
            anchors.verticalCenter: parent.verticalCenter
            icon: Mail.find(sheet.service).icon
            size: 48
        }
        Text {
            objectName: "addMailDone"
            width: parent.width - 62
            anchors.verticalCenter: parent.verticalCenter
            wrapMode: Text.Wrap
            text: nameField.text.trim() + " now has a tab in Emails."
                  + (sheet.address !== "" ? "\n" + sheet.address : "")
            textFormat: Text.PlainText
            color: Theme.text
            font.pixelSize: 18
        }
    }
    BarButton {
        id: okButton

        objectName: "addMailOk"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: sheet.step === "done"
        primary: true
        text: "OK"
        onClicked: sheet.close()
    }
}
