import QtQuick
import "news.js" as News

// The Updates card in About in Settings. It looks for a newer version of Albatross,
// for Debian's updates, Firefox among them, and for new versions of the apps from
// Flathub, and lists what it found in a table of name and description. Install
// asks for the password in a window of its own, which lists the same; for Flathub
// alone no password is needed. Nothing is fetched until the button is pressed.
// Each app from Flathub is a row of its own, by its name: the app is what matters,
// not where it comes from. Last, Automatic updates: a switch that turns all three
// kinds on or off together, how many of them are on, and Settings, which opens the
// window where each is chosen (AutomaticUpdates.qml).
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
        for (const app of Updater.flathubApps)
            list.push({ key: "app-" + app, name: app, description: "A new version of the app." })
        // Only what the apps are built on.
        if (Updater.flathub > 0 && Updater.flathubApps.length === 0)
            list.push({ key: "flathub", name: "Parts of your apps",
                        description: "What your apps are built on." })
        return list
    }

    // What is new in the version of Albatross offered, after the one that runs.
    readonly property var news: Updater.version !== ""
                                ? News.since(Qt.application.version, Updater.version) : []

    // Install was pressed: the window for the password is opened by Settings.
    signal installAsked()
    // Details by Albatross was pressed: Settings shows what is new in it.
    signal newsAsked(var news)
    // Settings by Automatic updates was pressed: Settings opens the window.
    signal automaticAsked()

    // What is installed by itself: Albatross and Debian, Firefox, and the apps. The
    // first two are the same for the whole computer and only an owner changes them.
    readonly property var chosen: Updater.automatic
    readonly property bool wholeComputer: profiles.owner && Updater.available
    readonly property int automaticCount: (chosen.system === true ? 1 : 0)
                                          + (chosen.firefox === true ? 1 : 0)
                                          + (Prefs.appsUpdate ? 1 : 0)
    // On while any of what this profile may change is installed by itself.
    readonly property bool automaticOn: wholeComputer ? automaticCount > 0 : Prefs.appsUpdate
    property string automaticProblem: ""

    // All that this profile may change, on or off together.
    function toggleAutomatic() {
        const on = !automaticOn
        automaticProblem = ""
        if (wholeComputer) {
            Updater.setAutomatic(on, on)
            // Also the question when Firefox starts, if that was turned away before.
            if (on)
                Prefs.firefoxUpdates = true
        }
        Prefs.appsUpdate = on
    }
    function focusAutomatic() {
        automaticRow.forceActiveFocus()
    }
    function focusAutomaticSettings() {
        automaticSettings.forceActiveFocus()
    }

    Connections {
        target: Updater

        function onAutomaticFailed(problem) {
            page.automaticProblem = problem
        }
    }

    // What is being done.
    function doing() {
        const stage = Updater.stage !== "" ? Updater.stage
                    : Updater.version !== "" ? "fetch"
                    : Updater.needsPassword ? "debian" : "flathub"
        return (stage === "fetch" ? "Getting version " + Updater.version
                : stage === "albatross" ? "Installing version " + Updater.version
                : stage === "flathub" ? "Updating " + (Jobs.namesOf(Updater.flathubApps) || "your apps")
                : "Installing the updates from Debian")
               + ". Do not turn off the computer."
    }

    // Back from What's new, to Details.
    function focusDetails() {
        for (let i = 0; i < rowList.count; ++i) {
            const row = rowList.itemAt(i)
            if (row && row.details.visible) {
                row.details.forceActiveFocus()
                return
            }
        }
        focusInstall()
    }

    function focusInstall() {
        // While it is installed, neither button is there.
        (installButton.visible ? installButton : check).forceActiveFocus()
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
            id: rowList

            model: page.rows

            delegate: Column {
                id: row

                required property var modelData
                property alias details: detailsLink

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
                    Column {
                        width: parent.width - x

                        Text {
                            width: parent.width
                            wrapMode: Text.Wrap
                            textFormat: Text.PlainText
                            text: row.modelData.description
                            color: Theme.label
                            font.pixelSize: 16
                        }
                        // What is new in it, in pictures and sentences.
                        LinkButton {
                            id: detailsLink

                            objectName: "updateDetails"
                            x: -12
                            visible: row.modelData.key === "albatross" && page.news.length > 0
                            text: "Details"
                            onClicked: page.newsAsked(page.news)
                        }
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
                color: Theme.forest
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

    // Automatic updates: the switch, how many of the three are on, and the way to them.
    Rectangle {
        id: automaticRow

        objectName: "automaticUpdates"
        width: parent.width
        height: 64
        radius: 12
        color: automaticArea.containsMouse ? Theme.hover : Theme.panel
        border.color: activeFocus ? Theme.focus : Theme.line
        border.width: activeFocus ? 4 : 2
        activeFocusOnTab: true
        Accessible.role: Accessible.CheckBox
        Accessible.name: "Automatic updates"
        Accessible.checkable: true
        Accessible.checked: page.automaticOn
        Accessible.onPressAction: page.toggleAutomatic()

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                    || event.key === Qt.Key_Space) {
                if (!event.isAutoRepeat)
                    page.toggleAutomatic()
                event.accepted = true
            }
        }

        MouseArea {
            id: automaticArea

            anchors.fill: parent
            hoverEnabled: true
            onClicked: page.toggleAutomatic()
        }
        Column {
            x: 18
            anchors.verticalCenter: parent.verticalCenter
            width: automaticSettings.x - x - 8

            Text {
                width: parent.width
                elide: Text.ElideRight
                text: "Automatic updates"
                color: Theme.text
                font.pixelSize: 18
            }
            Text {
                objectName: "automaticStatus"
                width: parent.width
                elide: Text.ElideRight
                text: page.automaticCount + " of 3 automatic"
                color: Theme.muted
                font.pixelSize: 14
            }
        }
        LinkButton {
            id: automaticSettings

            objectName: "automaticSettings"
            anchors.right: automaticSwitch.left
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            text: "Settings"
            onClicked: page.automaticAsked()
        }
        OnOff {
            id: automaticSwitch

            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            on: page.automaticOn
        }
    }
    Text {
        objectName: "automaticRowProblem"
        width: parent.width
        wrapMode: Text.Wrap
        visible: page.automaticProblem !== ""
        textFormat: Text.PlainText
        text: page.automaticProblem
        color: Theme.danger
        font.pixelSize: 15
    }
}
