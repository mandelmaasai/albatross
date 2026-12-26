import QtQuick
import "collectors.js" as Collectors

// The window about one of the app stores in Settings, Apps (StoreBoxes.qml): what
// it is and what the company behind it keeps, and Set up, or Turn off when it is
// on (for Cloud games that also signs out). Steam is installed, so it goes one step further: Next tells how much room it
// needs, and Install starts it. Removing Steam asks once more.
Sheet {
    id: sheet

    // "flathub", "debian", "steam" or "xcloud".
    property string store: ""
    // "about", then for Steam "install" or "remove".
    property string step: "about"
    readonly property bool steamInstalled: Flathub.installed.some(app => app.id === steamId)
    readonly property bool steamBusy: Flathub.working === steamId
    // Waiting for another app from Flathub to be ready.
    readonly property bool steamQueued: Flathub.queued.some(app => app.id === steamId)
    readonly property string steamId: "com.valvesoftware.Steam"
    // Whether it is set up now.
    readonly property bool on: store === "flathub" ? Prefs.flathub
                             : store === "debian" ? Prefs.debian
                             : store === "steam" ? steamInstalled
                             : store === "xcloud" ? Prefs.xcloud : false

    // Steam is to be installed (or removed): Flathub does it.
    signal steamAsked(bool removing)
    // Cloud games was turned off: its sign-in is to be taken away too.
    signal cloudGamesOff()
    // The window was closed, however that happened.
    signal closed()

    function begin(which) {
        store = which
        step = "about"
        visible = true
        first.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    function go(next) {
        step = next
        first.forceActiveFocus()
    }

    objectName: "storeSheet"
    panelWidth: 560
    panelHeight: Math.max(240, words.implicitHeight + 64 + 24 + 20 + 56)
    title: step === "install" ? "Install Steam"
           : step === "remove" ? "Remove Steam?"
           : ({ flathub: "Flathub", debian: "Debian packages", steam: "Steam",
                xcloud: "Cloud games" })[store] ?? ""
    onDismissed: step === "about" ? close() : go("about")

    // Who is behind each store, and what they collect, said before it is set up.
    readonly property var collector: Collectors.stores[store] ?? null

    Column {
        id: words

        width: parent.width
        spacing: 12

        Text {
            id: explanation

            objectName: "storeExplanation"
            width: parent.width
            wrapMode: Text.Wrap
            color: Theme.label
            font.pixelSize: 16
            text: {
                if (sheet.step === "install")
                    return "Downloads about 1 GB and takes about 3 GB on the computer. Games need "
                           + "more, often many GB. The first start takes a few minutes."
                if (sheet.step === "remove")
                    return "Games you have downloaded stay on the computer, and are back if you "
                           + "install Steam again."
                if (sheet.store === "flathub")
                    return "Thousands of free apps from other makers. They only reach your files in "
                           + "Files and folders. No account needed."
                if (sheet.store === "debian")
                    return "The apps of Debian, which Albatross is built on. Smaller than Flathub's "
                           + "but older, and not shut in: they reach all your files and are there "
                           + "for everyone on this computer. Installing needs your password. No "
                           + "account needed."
                if (sheet.store === "steam") {
                    if (sheet.steamQueued)
                        return "Steam is queued. It downloads when the app before it is ready."
                    if (sheet.steamBusy)
                        return sheet.steamInstalled ? "Steam is being removed."
                               : "Steam is downloading"
                                 + (Flathub.percent >= 0 ? ", " + Flathub.percent + "% done" : "")
                                 + ". You can go on using the computer."
                    return "A shop for games from Valve. Many Windows games work, but not all. Best "
                           + "with 4 GB of memory or more. Needs a Steam account."
                }
                if (sheet.store === "xcloud")
                    return "A shortcut to Xbox Cloud Gaming. Play hundreds of games from Microsoft Xbox "
                           + "Cloud Gaming, right in your web browser. Cloud Gaming is just a prepared "
                           + "shortcut to reach the Xbox Cloud Gaming in the fastest way.\n\n"
                           + "This is an external web service provided by Microsoft. An active Xbox "
                           + "account and a supported subscription may be required to access certain "
                           + "games and features. Albatross is not affiliated with, endorsed by, or "
                           + "sponsored by Microsoft Corporation."
                return ""
            }
        }
        // What the company behind it collects, on the first step only.
        Column {
            objectName: "storePrivacy"
            width: parent.width
            spacing: 4
            visible: sheet.step === "about" && sheet.collector !== null

            Text {
                text: "Privacy"
                color: Theme.text
                font.pixelSize: 17
                font.bold: true
                bottomPadding: 2
            }
            Text {
                objectName: "storeCollector"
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

    // Right to left: the main button last, Cancel or Close first.
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: first

            objectName: "storeCancel"
            text: sheet.step !== "about" ? "Back"
                  : !sheet.on && !sheet.steamBusy && !sheet.steamQueued ? "Cancel" : "Close"
            KeyNavigation.right: main.visible ? main : null
            onClicked: sheet.step === "about" ? sheet.close() : sheet.go("about")
        }
        BarButton {
            id: main

            objectName: "storeMain"
            visible: !(sheet.store === "steam" && (sheet.steamBusy || sheet.steamQueued))
            text: sheet.step === "install" ? "Install"
                  : sheet.step === "remove" ? "Remove"
                  : sheet.store === "steam" ? (sheet.on ? "Remove" : "Next")
                  : sheet.on ? "Turn off" : "Set up"
            primary: !sheet.on || sheet.step === "install"
            danger: sheet.on && sheet.step !== "install"
            KeyNavigation.left: first
            onClicked: {
                if (sheet.step === "install" || sheet.step === "remove") {
                    const removing = sheet.step === "remove"
                    sheet.close()
                    sheet.steamAsked(removing)
                } else if (sheet.store === "steam") {
                    sheet.go(sheet.on ? "remove" : "install")
                } else {
                    const on = !sheet.on
                    if (sheet.store === "flathub")
                        Prefs.flathub = on
                    else if (sheet.store === "debian")
                        Prefs.debian = on
                    else
                        Prefs.xcloud = on
                    if (on)
                        Prefs.markNew("store:" + sheet.store)
                    else
                        Prefs.notNew("store:" + sheet.store)
                    Notices.post({ source: "", title: sheet.title,
                                   picture: ({ flathub: "images/services/flathub.svg",
                                               debian: "images/services/debian.svg",
                                               xcloud: "images/apps/cloud-gaming.svg" })[sheet.store],
                                   text: on ? "Added to Apps." : "Removed from Apps." })
                    sheet.close()
                    if (sheet.store === "xcloud" && !on)
                        sheet.cloudGamesOff()
                }
            }
        }
    }
}
