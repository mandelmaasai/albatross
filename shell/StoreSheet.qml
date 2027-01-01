import QtQuick
import "collectors.js" as Collectors

// The window about one of the app stores in Settings, Apps (StoreBoxes.qml): what
// it is and what the company behind it keeps, and Set up, or Turn off when it is
// on (for Cloud games that also signs out). Steam is installed, so it goes one step further: Next tells how much room it
// needs, and Install starts it. Removing Steam asks once more.
//
// Google Play is Android, which an owner installs for the whole computer: Next
// tells how much room it needs, and the owner's password comes last, in a step of
// its own. Once it is there, each profile turns it on for itself, and registers
// its Android with Google (RegisterSheet.qml), without which Google Play does not
// work. Turn off hides it for the profile; an owner can also remove it from the
// computer.
Sheet {
    id: sheet

    // "flathub", "debian", "steam", "xcloud" or "android".
    property string store: ""
    // "about", then for Steam "install" or "remove", and for Google Play "install",
    // "password", "off" or "clear" (a profile that is not an owner removes its own).
    property string step: "about"
    // The profile is an owner of the computer, who can install and remove Android.
    property bool owner: false
    // The password step removes Android rather than installs it.
    property bool removingAndroid: false
    readonly property bool steamInstalled: Flathub.installed.some(app => app.id === steamId)
    readonly property bool steamBusy: Flathub.working === steamId
    // Waiting for another app from Flathub to be ready.
    readonly property bool steamQueued: Flathub.queued.some(app => app.id === steamId)
    readonly property string steamId: "com.valvesoftware.Steam"
    readonly property bool androidBusy: Android.working !== ""
    // Less than 4 GB of memory, of which Linux shows a little less than all.
    readonly property bool littleMemory: Machine.memory > 0 && Machine.memory < 3.5 * 1073741824
    // Whether it is set up now.
    readonly property bool on: store === "flathub" ? Prefs.flathub
                             : store === "debian" ? Prefs.debian
                             : store === "steam" ? steamInstalled
                             : store === "xcloud" ? Prefs.xcloud
                             : store === "android" ? Android.ready && Prefs.android : false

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
        androidPassword.text = ""
        closed()
    }

    function go(next) {
        step = next
        if (next === "password") {
            androidPassword.text = ""
            androidPassword.forceActiveFocus()
        } else {
            first.forceActiveFocus()
        }
    }

    // Google Play is turned on or off for this profile, with a notice as for the others.
    function turnAndroid(on) {
        Prefs.android = on
        if (on) {
            Prefs.markNew("store:android")
        } else {
            Prefs.notNew("store:android")
            Android.stop()
        }
        Notices.post({ source: "", title: "Google Play", picture: "images/settings/google-play.svg",
                       text: on ? "Added to Apps." : "Removed from Apps." })
        close()
    }

    // A profile that is not an owner removes its own Android: its apps and Google
    // account. Google Play stays on the computer for the others.
    function clearAndroid() {
        Prefs.android = false
        Prefs.androidRegistered = ""
        Prefs.notNew("store:android")
        Android.clearOwn()
        close()
    }

    function confirmPassword() {
        const password = androidPassword.text
        if (password === "")
            return
        if (removingAndroid)
            Android.remove(password)
        else
            Android.install(password)
        close()
    }

    objectName: "storeSheet"
    panelWidth: 560
    panelHeight: Math.max(240, words.implicitHeight + 64 + 24 + 20 + 56)
    title: {
        if (store === "android") {
            if (step === "install" || (step === "password" && !removingAndroid))
                return "Install Google Play"
            if (step === "password")
                return "Remove Google Play?"
            if (step === "off")
                return "Turn off Google Play?"
            if (step === "clear")
                return "Remove your Google Play?"
            return "Google Play"
        }
        return step === "install" ? "Install Steam"
               : step === "remove" ? "Remove Steam?"
               : ({ flathub: "Flathub", debian: "Debian packages", steam: "Steam",
                    xcloud: "Cloud games" })[store] ?? ""
    }
    onDismissed: step === "about" ? close() : go(step === "password" && !removingAndroid ? "install"
                                                 : step === "password" || step === "clear" ? "off"
                                                 : "about")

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
                if (sheet.store === "android")
                    return sheet.androidWords()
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
        // What went wrong with Android, in this window.
        Text {
            objectName: "androidProblem"
            width: parent.width
            visible: sheet.store === "android" && Android.problem !== "" && !sheet.androidBusy
                     && !Android.lookingUp && sheet.step === "about"
            wrapMode: Text.Wrap
            text: Android.problem
            color: Theme.danger
            font.pixelSize: 15
        }
        Field {
            id: androidPassword

            inputName: "androidPassword"
            width: parent.width
            height: 56
            visible: sheet.store === "android" && sheet.step === "password"
            secret: true
            showable: true
            placeholder: "Your password"
            onAccepted: sheet.confirmPassword()
            KeyNavigation.down: main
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

    // What is said about Google Play at each step.
    function androidWords() {
        if (step === "install")
            return "Downloads about 1.5 GB and takes about 4 GB on the computer. Apps need more. "
                   + "Everyone on this computer has their own apps and Google account in it."
                   + (littleMemory ? "\n\nThis computer has " + Math.round(Machine.memory / 1073741824)
                                     + " GB of memory. Google Play needs 4 GB: with less it is slow, "
                                     + "and signing in to Google can fail." : "")
        if (step === "password")
            return removingAndroid
                   ? "Google Play is removed from this computer, with everyone's apps from it and their data."
                   : "Google Play is installed for everyone on this computer."
        if (step === "off")
            return "Google Play and your apps from it are hidden. They are back when you turn it on again."
                   + (owner ? "\n\nRemove takes Google Play off this computer, with everyone's apps from it "
                              + "and their data."
                            : "\n\nRemove takes away your apps from Google Play, their data and your Google "
                              + "account in it.")
        if (step === "clear")
            return "Your apps from Google Play, their data and your Google account in it are removed. "
                   + "Google Play stays on this computer for the others, and you can set it up again."
        if (Android.working === "install")
            return Android.begun ? "Google Play is downloading"
                                   + (Android.percent >= 0 ? ", " + Android.percent + "% done" : "")
                                   + ". You can go on using the computer."
                                 : "Google Play is being installed."
        if (Android.working === "remove")
            return "Google Play is being removed."
        const about = "Android apps and games from Google Play, each in a window of its own. It "
                      + "runs only while one of its apps is open. Needs a Google account, and works "
                      + "best with 4 GB of memory or more. Apps that check that they run on a phone, "
                      + "such as BankID, Swish and most banking apps, do not work."
        if (!Android.ready && !owner)
            return about + "\n\nAn owner of this computer can install it."
        if (on)
            return about + (Prefs.androidRegistered !== ""
                            ? "\n\nGoogle Play is registered with Google."
                            : "\n\nThe first time you open Google Play, it guides you through "
                              + "registering it with Google.")
        return about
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
                  : sheet.store === "android" ? (sheet.on || sheet.androidBusy || !main.visible ? "Close" : "Cancel")
                  : !sheet.on && !sheet.steamBusy && !sheet.steamQueued ? "Cancel" : "Close"
            KeyNavigation.right: second.visible ? second : main.visible ? main : null
            KeyNavigation.up: androidPassword.visible ? androidPassword : null
            onClicked: sheet.step === "about" ? sheet.close() : sheet.dismissed()
        }
        // Only for Google Play: Turn off, or Remove.
        BarButton {
            id: second

            objectName: "storeSecond"
            visible: sheet.store === "android" && !sheet.androidBusy
                     && ((sheet.step === "about" && sheet.on) || sheet.step === "off")
            text: sheet.step === "about" ? "Turn off" : "Remove"
            danger: true
            KeyNavigation.left: first
            KeyNavigation.right: main.visible ? main : null
            onClicked: {
                if (sheet.step === "about") {
                    sheet.go("off")
                } else if (sheet.owner) {
                    sheet.removingAndroid = true
                    sheet.go("password")
                } else {
                    sheet.go("clear")
                }
            }
        }
        BarButton {
            id: main

            objectName: "storeMain"
            visible: sheet.store === "android"
                     ? !sheet.androidBusy && (sheet.step !== "about" || (Android.ready ? !sheet.on : sheet.owner))
                     : !(sheet.store === "steam" && (sheet.steamBusy || sheet.steamQueued))
            text: {
                if (sheet.store === "android") {
                    if (sheet.step === "install")
                        return "Next"
                    if (sheet.step === "password")
                        return sheet.removingAndroid ? "Remove" : "Install"
                    if (sheet.step === "off")
                        return "Turn off"
                    if (sheet.step === "clear")
                        return "Remove"
                    return !Android.ready ? "Next" : "Set up"
                }
                return sheet.step === "install" ? "Install"
                       : sheet.step === "remove" ? "Remove"
                       : sheet.store === "steam" ? (sheet.on ? "Remove" : "Next")
                       : sheet.on ? "Turn off" : "Set up"
            }
            primary: sheet.store === "android"
                     ? sheet.step !== "off" && sheet.step !== "clear"
                       && !(sheet.step === "password" && sheet.removingAndroid)
                     : !sheet.on || sheet.step === "install"
            danger: sheet.store === "android"
                    ? sheet.step === "off" || sheet.step === "clear"
                      || (sheet.step === "password" && sheet.removingAndroid)
                    : sheet.on && sheet.step !== "install"
            KeyNavigation.left: second.visible ? second : first
            KeyNavigation.up: androidPassword.visible ? androidPassword : null
            onClicked: {
                if (sheet.store === "android") {
                    if (sheet.step === "install") {
                        sheet.removingAndroid = false
                        sheet.go("password")
                    } else if (sheet.step === "password") {
                        sheet.confirmPassword()
                    } else if (sheet.step === "off") {
                        sheet.turnAndroid(false)
                    } else if (sheet.step === "clear") {
                        sheet.clearAndroid()
                    } else if (!Android.ready) {
                        sheet.go("install")
                    } else {
                        sheet.turnAndroid(true)
                    }
                } else if (sheet.step === "install" || sheet.step === "remove") {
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
