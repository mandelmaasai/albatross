import QtQuick

// The Updates card in About in Settings. It looks for a newer version of Albatross,
// for Debian's updates, Firefox among them, and for new versions of the apps from
// Flathub, and lists what it found in a table of name and description. Install
// asks for the password in a window of its own, which lists the same; for Flathub
// alone no password is needed. Nothing is fetched until the button is pressed.
// Below it, whether to look for a new Firefox each time it starts.
Column {
    id: page

    required property Profiles profiles
    // Installing concerns the whole computer, which a restricted profile may not
    // touch.
    readonly property bool allowed: profiles.role !== "restricted"
    readonly property string step: Updater.state
    property string lastStep: ""

    // What was found, one row for each: Albatross, Firefox, Linux, the rest of
    // Debian, and the apps from Flathub.
    readonly property var rows: {
        const list = []
        if (Updater.version !== "")
            list.push({ key: "albatross", name: "Albatross " + Updater.version,
                        description: Updater.notes.length > 0 ? Updater.notes.join(" ")
                                                              : "A new version of Albatross." })
        if (Updater.firefox !== "")
            list.push({ key: "firefox", name: "Firefox " + Updater.firefox,
                        description: "The web browser. Closes holes that others could get in through." })
        if (Updater.linuxVersion !== "")
            list.push({ key: "linux", name: "Linux " + Updater.linuxVersion,
                        description: "The heart of the system. It is used after a restart." })
        // Without a new Linux, all but Firefox are the rest.
        const others = Updater.linuxVersion !== ""
                ? Updater.others : Updater.debian - (Updater.firefox !== "" ? 1 : 0)
        if (others > 0)
            list.push({ key: "debian", name: "Debian",
                        description: others === 1
                                     ? "1 other update that fixes and protects the rest of the system."
                                     : others + " other updates that fix and protect the rest of the system." })
        if (Updater.flathub > 0) {
            const apps = Updater.flathubApps
            const named = apps.length === 0 ? ""
                        : apps.length === 1 ? apps[0]
                        : apps.length <= 3 ? apps.slice(0, -1).join(", ") + " and " + apps[apps.length - 1]
                        : apps.length + " of your apps"
            list.push({ key: "flathub", name: "Apps from Flathub",
                        description: named !== "" ? "New versions of " + named + "."
                                                  : "What your apps from Flathub are built on." })
        }
        return list
    }

    // Install was pressed: the window for the password is opened by Settings.
    signal installAsked()

    // What is being done.
    function doing() {
        const stage = Updater.stage !== "" ? Updater.stage
                    : Updater.version !== "" ? "fetch"
                    : Updater.needsPassword ? "debian" : "flathub"
        return (stage === "fetch" ? "Getting version " + Updater.version
                : stage === "albatross" ? "Installing version " + Updater.version
                : stage === "flathub" ? "Updating the apps from Flathub"
                : "Installing the updates from Debian")
               + ". Do not turn off the computer."
    }

    function focusInstall() {
        // While it is installed, neither button is there.
        (installButton.visible ? installButton : check.visible ? check : firefoxToggle).forceActiveFocus()
    }

    spacing: 12

    // When something is found, Install is what comes next: it gets the keyboard,
    // and Settings brings it into view. It is put in its place first, which else
    // happens only when the screen is next drawn.
    // Only straight after looking: after a wrong password the window keeps it.
    onStepChanged: {
        const looked = lastStep === "checking"
        lastStep = step
        if (step === "found" && looked && allowed)
            Qt.callLater(() => {
                page.forceLayout()
                installButton.forceActiveFocus()
            })
    }

    BarButton {
        id: check

        objectName: "checkUpdates"
        visible: Updater.available && page.step !== "installing" && page.step !== "installed"
        enabled: page.step !== "checking"
        // Filled in: it is the one thing to do here, until something is found.
        primary: page.step !== "found"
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
              : page.step === "found" ? (page.rows.length === 1 ? "This can be updated:"
                                                                 : "These can be updated:")
              : page.step === "installing" ? page.doing()
              : page.step === "installed" ? Jobs.updatedText()
              : ""
        color: Theme.text
        font.pixelSize: 18
    }

    // What was found, as a table of name and description.
    Column {
        objectName: "updateTable"
        visible: page.step === "found" && page.rows.length > 0
        width: parent.width
        spacing: 8

        Row {
            width: parent.width
            spacing: 12

            Text {
                width: Math.round(parent.width * 0.36)
                text: "Name"
                color: Theme.muted
                font.pixelSize: 15
                font.bold: true
            }
            Text {
                width: parent.width - x
                text: "Description"
                color: Theme.muted
                font.pixelSize: 15
                font.bold: true
            }
        }
        Repeater {
            model: page.rows

            delegate: Column {
                id: row

                required property var modelData

                objectName: "updateRow-" + modelData.key
                width: parent.width
                spacing: 8

                Rectangle {
                    width: parent.width
                    height: 1
                    color: Theme.line
                }
                Row {
                    width: parent.width
                    spacing: 12

                    Text {
                        width: Math.round(parent.width * 0.36)
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        text: row.modelData.name
                        color: Theme.text
                        font.pixelSize: 17
                        font.weight: Font.Medium
                    }
                    Text {
                        width: parent.width - x
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        text: row.modelData.description
                        color: Theme.label
                        font.pixelSize: 16
                    }
                }
            }
        }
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
        width: parent.width
        wrapMode: Text.Wrap
        visible: page.step === "found" && !page.allowed
        text: "This profile cannot install it."
        color: Theme.muted
        font.pixelSize: 15
    }

    BarButton {
        id: installButton

        objectName: "installUpdate"
        visible: page.step === "found" && page.allowed
        primary: true
        text: "Install"
        // The apps from Flathub are the profile's own, and need no password.
        onClicked: {
            if (Updater.needsPassword)
                page.installAsked()
            else
                Updater.install("")
        }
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
        visible: page.step === "installed" && Updater.installedAlbatross && !restartComputer.visible
        checked: true
        text: "Log out now"
        onClicked: {
            page.profiles.logOut()
            Qt.exit(page.profiles.exitCode)
        }
    }
    // A new Linux is only used after a restart.
    BarButton {
        id: restartComputer

        objectName: "restartComputer"
        visible: page.step === "installed" && Updater.restart && Updater.installedDebian
        checked: true
        text: "Restart now"
        onClicked: power.restart()
    }
    Power {
        id: power
    }

    Rectangle {
        width: parent.width
        height: 1
        color: Theme.line
    }
    Toggle {
        id: firefoxToggle

        objectName: "toggle-firefoxUpdates"
        width: parent.width
        // The picture lies among the services', which are a folder further in.
        icon: "../apps/firefox.png"
        text: "Update web browser automatically"
        checked: Prefs.firefoxUpdates
        onToggled: Prefs.firefoxUpdates = !Prefs.firefoxUpdates
    }
    Text {
        objectName: "firefoxUpdatesHelp"
        width: parent.width
        wrapMode: Text.Wrap
        text: "Firefox often gets holes that others could use to get in. Turn this on to look "
              + "for an update every time you start the web browser."
        color: Theme.muted
        font.pixelSize: 15
    }
}
