import QtQuick

// Something of Debian's is done as administrator, so the profile's password is
// asked for: installing (the store), removing (Settings, Apps) or updating the
// lists of what there is (the store).
Sheet {
    id: sheet

    // "install", "remove" or "lists", and for which, as {id, name}.
    property string action: ""
    property var app: null
    // A restricted profile does not get here, but must not do it if it did.
    property bool allowed: true

    signal closed()

    function ask(what, which) {
        action = what
        app = which ? { id: which.id, name: which.name } : null
        ownerPassword.text = ""
        visible = true
        if (allowed)
            ownerPassword.forceActiveFocus()
        else
            cancelDebian.forceActiveFocus()
    }

    function close() {
        visible = false
        ownerPassword.text = ""
        closed()
    }

    function confirm() {
        if (!allowed || ownerPassword.text === "")
            return
        const password = ownerPassword.text
        if (action === "install")
            Packages.install(app.id, password)
        else if (action === "remove")
            Packages.remove(app.id, password)
        else
            Packages.updateLists(password)
        close()
    }

    objectName: "debianSheet"
    title: action === "install" ? "Install?" : action === "remove" ? "Remove?" : "Update the lists?"
    paper: true
    panelWidth: 600
    panelHeight: 440
    onDismissed: close()

    PasswordHeading {
        id: heading

        width: parent.width
        title: sheet.allowed ? "Enter your password" : sheet.title
        text: sheet.action === "install" ? "Install “" + (sheet.app?.name ?? "") + "”."
            : sheet.action === "remove" ? "Remove “" + (sheet.app?.name ?? "") + "”."
            : "Update Debian's lists of apps."
    }
    Text {
        id: explanation

        anchors.top: heading.bottom
        anchors.topMargin: 16
        width: parent.width
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        text: sheet.action === "install"
              ? "“" + (sheet.app?.name ?? "") + "” comes from Debian's own archive and is "
                + "installed for everybody on this computer. It is not shut in: it can reach every "
                + "file of the profile that runs it. Anyone but a restricted profile can install "
                + "or remove it."
              : sheet.action === "remove"
                ? "“" + (sheet.app?.name ?? "") + "” is removed for everybody who uses this "
                  + "computer, and what came with it if nothing else uses it. Your files stay."
                : "Debian's lists of apps are fetched from Debian's package servers, which see "
                  + "your network address."
        color: Theme.label
        font.pixelSize: 16
    }
    Field {
        id: ownerPassword

        inputName: "debianPassword"
        anchors.top: explanation.bottom
        anchors.topMargin: 14
        width: parent.width
        height: 56
        visible: sheet.allowed
        secret: true
        showable: true
        placeholder: "Your password"
        onAccepted: sheet.confirm()
        KeyNavigation.down: confirmDebian
    }
    Text {
        anchors.top: explanation.bottom
        anchors.topMargin: 14
        width: parent.width
        wrapMode: Text.Wrap
        visible: !sheet.allowed
        text: "This profile is not allowed to do that."
        color: Theme.danger
        font.pixelSize: 16
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancelDebian

            objectName: "cancelDebian"
            text: "Cancel"
            KeyNavigation.right: confirmDebian
            KeyNavigation.up: ownerPassword
            onClicked: sheet.close()
        }
        BarButton {
            id: confirmDebian

            objectName: "confirmDebian"
            visible: sheet.allowed
            danger: sheet.action === "remove"
            primary: sheet.action !== "remove"
            strong: Theme.forest
            text: sheet.action === "install" ? "Install" : sheet.action === "remove" ? "Remove" : "Update"
            KeyNavigation.left: cancelDebian
            KeyNavigation.up: ownerPassword
            onClicked: sheet.confirm()
        }
    }
}
