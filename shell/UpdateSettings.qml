import QtQuick

// The part of About in Settings that looks for a newer version and installs it.
// Nothing is fetched until the button is pressed.
Column {
    id: page

    required property Profiles profiles
    // Installing concerns the whole computer, which a restricted profile may not
    // touch.
    readonly property bool allowed: profiles.role !== "restricted"
    readonly property string step: Updater.state

    function install() {
        if (password.text === "")
            return
        Updater.install(password.text)
        password.text = ""
    }

    spacing: 12

    BarButton {
        id: check

        objectName: "checkUpdates"
        visible: Updater.available && page.step !== "installing" && page.step !== "installed"
        enabled: page.step !== "checking"
        text: "Check for updates"
        onClicked: Updater.check()
    }

    Text {
        objectName: "updateStatus"
        width: parent.width
        wrapMode: Text.Wrap
        visible: text !== ""
        textFormat: Text.PlainText
        text: !Updater.available ? "Updates work in the installed Albatross."
              : page.step === "checking" ? "Looking…"
              : page.step === "current" ? "You have the latest version."
              : page.step === "found" ? "Version " + Updater.version + " is available."
              : page.step === "installing"
                ? (Updater.percent >= 0 && Updater.percent < 40 ? "Getting version "
                                                                : "Installing version ")
                  + Updater.version + ". Do not turn off the computer."
              : page.step === "installed"
                ? "Version " + Updater.version + " is installed. Log in again to use it."
              : ""
        color: Theme.text
        font.pixelSize: 18
    }

    // How far the update has come.
    Row {
        visible: page.step === "installing"
        width: parent.width
        spacing: 12

        Rectangle {
            id: track

            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - 60
            height: 14
            radius: 7
            color: Theme.line

            Rectangle {
                objectName: "updateBar"
                width: parent.width * Math.max(0, Updater.percent) / 100
                height: parent.height
                radius: parent.radius
                color: Theme.night
            }
        }
        Text {
            objectName: "updatePercent"
            anchors.verticalCenter: parent.verticalCenter
            text: Updater.percent >= 0 ? Updater.percent + "%" : "…"
            color: Theme.text
            font.pixelSize: 16
        }
    }

    Text {
        objectName: "updateNotes"
        width: parent.width
        wrapMode: Text.Wrap
        visible: page.step === "found" && Updater.notes.length > 0
        textFormat: Text.PlainText
        text: Updater.notes.join("\n")
        color: Theme.muted
        font.pixelSize: 16
    }

    Text {
        width: parent.width
        wrapMode: Text.Wrap
        visible: page.step === "found" && !page.allowed
        text: "This profile cannot install it."
        color: Theme.muted
        font.pixelSize: 15
    }

    Field {
        id: password

        inputName: "updatePassword"
        visible: page.step === "found" && page.allowed
        secret: true
        placeholder: "Your password"
        onAccepted: page.install()
        KeyNavigation.up: check
        KeyNavigation.down: installButton
    }
    BarButton {
        id: installButton

        objectName: "installUpdate"
        visible: password.visible
        checked: true
        text: "Install"
        Keys.onUpPressed: password.forceActiveFocus()
        onClicked: page.install()
    }

    Text {
        objectName: "updateProblem"
        width: parent.width
        wrapMode: Text.Wrap
        visible: Updater.problem !== ""
        textFormat: Text.PlainText
        text: Updater.problem
        color: Theme.danger
        font.pixelSize: 15
    }

    BarButton {
        objectName: "restartAlbatross"
        visible: page.step === "installed"
        checked: true
        text: "Log out now"
        onClicked: {
            page.profiles.logOut()
            Qt.exit(page.profiles.exitCode)
        }
    }
}
