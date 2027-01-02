import QtQuick
import "assistants.js" as AssistantList
import "collectors.js" as Collectors

// The AI assistants Claude and ChatGPT, from the AI button on the home screen and
// from Settings, AI assistants (docs/decisions.md, 2027-01-02). First the two as
// boxes; a box leads on to what comes with it: its app, which has to be installed,
// and Ask in Albatross, which can be turned on or off, with a small picture of how
// Ask works and what the company collects. Install asks for an owner's password in
// a step of its own, last. An app that is already there, however it got there, is
// not installed again: only Ask is chosen.
Sheet {
    id: sheet

    // "choose", "setup", "password" or "remove".
    property string step: "choose"
    // "claude" or "chatgpt", once one is chosen.
    property string key: ""
    // The profile is an owner of the computer, who can install and remove the apps.
    property bool owner: false
    // Ask, as it is chosen in this window; saved with Install or Done.
    property bool ask: true
    readonly property var chosen: AssistantList.find(key)
    readonly property bool there: chosen !== null && Packages.installed.some(app => app.id === chosen.package)
    readonly property bool busy: Assistants.working !== ""
    readonly property var collector: Collectors.assistants[key] ?? null

    // The window was closed, however that happened.
    signal closed()

    // From the home screen, at the two boxes; from Settings, straight at one.
    function begin(which) {
        visible = true
        if (which) {
            choose(which)
        } else {
            key = ""
            step = "choose"
            Qt.callLater(() => boxes.focusBox("claude"))
        }
    }

    function choose(which) {
        key = which
        const one = AssistantList.find(which)
        // Ask is on to begin with, or as it was left.
        ask = !there || Prefs[one.ask]
        go("setup")
    }

    function close() {
        visible = false
        password.text = ""
        closed()
    }

    function go(next) {
        step = next
        if (next === "password" || next === "remove") {
            password.text = ""
            password.forceActiveFocus()
        } else if (next === "choose") {
            Qt.callLater(() => boxes.focusBox(key))
        } else {
            Qt.callLater(() => (askBox.enabled ? askBox : first).forceActiveFocus())
        }
    }

    function saveAsk() {
        Prefs[chosen.ask] = ask
    }

    // Done, with the app there: only Ask is saved.
    function done() {
        const was = Prefs[chosen.ask]
        saveAsk()
        if (was !== ask)
            Notices.post({ source: "", title: chosen.name, picture: chosen.picture,
                           text: ask ? "Ask " + chosen.name + " is on, in Search and in Inks."
                                     : "Ask " + chosen.name + " is off." })
        close()
    }

    function confirm() {
        if (password.text === "")
            return
        if (step === "password") {
            saveAsk()
            Assistants.install(key, password.text)
        } else {
            Prefs[chosen.ask] = false
            Assistants.remove(key, password.text)
        }
        close()
    }

    objectName: "assistantSheet"
    panelWidth: 620
    panelHeight: Math.max(240, words.implicitHeight + 64 + 24 + 20 + 56)
    title: step === "choose" ? "AI assistants"
           : step === "password" ? "Install " + (chosen?.name ?? "")
           : step === "remove" ? "Remove " + (chosen?.name ?? "") + "?"
           : (chosen?.name ?? "")
    onDismissed: step === "choose" ? close()
                 : step === "setup" ? go("choose")
                 : go("setup")

    Column {
        id: words

        width: parent.width
        spacing: 14

        Text {
            objectName: "assistantExplanation"
            width: parent.width
            wrapMode: Text.Wrap
            color: Theme.label
            font.pixelSize: 16
            text: {
                if (sheet.step === "choose")
                    return "AI assistants answer questions and help you write, think and plan. Each "
                           + "has an app of its own, and with Ask you can hand it a question from Search, "
                           + "or text you have chosen in Inks."
                if (sheet.step === "password")
                    return sheet.chosen.name + " is installed for everyone on this computer. It takes about "
                           + (sheet.key === "chatgpt" ? "1.6 GB" : "700 MB") + " on the computer."
                if (sheet.step === "remove")
                    return sheet.chosen.name + " is removed from this computer, for everyone on it. "
                           + "Your chats stay in your " + sheet.chosen.name + " account."
                if (Assistants.working === sheet.key)
                    return Assistants.removing ? sheet.chosen.name + " is being removed."
                           : sheet.chosen.name + " is being installed"
                             + (Assistants.percent >= 0 ? ", " + Assistants.percent + "% done" : "")
                             + ". You can go on using the computer."
                return sheet.chosen?.about ?? ""
            }
        }
        // The two, on the first step.
        AssistantBoxes {
            id: boxes

            objectName: "assistantBoxes"
            width: parent.width
            visible: sheet.step === "choose"
            down: first
            onChosen: key => sheet.choose(key)
        }
        // What went wrong the last time.
        Text {
            objectName: "assistantProblem"
            width: parent.width
            visible: sheet.step === "setup" && Assistants.problem !== "" && !sheet.busy
            wrapMode: Text.Wrap
            text: Assistants.problem
            color: Theme.danger
            font.pixelSize: 15
        }
        // The app, which Ask needs: not a choice, so it cannot be unticked.
        CheckBox {
            id: installBox

            objectName: "assistantInstall"
            width: parent.width
            visible: sheet.step === "setup"
            checked: true
            text: sheet.there ? "The app is installed" : "Install the app"
            about: sheet.there ? "On the home screen, with your other apps."
                   : "On the home screen, with your other apps. Needed for Ask."
            activeFocusOnTab: false
            KeyNavigation.down: askBox
        }
        // Ask, with a small picture of how it works.
        Row {
            width: parent.width
            visible: sheet.step === "setup"
            spacing: 16

            CheckBox {
                id: askBox

                objectName: "assistantAsk"
                width: parent.width - askShow.width - parent.spacing
                anchors.verticalCenter: parent.verticalCenter
                // Chosen with the installation, or once the app is there.
                enabled: sheet.there || sheet.owner
                checked: sheet.ask
                text: "Ask " + (sheet.chosen?.name ?? "") + " in Albatross"
                about: "From Search, or with text chosen in Inks: " + (sheet.chosen?.name ?? "")
                       + " opens with your question written in. Nothing is sent until you send it there."
                KeyNavigation.up: installBox
                KeyNavigation.down: first
                onToggled: sheet.ask = !sheet.ask
            }
            GuideShow {
                id: askShow

                kind: "ask"
                assistant: sheet.chosen?.name ?? "Claude"
                pictures: [sheet.chosen?.picture ?? ""]
                moving: sheet.visible && sheet.step === "setup"
            }
        }
        // For someone who is not an owner, where the app is not there.
        Text {
            objectName: "assistantOwner"
            width: parent.width
            visible: sheet.step === "setup" && !sheet.there && !sheet.owner && !sheet.busy
            wrapMode: Text.Wrap
            text: "An owner of this computer can install " + (sheet.chosen?.name ?? "") + "."
            color: Theme.label
            font.pixelSize: 16
        }
        Field {
            id: password

            inputName: "assistantPassword"
            width: parent.width
            height: 56
            visible: sheet.step === "password" || sheet.step === "remove"
            secret: true
            showable: true
            placeholder: "Your password"
            onAccepted: sheet.confirm()
            KeyNavigation.down: main
        }
        // What the company collects, before anything is set up.
        Column {
            objectName: "assistantPrivacy"
            width: parent.width
            spacing: 4
            visible: sheet.step === "setup" && sheet.collector !== null

            Text {
                text: "Privacy"
                color: Theme.text
                font.pixelSize: 17
                font.bold: true
                bottomPadding: 2
            }
            Text {
                objectName: "assistantCollector"
                width: parent.width
                wrapMode: Text.Wrap
                text: (sheet.collector?.who ?? "") + " collects the following:"
                color: Theme.label
                font.pixelSize: 16
            }
            Repeater {
                model: sheet.collector?.what ?? []

                delegate: Text {
                    required property string modelData

                    width: parent.width
                    leftPadding: 8
                    wrapMode: Text.Wrap
                    text: "•  " + modelData
                    color: Theme.label
                    font.pixelSize: 16
                }
            }
        }
    }

    // Right to left: the main button last, Back or Close first.
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: first

            objectName: "assistantBack"
            text: sheet.step === "choose" ? "Close" : "Back"
            KeyNavigation.right: second.visible ? second : main.visible ? main : null
            KeyNavigation.up: sheet.step === "setup" ? askBox : password.visible ? password : null
            onClicked: sheet.step === "choose" ? sheet.close() : sheet.dismissed()
        }
        // Remove, for an owner, where the app is there.
        BarButton {
            id: second

            objectName: "assistantRemove"
            visible: sheet.step === "setup" && sheet.there && sheet.owner && !sheet.busy
            text: "Remove"
            danger: true
            KeyNavigation.left: first
            KeyNavigation.right: main.visible ? main : null
            KeyNavigation.up: askBox
            onClicked: sheet.go("remove")
        }
        BarButton {
            id: main

            objectName: "assistantMain"
            visible: sheet.step === "password" || sheet.step === "remove"
                     || (sheet.step === "setup" && !sheet.busy && (sheet.there || sheet.owner))
            text: sheet.step === "password" ? "Install"
                  : sheet.step === "remove" ? "Remove"
                  : sheet.there ? "Done" : "Next"
            primary: sheet.step !== "remove"
            danger: sheet.step === "remove"
            KeyNavigation.left: second.visible ? second : first
            KeyNavigation.up: sheet.step === "setup" ? askBox : password.visible ? password : null
            onClicked: {
                if (sheet.step === "setup")
                    sheet.there ? sheet.done() : sheet.go("password")
                else
                    sheet.confirm()
            }
        }
    }
}
