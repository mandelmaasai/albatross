import QtQuick
import QtQuick.Window
import "apps.js" as Apps
import "assistants.js" as AssistantList
import "chats.js" as Chats
import "news.js" as News
import "topics.js" as Topics

Window {
    id: window

    width: 1280
    height: 720
    minimumWidth: 640
    minimumHeight: 360
    visible: true
    title: "Albatross"
    color: Theme.lichen

    function readJson(text, fallback) {
        try {
            const found = JSON.parse(text)
            return found && typeof found === "object" ? found : fallback
        } catch (error) {
            return fallback
        }
    }

    // Every app there is: Albatross's own, and each app that has been installed
    // from Flathub or Debian, which stay also when those are turned off. Only an
    // owner has the terminal, and a restricted profile only Albatross's own apps.
    readonly property var allApps: {
        const role = account.role
        const restricted = role === "restricted"
        // Apps is there when it has something to show: a store that is turned on,
        // Steam, or Cloud games.
        const own = Apps.list.filter(app => app.view !== "apps" || window.storesOn)
                             .filter(app => app.view !== "terminal" || role === "owner")
                             .filter(app => app.view !== "apps" || !restricted)
        const taken = own.map(app => app.name)
        const chosen = readJson(Prefs.appIcons, {})
        // Only an app that has no picture of its own has one that is chosen.
        const dressed = (app, key) => {
            const picked = chosen[key]
            return app.picture || !picked ? app
                : Object.assign({ key: key }, app, { glyph: picked.glyph, tint: picked.tint })
        }
        // Two apps cannot go by the same name, which is how groups know them.
        const named = (name, source) => {
            const free = taken.includes(name) ? name + " (" + source + ")" : name
            taken.push(free)
            return free
        }
        const installed = (restricted ? [] : Flathub.installed).map(app => dressed({
            name: named(app.name, "Flathub"),
            icon: "software.svg", picture: RoundIcons.of(app.icon), flatpak: app.id,
            job: "flatpak:" + app.id }, "flatpak:" + app.id))
        // An app from Debian can be started only if it has a window to open. One
        // for the command line is opened in Albatross's terminal.
        const debian = []
        for (const app of restricted ? [] : Packages.installed) {
            // A package that brought several apps has each of them in the ring.
            const several = (app.parts?.length ?? 0) > 1
            for (const one of several ? app.parts : [app]) {
                if (!one.desktop || (one.command && role !== "owner"))
                    continue
                // Its window usually goes by the name of its .desktop file.
                const windowId = one.desktop.split("/").pop().replace(/\.desktop$/, "")
                debian.push(dressed(Object.assign({
                    name: named(one.name, app.origin || "Debian"), package: app.id,
                    icon: "software.svg", picture: RoundIcons.of(one.icon), job: "debian:" + app.id },
                    one.command ? { view: "terminal", command: one.command }
                                : { debian: app.id, windowId: windowId,
                                    part: several ? one.desktop : "" }),
                    "debian:" + app.id + (several ? "/" + windowId : "")))
            }
        }
        // The profile's Android apps, once Android is set up and turned on. Google
        // Play is among them, and shown under Apps.
        const android = (restricted || !window.androidOn ? [] : Android.apps).map(app => dressed({
            name: named(app.name, "Android"), icon: "software.svg", picture: RoundIcons.of(app.icon),
            android: app.id, windowId: "waydroid." + app.id, job: "android:" + app.id },
            "android:" + app.id))
        return own.concat(installed, debian, android)
    }

    // The apps that Diggy can hand a file to: the browser, and those installed
    // from Flathub or Debian that have a window of their own.
    readonly property var openers: {
        const installed = allApps.filter(app => app.flatpak || app.debian).map(app => ({
            key: app.flatpak ? "flatpak:" + app.flatpak
                             : "debian:" + app.debian + (app.part ? "/" + app.windowId : ""),
            name: app.name, picture: app.picture || "images/apps/software.svg",
            flatpak: app.flatpak ?? "", debian: app.debian ?? "", part: app.part ?? "" }))
        return Packages.hasBrowser()
                ? [{ key: "web", name: "Web", picture: "images/apps/firefox.png",
                     flatpak: "", debian: "" }].concat(installed)
                : installed
    }

    // Steam is under Apps, not in the ring by itself, and so is Google Play.
    readonly property string steamId: "com.valvesoftware.Steam"
    readonly property string playId: "com.android.vending"
    // Android is set up on the computer, and the profile has turned it on.
    readonly property bool androidOn: Prefs.android && Android.ready && Android.runs
    readonly property bool storesOn: Prefs.flathub || Prefs.debian || Prefs.xcloud || androidOn
                                     || Flathub.installed.some(app => app.id === steamId)

    // The small icons around Apps: the stores that are on, Steam if it is there,
    // and Cloud games.
    readonly property var stores: {
        const list = []
        if (Prefs.flathub)
            list.push({ name: "Flathub", view: "apps", store: "flathub", newKey: "store:flathub",
                        picture: "images/services/flathub.svg" })
        if (Prefs.debian)
            list.push({ name: "Debian packages", view: "apps", store: "debian", newKey: "store:debian",
                        picture: "images/services/debian.svg" })
        const steam = allApps.find(app => app.flatpak === steamId)
        if (steam)
            list.push(steam)
        if (Prefs.xcloud)
            list.push({ name: "Cloud games", cloudGames: true, newKey: "store:xcloud",
                        picture: "images/apps/cloud-gaming.svg" })
        if (androidOn)
            list.push({ name: "Google Play", android: playId, windowId: "waydroid." + playId,
                        icon: "software.svg", job: "android:" + playId, newKey: "store:android",
                        picture: "images/settings/google-play.svg" })
        return list
    }

    // The names of what has been added and not opened yet, which says "new" on
    // the home screen: downloaded apps and app stores.
    readonly property var newApps: {
        const keys = Prefs.newApps !== "[]" ? Prefs.newKeys() : []
        return allApps.filter(app => app.job && keys.includes(app.job))
                .concat(stores.filter(store => store.newKey && keys.includes(store.newKey)))
                .map(app => app.name)
    }

    // The groups that are shown. One that has lost apps and has fewer than two
    // left is gone, and what is left of it is by itself.
    readonly property var groups: readJson(Prefs.groups, [])
    readonly property var shownGroups: groups.filter(group => group.members
            .filter(name => allApps.some(app => app.name === name)).length >= 2)

    // The apps in the ring now: those that are not in a group, and the groups
    // where their first app was.
    readonly property var apps: {
        const inGroup = name => shownGroups.find(group => group.members.includes(name))
        const done = []
        const result = []
        for (const app of allApps) {
            if (app.flatpak === steamId || app.android === playId)
                continue
            const group = inGroup(app.name)
            if (app.view === "apps") {
                result.push(Object.assign({}, app, { stores: stores }))
            } else if (!group) {
                result.push(app)
            } else if (!done.includes(group.name)) {
                done.push(group.name)
                result.push({ name: group.name, group: true, glyph: group.glyph, tint: group.tint,
                              members: group.members.map(name => allApps.find(a => a.name === name))
                                                   .filter(app => app !== undefined) })
            }
        }
        // And those that are on their way, or could not be added.
        return result.concat(Jobs.placeholders)
    }

    // Which app a window of another program, or what is playing, belongs to, by
    // what it calls itself (in small letters). Empty if to none.
    function appCalled(id) {
        if (id.startsWith("firefox"))
            return "Web"
        if (id === CloudGames.appId)
            return "Cloud games"
        const found = appOfWindow(id)
        return found ? found.name : ""
    }

    // The app that a window of another program belongs to, by what the window
    // calls itself (in small letters). Some programs call it by a part of their
    // id, as Steam does, or by their name, as draw.io does.
    function appOfWindow(id) {
        if (id === "")
            return undefined
        const plain = text => text.toLowerCase().replace(/[^a-z0-9]/g, "")
        return allApps.find(app => [app.flatpak, app.debian, app.windowId,
                                    app.command && app.command.split(" ")[0]]
                .some(own => own && own.toLowerCase() === id))
            ?? allApps.find(app => (app.flatpak || app.debian)
                && ((app.flatpak && app.flatpak.toLowerCase().split(".").slice(1)
                                       .filter(part => part !== "desktop").includes(id))
                    || plain(app.name) === plain(id)))
    }

    // The apps that are open. A document of Inks or Cells counts as its app.
    readonly property var openApps: sessions.map(session => session.name)
            .concat(OtherWindows.list.map(found => appCalled(found.appId.toLowerCase())))
    // Those in the list of open apps, the ones asleep too, which have a turning
    // ring on the home screen: the same as the list. Only the open ones can play
    // sound.
    readonly property var listedApps: openApps.concat(
            sleepingEntries(sessions.length + OtherWindows.list.length).map(entry => entry.appName))
    // The ones that are playing sound, which send out notes there.
    readonly property var playingApps: Sound.playing.map(appCalled)
    // The home screen is what is seen.
    readonly property bool homeSeen: openedApp === "" && !OtherWindows.inFront
                                     && visibility !== Window.Minimized

    // The program in front is playing sound: the strip over it then has buttons
    // for the volume.
    readonly property bool frontPlays: {
        const front = OtherWindows.inFront ? OtherWindows.list.find(found => found.front) : undefined
        if (!front)
            return false
        const id = front.appId.toLowerCase()
        const name = appCalled(id)
        return Sound.playing.some(playing => playing === id
                                             || (name !== "" && appCalled(playing) === name))
    }

    Binding {
        target: Sound
        property: "listening"
        value: OtherWindows.inFront
               || (window.homeSeen && window.openApps.some(name => name !== ""))
    }

    // Another program may have changed the volume.
    onHomeSeenChanged: {
        if (homeSeen)
            Sound.look()
    }

    // The name of the opened app. Empty means the home screen is shown.
    property string openedApp: ""
    property string openedView: ""
    property string openedUrl: ""
    property string openedTopic: ""
    // The store opened from the small icons around Apps: flathub or debian.
    property string openedStore: ""
    // The block of the topic to show, when it was searched for by its title.
    property string openedBlock: ""
    // What the terminal runs instead of a shell, when something was opened in it.
    property string openedCommand: ""
    // The document chosen on the home screen, or empty for a new one.
    property string openedDocument: ""
    // Set when a new document was asked for, also if another one is open.
    property bool openedNew: false
    // The file or folder chosen in On Deck.
    property string openedPath: ""
    // Set when something was opened from On Deck, which is then where going
    // back leads.
    property bool backToDeck: false
    property alias currentIndex: ring.currentIndex
    property alias browser: browserLoader.item

    // Albatross keeps the apps that were used last open, so that one can go from
    // one to another. At most this many are open together, counting the windows
    // of other programs. When a new one is opened, the one that has been left
    // alone the longest is closed, as it is when its albatross is held.
    readonly property int mostOpen: 3
    // The list of open apps shows more than are open, as a phone does: one that
    // was closed because others were used since is asleep there, and is opened
    // again when it is chosen. At most this many apps, open and asleep together.
    readonly property int mostShown: 6
    // The apps that are asleep, the one used last first. Each has key ("own:" and
    // the group, or "app:" and what the window belongs to), name, picture, thumb,
    // used, and app: what open() is given to wake it.
    property var asleep: []
    // What is shown inside Albatross. The rest opens in a window of its own.
    readonly property var viewsInside: ["web", "mail", "chat", "ondeck", "files", "inks",
                                        "cells", "terminal", "apps", "settings", "wifi"]
    // The apps of Albatross's own that are open, the one used last first. Each has
    // group (the app: Diggy, Inks and Cells are one), and what it was opened with.
    property var sessions: []
    // The group of the one on screen. Empty: the home screen, or a window of
    // another program, which is above Albatross.
    property string shownKey: ""
    // Windows that have been asked to close, because too many are open or with
    // Close in the list of open apps.
    property var asked: []

    // Started with Qt's "qml" tool, the C++ part is missing: no Diggy or Inks.
    readonly property bool withoutProgram: Qt.application.name === "Qml Runtime"

    // Only the prototype on Mac shows web pages itself. What one signs in to on
    // them is kept by macOS under the program's name, so they are shown only
    // when this profile has a name of its own (see Profiles::programFor).
    property bool embeddedBrowser: Qt.platform.os === "osx"
                                   && account.ownWebData

    Profiles {
        id: account

        objectName: "account"
    }

    Power {
        id: machine
        objectName: "power"
        // Installed, the screen is locked before the computer goes to sleep, as
        // when the lid is closed.
        watchesSleep: account.system && account.currentId !== ""
        onSleeping: {
            window.lock()
            sleepWhenLocked.restart()
        }
    }

    // Nobody has used the computer for a while: the screen goes dark, and it is
    // locked, so that waking it asks for the password (Settings, Devices).
    ScreenSleep {
        id: screenSleep

        objectName: "screenSleep"
        minutes: Prefs.screenSleep
        onIdle: window.lock()
    }

    // Android stops a minute after its last app has closed, so that it takes no
    // memory while no Android app is used. Not while its number is being read.
    Timer {
        objectName: "androidRest"
        interval: 60000
        running: Android.active && !Android.lookingUp
                 && !OtherWindows.list.some(found => found.appId.toLowerCase().startsWith("waydroid"))
        onTriggered: Android.stop()
    }

    // Android has another number than the one registered, as after it was installed
    // again: Google Play asks to be registered anew.
    Connections {
        target: Android

        function onDeviceIdChanged() {
            if (Android.deviceId !== "" && Prefs.androidRegistered !== ""
                    && Android.deviceId !== Prefs.androidRegistered)
                Prefs.androidRegistered = ""
        }
    }

    // A moment for the lock to be drawn, so that it is what is seen on waking.
    Timer {
        id: sleepWhenLocked

        interval: 500
        onTriggered: machine.readyToSleep()
    }

    function open(app) {
        putSearchAway()
        // One that is not there yet: there is nothing to open. By the bird it is
        // written how far it has come.
        if (app.pending) {
            const failed = Jobs.failedJob(app.job)
            if (failed)
                failedSheet.begin(failed)
            return
        }
        // Opened once: it is no longer new.
        if (app.job)
            Prefs.notNew(app.job)
        if (app.newKey)
            Prefs.notNew(app.newKey)
        // Apps from the search, not from its small icons: the first store, or
        // where the stores are turned on.
        if (app.view === "apps" && !app.store) {
            const first = stores.find(entry => entry.store)
            if (first)
                open(first)
            else
                open({ name: "Settings", view: "settings", topic: "Apps" })
            return
        }
        if (app.cloudGames) {
            openCloudGames()
            return
        }
        // Another program's window, which has the strip above it. One that is open
        // already comes in front: started again, it would take as long as the first
        // time before handing over to the window it has.
        if (app.flatpak || app.debian) {
            const same = found => {
                const its = appOfWindow(found.appId.toLowerCase())
                return its !== undefined && its.name === app.name
                        && (its.flatpak ?? "") === (app.flatpak ?? "") && (its.debian ?? "") === (app.debian ?? "")
            }
            const shown = OtherWindows.list.find(same)
            if (shown && OtherWindows.activateApp(shown.appId))
                return
        }
        if (app.flatpak) {
            Flathub.open(app.flatpak)
            return
        }
        if (app.debian) {
            Packages.open(app.debian, app.part)
            return
        }
        if (app.android) {
            // Google Play cannot sign in before the profile's Android is registered.
            if (app.android === playId && Prefs.androidRegistered === "") {
                registerSheet.active = true
                return
            }
            Android.open(app.android)
            return
        }
        const view = app.view ?? ""
        const inside = viewsInside.includes(view) && (view !== "web" || embeddedBrowser)
        const group = inside ? groupFor(app, view) : ""
        const again = inside && hasView(group)
        openedApp = app.name
        openedUrl = app.url ?? ""
        openedTopic = app.topic ?? ""
        openedStore = app.store ?? ""
        openedBlock = app.block ?? ""
        openedCommand = app.command ?? ""
        openedDocument = app.document ?? ""
        // "New" among the small icons gives an empty document; only the app, none.
        openedNew = app.document === ""
        openedPath = app.path ?? ""
        ring.closeFan()
        openedView = view
        if (!inside) {
            shownKey = ""
            if (openedUrl !== "" && !embeddedBrowser) {
                if (view === "web")
                    lookForFirefox()
                // Web in the ring: Firefox as it was left, with its tabs, and no new
                // one. A page found in the search, or signing in, is a tab of its own.
                if (openedUrl === Apps.webHome
                        && (OtherWindows.activateBrowser() || Packages.startBrowser()))
                    return
                Qt.openUrlExternally(openedUrl)
                // The browser may be open already, with the page in a new tab.
                browserTimer.restart()
            }
            return
        }
        // Set last: this creates the view, which needs all of the above.
        shownKey = group
        const filesBefore = filesJustOpened
        filesJustOpened = group === "files" && !again
        // Diggy may be there already for a document, and is then told at once.
        const loaded = group === "files" && filesLoader.item !== null
        keep(app, view, group)
        if (isDocument(group))
            syncDocuments()
        if (again || loaded)
            arrive(group)
        filesJustOpened = filesBefore
        trim()
        // In a window of its own: that window comes in front, made just now or there already.
        if (appsApart)
            raiseApart(group)
    }

    // Cloud games: Microsoft's page in a Firefox of its own (src/cloudgames.h),
    // brought to the front if it is open already.
    function openCloudGames() {
        const picture = "images/apps/cloud-gaming.svg"
        if (!CloudGames.available) {
            Notices.post({ source: "", picture: picture, title: "Cloud games",
                           text: "Cloud games needs Firefox, which is not on this computer." })
            return
        }
        if (OtherWindows.activateApp(CloudGames.appId))
            return
        const how = CloudGames.start()
        if (how === "")
            Notices.post({ source: "", picture: picture, title: "Cloud games",
                           text: "Cloud games did not start. Try again." })
        else if (how === "waiting")
            Notices.post({ source: "", picture: picture, title: "Cloud games",
                           text: "Getting ready to play. The first time, wait a minute before you start a game.",
                           stay: 15000 })
    }

    // Turning Cloud games off signs out of it: its window is closed, and its
    // profile removed once Firefox has let go of it.
    property bool cloudGamesLeaving: false

    function signOutOfCloudGames() {
        let open = false
        for (const found of OtherWindows.list) {
            if (found.appId.toLowerCase() === CloudGames.appId) {
                OtherWindows.closeWindow(found.id)
                open = true
            }
        }
        if (open)
            cloudGamesLeaving = true
        else
            CloudGames.forget()
    }

    Connections {
        target: OtherWindows

        function onListChanged() {
            const open = OtherWindows.list.some(found => found.appId.toLowerCase() === CloudGames.appId)
            if (open)
                CloudGames.appeared()
            else if (window.cloudGamesLeaving)
                cloudGamesGone.restart()
        }
    }

    // Firefox writes its profile for a moment after its window has closed.
    Timer {
        id: cloudGamesGone

        interval: 3000
        onTriggered: {
            if (OtherWindows.list.some(found => found.appId.toLowerCase() === CloudGames.appId))
                return
            window.cloudGamesLeaving = false
            CloudGames.forget()
        }
    }

    // Set while Firefox is opened again after it was updated.
    property bool firefoxUpdated: false

    // When Firefox starts, Debian is asked in the background whether there is a
    // newer one (Settings, About). It is not asked while Firefox is open already.
    function lookForFirefox() {
        const running = OtherWindows.list.some(found => found.appId.toLowerCase().startsWith("firefox"))
        if (running || firefoxUpdated || !Prefs.firefoxUpdates || Updater.automatic.firefox !== true
                || account.role === "restricted")
            return
        if (Updater.firefoxState === "found")
            tellOfFirefox()
        else if (Updater.firefoxState === "" || Updater.firefoxState === "installed")
            firefoxLook.restart()
    }

    // Looked for a minute after Firefox starts, so that apt does not take from it while it
    // starts. The tests wait less.
    property int firefoxWait: 60000

    Timer {
        id: firefoxLook

        interval: window.firefoxWait
        onTriggered: Updater.checkFirefox()
    }

    // The profile's apps from Flathub, once a day, quietly, while Albatross runs
    // (Settings, About, Updates, Automatic updates). Never just as it starts.
    Timer {
        interval: 15 * 60 * 1000
        repeat: true
        running: Prefs.appsUpdate && account.role !== "restricted"
        onTriggered: {
            if (Date.now() - Prefs.appsUpdatedAt < 24 * 3600 * 1000 || Updater.state === "installing")
                return
            Prefs.appsUpdatedAt = Date.now()
            Updater.updateApps()
        }
    }
    Connections {
        target: Updater

        function onAppsUpdated(names) {
            if (names.length === 0)
                return
            Notices.post({ source: "flathub", picture: "images/settings/updates.svg",
                           title: names.length === 1 ? names[0] : "Apps updated",
                           text: names.length === 1 ? "Updated to its newest version."
                                 : Jobs.namesOf(names).replace(/^your apps$/, names.length + " apps")
                                   + (names.length > 3 ? " are updated." : "."),
                           target: { kind: "settings", topic: "About" } })
        }
    }

    function tellOfFirefox() {
        Notices.post({ source: "", picture: "images/apps/firefox.png", title: "Firefox",
                       text: "A new version is ready. Press here to update.", stay: 30000,
                       target: { kind: "firefox" } })
    }

    // Firefox is closed, updated while its icon goes round, and opened again.
    function updateFirefox() {
        for (const found of OtherWindows.list) {
            if (found.appId.toLowerCase().startsWith("firefox"))
                OtherWindows.closeWindow(found.id)
        }
        goHome()
        Updater.installFirefox()
    }

    // earlyoom ended a program because the memory was nearly full: said, so that it is not
    // just gone. A tab of Firefox is the one it ends first.
    Connections {
        target: Ended

        function onEnded(name) {
            const tab = name === "Web Content" || name === "Isolated Web Co"
            Notices.post({ source: "", picture: tab ? "images/apps/firefox.png" : "",
                           title: tab ? "Firefox" : (name || "A program"),
                           text: tab ? "A tab was closed to free memory. Reload it to get it back."
                                     : "Closed to free memory, which was nearly full." })
        }
    }

    Connections {
        target: Updater

        function onFirefoxFound() {
            window.tellOfFirefox()
        }

        function onFirefoxInstalled(ok) {
            if (!ok)
                return
            window.firefoxUpdated = true
            window.open(Apps.list.find(app => app.view === "web"))
            window.firefoxUpdated = false
        }
    }

    // Each document of Inks and Cells is an app of its own in the list, by a key
    // such as "inks:3" (its view lives in Diggy, FileManager.qml). The others go
    // by their view.
    function isDocument(group) {
        return group.startsWith("inks:") || group.startsWith("cells:")
    }

    property int documentsMade: 0

    // Which app is opened: for a document, the one open with that file already,
    // or with only the app asked for, the one used last; otherwise a new one.
    function groupFor(app, view) {
        if (view !== "inks" && view !== "cells")
            return view
        const documents = sessions.filter(session => isDocument(session.group) && session.view === view)
        const path = app.document
        let found
        if (path === undefined || path === null)
            found = documents[0]
        else if (path !== "")
            found = documents.find(session => documentPathOf(session) === path)
        return found ? found.group : view + ":" + (++documentsMade)
    }

    // Where a document is now, also after it was renamed.
    function documentPathOf(session) {
        // qmllint disable missing-property
        const now = filesLoader.item ? filesLoader.item.pathOf(session.group) : ""
        // qmllint enable missing-property
        return now !== "" ? now : session.document
    }

    function hasView(group) {
        return sessions.some(session => session.group === group)
    }

    // Puts the app first among those that are open.
    function keep(app, view, group) {
        const known = sessions.find(session => session.group === group)
        // A terminal that is to run something else starts again.
        if (known && group === "terminal" && known.command !== (app.command ?? ""))
            sessions = sessions.filter(session => session.group !== group)
        sessions = [{ group: group, view: view, name: app.name, icon: app.icon ?? "",
                      url: app.url ?? "", topic: app.topic ?? "", command: app.command ?? "",
                      document: known?.document ?? app.document ?? "", path: app.path ?? "",
                      isNew: known?.isNew ?? app.isNew === true,
                      fromHome: known?.fromHome ?? app.fromFiles !== true,
                      used: Date.now() }]
                   .concat(sessions.filter(session => session.group !== group))
        // Open, it is no longer asleep: neither the app, nor a document asleep
        // with the same file.
        const path = isDocument(group) ? documentPathOf(sessions[0]) : ""
        asleep = asleep.filter(card => card.key !== "own:" + group
                                       && !(path !== "" && card.app.document === path))
    }

    // Gives Diggy the documents that are open and that it does not have yet.
    function syncDocuments() {
        const files = filesLoader.item
        if (!files)
            return
        // qmllint disable missing-property
        for (const session of sessions) {
            if (isDocument(session.group))
                files.addDocument(session.group, session.view, session.document, session.isNew,
                                  session.fromHome)
        }
        // qmllint enable missing-property
    }

    // Diggy asks for a document: opened as an app of its own.
    property bool filesJustOpened: false

    function openDocument(app, path, isNew, fromFiles) {
        const opened = Apps.list.find(one => one.view === app)
        open(Object.assign({}, opened, { document: path, isNew: isNew, fromFiles: fromFiles }))
        // Diggy was only the way there, from On Deck or the search: it is not
        // left open behind it.
        if (!fromFiles && filesJustOpened)
            closeApp("files")
    }

    // A document closed itself, saved: back to Diggy, where it was opened, or
    // home. Diggy stays open on the way, so that its folder is as it was.
    function documentLeft(key, toFiles) {
        if (!hasView(key))
            return
        // Another document of the same app is shown instead, as the tab beside
        // it, unless it goes back to Diggy.
        const host = hostOf(key)
        const next = sessions.find(session => session.group !== key && hostOf(session.group) === host)
        if (next && !toFiles) {
            closeApp(key)
            showOpen(next.group)
            return
        }
        if (!toFiles || shownKey !== key) {
            leave(key)
            return
        }
        const files = Apps.list.find(one => one.view === "files")
        keep(files, "files", "files")
        closeApp(key)
        openedApp = files.name
        openedView = "files"
        openedDocument = ""
        openedPath = ""
        shownKey = "files"
        trim()
        if (appsApart)
            Qt.callLater(() => raiseApart("files"))
    }

    // An app that is open already is told what it was opened with this time.
    function arrive(group) {
        // qmllint disable missing-property
        if (group === "files" && filesLoader.item) {
            if (openedPath !== "")
                filesLoader.item.openPath(openedPath)
        } else if (group === "settings" && settingsLoader.item && openedTopic !== "") {
            settingsLoader.item.topic = openedTopic
            settingsLoader.item.showBlock(openedBlock)
            openedBlock = ""
        } else if (group === "apps" && appsLoader.item && openedStore !== "") {
            appsLoader.item.tab = openedStore
        } else if (group === "web" && browserLoader.item) {
            browserLoader.item.url = openedUrl
        }
        // qmllint enable missing-property
    }

    // Closes the app that has been left alone the longest, when more than the
    // most are open, and puts it to sleep in the list of open apps. A window of
    // another program is asked to close.
    function trim() {
        const windows = OtherWindows.list
        asked = asked.filter(id => windows.some(found => found.id === id))
        // A program that has a window again is no longer asleep.
        const awake = windows.filter(found => !asked.includes(found.id))
                             .map(found => windowCard(found)?.key)
        asleep = asleep.filter(card => !awake.includes(card.key))
        const open = sessions.map(session => ({ group: session.group, used: session.used }))
                .concat(windows.filter(found => !asked.includes(found.id))
                        .map(found => ({ id: found.id, used: found.used })))
        open.sort((a, b) => a.used - b.used)
        for (let extra = open.length - mostOpen, i = 0; extra > 0; --extra, ++i) {
            if (open[i].group !== undefined) {
                const group = open[i].group
                // A document is written first, so that it is there to wake.
                // qmllint disable missing-property
                if (isDocument(group) && filesLoader.item)
                    filesLoader.item.flushDocument(group)
                // qmllint enable missing-property
                const card = ownCard(sessions.find(found => found.group === group), thumbs[group])
                closeApp(group)
                putToSleep(card)
            } else {
                const found = windows.find(one => one.id === open[i].id)
                asked = asked.concat([open[i].id])
                OtherWindows.closeWindow(open[i].id)
                putToSleep(windowCard(found))
            }
        }
    }

    // The card of an app of Albatross's own that goes to sleep. It is opened
    // again with what it was opened with, and its picture is kept.
    function ownCard(session, thumb) {
        const app = { name: session.name, view: session.view }
        for (const key of ["icon", "url", "topic", "command", "document", "path"]) {
            if (session[key] !== "")
                app[key] = session[key]
        }
        let name = session.name
        // A document wakes with its file as it is now, and is known by its name.
        // One that was never written has nothing to wake.
        if (isDocument(session.group)) {
            const files = filesLoader.item
            // qmllint disable missing-property
            app.document = documentPathOf(session)
            if (!files || !files.exists(app.document))
                return null
            name = files.nameOf(session.group) || name
            // qmllint enable missing-property
        }
        return { key: "own:" + session.group, name: name, picture: pictureOf(session),
                 thumb: thumb ?? null, used: session.used, app: app }
    }

    // The card of a window of another program, or null if Albatross does not know
    // how to open it again. Firefox opens its tabs again by itself (StartPage in
    // distro/config/includes.chroot/etc/firefox/policies/policies.json).
    function windowCard(found) {
        if (!found)
            return null
        const id = found.appId.toLowerCase()
        let app = null
        let key = ""
        let picture = "images/apps/software.svg"
        if (id.startsWith("firefox")) {
            app = embeddedBrowser ? null : Apps.list.find(one => one.view === "web")
            key = "app:web"
            picture = "images/apps/firefox.png"
        } else if (id === CloudGames.appId) {
            app = { name: "Cloud games", cloudGames: true }
            key = "app:cloudgames"
            picture = "images/apps/cloud-gaming.svg"
        } else {
            const own = appOfWindow(id)
            app = own && (own.flatpak || own.debian) ? own : null
            key = app ? "app:" + (app.flatpak ? "flatpak:" + app.flatpak : "debian:" + app.windowId) : ""
            picture = app?.picture || picture
        }
        if (!app)
            return null
        return { key: key, name: id === CloudGames.appId ? "Cloud games"
                                : found.title !== "" ? found.title : app.name,
                 picture: picture, thumb: null, used: found.used, app: app }
    }

    // Keeps the card first among those asleep, and no more than can be shown.
    function putToSleep(card) {
        if (!card)
            return
        asleep = [card].concat(asleep.filter(one => one.key !== card.key)).slice(0, mostShown)
    }

    // The cards that are asleep and to be shown: not those whose app is open
    // already, and only as many as there is room for beside the open ones.
    function sleepingEntries(open) {
        const awake = sessions.map(session => "own:" + session.group)
                .concat(OtherWindows.list.map(found => windowCard(found)?.key))
        return asleep.filter(card => !awake.includes(card.key))
                     .slice(0, Math.max(0, mostShown - open))
                     .map(card => ({ kind: "asleep", key: card.key, name: card.name,
                                     picture: card.picture, used: card.used, current: false,
                                     thumb: card.thumb ? card.thumb.url : "",
                                     appName: card.app.name ?? "" }))
    }

    // An app that was asleep is chosen in the list: it is opened again.
    function wake(key) {
        const card = asleep.find(one => one.key === key)
        if (!card)
            return
        asleep = asleep.filter(one => one.key !== key)
        open(card.app)
        if (key.startsWith("own:"))
            comeForward()
    }

    // Closes an app, which is then not among those that are open. A document is
    // written first.
    function closeApp(group) {
        // qmllint disable missing-property
        if (isDocument(group) && filesLoader.item)
            filesLoader.item.closeDocument(group)
        // qmllint enable missing-property
        sessions = sessions.filter(session => session.group !== group)
        forgetThumb(group)
        if (shownKey === group)
            showHome()
    }

    // An app wants to be closed. If it is on screen, that is also going home.
    function leave(group) {
        if (shownKey === group)
            goHome()
        else
            closeApp(group)
    }

    function showHome() {
        putSearchAway()
        openedApp = ""
        openedView = ""
        openedUrl = ""
        shownKey = ""
    }

    // What the list of open apps shows: home, then the apps of Albatross's own,
    // the windows of other programs and the apps that are asleep, the one used
    // last first.
    function openEntries() {
        const outside = OtherWindows.inFront
        const thumbOf = key => thumbs[key] ? thumbs[key].url : ""
        // A document is known by its own name.
        // qmllint disable missing-property
        const nameOf = session => isDocument(session.group) && filesLoader.item
                ? filesLoader.item.nameOf(session.group) || session.name : session.name
        // qmllint enable missing-property
        // With the screens extended, each tells which screen it is on: an app in
        // a window of its own where that window is.
        const own = window.ownScreen(window)
        const screenOf = session => {
            const apart = appWindows[hostOf(session.group)]
            return apart ? window.ownScreen(apart) : own
        }
        const entries = sessions.map(session => ({
            kind: "own", key: session.group, name: nameOf(session), used: session.used,
            picture: pictureOf(session), thumb: thumbOf(session.group),
            current: !outside && session.group === shownKey,
            screen: screenOf(session), place: screenPlace(screenOf(session)),
            home: screenOf(session) === homeScreenName
        })).concat(OtherWindows.list.map(found => {
            const id = found.appId.toLowerCase()
            const web = id.startsWith("firefox")
            const games = id === CloudGames.appId
            return {
                kind: "other", id: found.id, used: found.used, current: found.front, thumb: "",
                screen: found.screen, place: screenPlace(found.screen),
                home: found.screen === homeScreenName,
                // A page is known by its title, as in a browser's own tabs.
                name: games ? "Cloud games" : found.title !== "" ? found.title : web ? "Web" : found.appId,
                // A downloaded app has its own icon, as in the ring.
                picture: games ? "images/apps/cloud-gaming.svg" : web ? "images/apps/firefox.png"
                               : appOfWindow(id)?.picture || "images/apps/software.svg"
            }
        }))
        entries.push(...sleepingEntries(entries.length))
        entries.sort((a, b) => b.used - a.used)
        // The home screen is shown by its background.
        entries.unshift({ kind: "home", name: "Home", picture: "images/bird.svg",
                          thumb: Qt.resolvedUrl(wallpaper.source), current: !outside && shownKey === "",
                          screen: own, place: screenPlace(own), home: true })
        return entries
    }

    // "Home screen", or the name of the other screen, with the screens extended.
    function screenPlace(name) {
        if (!Screens.extended)
            return ""
        const found = Screens.list.find(screen => screen.name === name)
        return found ? Screens.roleOf(found) : ""
    }

    // Switch screen in the list of open apps: the app goes to the other screen and
    // is shown there. An app of Albatross's own goes in its window, and the home
    // screen stays.
    function moveEntry(entry) {
        const other = entry.kind === "other"
        const apart = entry.kind === "own" ? appWindows[hostOf(entry.key)] : null
        if (!other && !apart)
            return
        const way = Screens.directionFrom(entry.screen)
        if (way === "")
            return
        if (apart)
            OtherWindows.moveOwnToScreen(apart.title, way)
        else
            OtherWindows.moveToScreen(entry.id, way)
        // The page Albatross shows behind another program, such as "Web" behind
        // Firefox, would be left alone on this screen (tried from the USB stick,
        // 2026-12-29): the home screen instead.
        if (other && shownKey === "" && openedApp !== "")
            showHome()
        goTo(entry)
    }

    // The icon of an app that is open. A few are opened from buttons, which have none of their own.
    function pictureOf(session) {
        if (session.icon !== "")
            return "images/apps/" + session.icon
        return ({ settings: "images/gear.svg", wifi: "images/network/wifi-3.svg",
                  ondeck: "images/apps/ondeck.png" })[session.group] ?? ""
    }

    // A small picture of each app as it was left, for the list. Taken when one
    // is left, which is when the list is asked for. They are small (a few
    // hundred kilobytes in all) and thrown away when the app is closed.
    property var thumbs: ({})

    function forgetThumb(key) {
        if (thumbs[key] === undefined)
            return
        const rest = Object.assign({}, thumbs)
        delete rest[key]
        thumbs = rest
    }

    // Shows the list of open apps. From a window of another program, Albatross
    // comes in front for it, and that window is back if nothing is chosen.
    property int switcherFrom: 0
    property Item switcherFocus: null
    // The window the list is shown in: the one of Albatross's own it was asked
    // from, or, from another program, one on that program's screen (was
    // later.md 36). One made only for the list goes again with it.
    property Window switcherHost: window
    property bool switcherHostMade: false

    function switcherHostFor(front, screenName) {
        if (!appsApart)
            return window
        const own = [window].concat(Object.values(appWindows))
        const active = own.find(one => one.active)
        if (active && !front)
            return active
        const name = screenName !== "" ? screenName : front ? front.screen : ""
        if (name === "" || ownScreen(window) === name)
            return window
        // An app's window on that screen, the one used last.
        const there = sessions.map(session => appWindows[hostOf(session.group)])
                              .find(one => one && ownScreen(one) === name)
        if (there)
            return there
        const screen = Qt.application.screens.find(one => one.name === name)
        if (!screen)
            return window
        switcherHostMade = true
        return appWindowMaker.createObject(window, {
            transientParent: null, fills: account.system, screen: screen,
            x: screen.virtualX, y: screen.virtualY, width: screen.width, height: screen.height })
    }

    // The list goes back to the main window, and a window made for it goes.
    function putSwitcherBack() {
        if (switcher.parent !== window.contentItem)
            switcher.parent = window.contentItem
        if (switcherHostMade) {
            if (frontWindow === switcherHost)
                frontWindow = window
            switcherHost.destroy()
            switcherHostMade = false
        }
        switcherHost = window
    }

    function hideSwitcher() {
        switcher.visible = false
        putSwitcherBack()
    }

    function showSwitcher() {
        showSwitcherOn("")
    }

    // screenName: the screen it was asked for on, from the strip there.
    function showSwitcherOn(screenName) {
        if (switcher.visible || switcherAsked)
            return
        putSearchAway()
        const front = OtherWindows.list.find(found => found.front)
        const host = switcherHostFor(front, screenName)
        switcherHost = host
        switcherFocus = host.activeFocusItem
        // The app on screen where it was asked, if any: the home screen is
        // shown by its background, and another program cannot be seen into.
        const key = front || (appsApart && host === window) ? "" : shownKey
        const finish = () => {
            switcherAsked = false
            switcher.entries = openEntries()
            switcherFrom = front ? front.id : 0
            if (switcher.parent !== host.contentItem)
                switcher.parent = host.contentItem
            if (front || !host.active) {
                OtherWindows.showAlbatross(host === window ? "" : host.title)
                host.raise()
                host.requestActivate()
            }
            // Behind the glass, the app on screen as it is now, or the background.
            const shot = key === "" ? null : thumbs[key]
            switcher.begin(shot ? shot.image : null)
        }
        if (key === "") {
            finish()
            return
        }
        switcherAsked = true
        const height = Math.max(1, Math.round(320 * host.height / Math.max(1, host.width)))
        const started = host.contentItem.grabToImage(result => {
            thumbs = Object.assign({}, thumbs, { [key]: result })
            finish()
        }, Qt.size(320, height))
        if (!started)
            finish()
    }
    // The picture of the app on screen is being taken.
    property bool switcherAsked: false

    function closeSwitcher() {
        hideSwitcher()
        if (switcherFrom !== 0)
            OtherWindows.activate(switcherFrom)
        else if (switcherFocus)
            switcherFocus.forceActiveFocus()
        switcherFrom = 0
    }

    // Close under an app in the list of open apps: closed as when its albatross is
    // held, and the list stays, without it. Closing the one it was opened
    // from leaves the home screen to go back to. One that is asleep is only taken
    // out of the list.
    function closeEntry(entry) {
        const same = found => found.kind === entry.kind
                && (entry.kind === "other" ? found.id === entry.id : found.key === entry.key)
        const index = switcher.entries.findIndex(same)
        if (entry.kind === "asleep") {
            asleep = asleep.filter(card => card.key !== entry.key)
        } else if (entry.kind === "own") {
            if (shownKey === entry.key)
                switcherFocus = stage
            closeApp(entry.key)
        } else if (entry.kind === "other") {
            if (switcherFrom === entry.id) {
                switcherFrom = 0
                switcherFocus = stage
            }
            asked = asked.concat([entry.id])
            OtherWindows.closeWindow(entry.id)
        }
        switcher.update(openEntries().filter(found => found.kind !== "other" || !asked.includes(found.id)),
                        index)
    }

    // Goes to what was chosen in the list.
    function goTo(entry) {
        const from = switcherFrom
        switcherFrom = 0
        hideSwitcher()
        backToDeck = false
        if (entry.kind === "other") {
            OtherWindows.activate(entry.id)
        } else if (entry.kind === "asleep") {
            wake(entry.key)
        } else if (entry.kind === "home") {
            showHome()
            OtherWindows.showAlbatross()
            window.requestActivate()
            stage.forceActiveFocus()
        } else if (entry.current && from === 0) {
            // Already there.
            if (switcherFocus)
                switcherFocus.forceActiveFocus()
        } else {
            showOpen(entry.key)
        }
    }

    // Shows an app that is open, in front: from the list of open apps, or a
    // document's tab in the window of Inks or Cells.
    function showOpen(group) {
        const session = sessions.find(found => found.group === group)
        if (!session)
            return
        openedApp = session.name
        openedUrl = session.url
        openedTopic = session.topic
        openedCommand = session.command
        openedDocument = session.document
        openedPath = session.path
        openedView = session.view
        shownKey = session.group
        sessions = [Object.assign({}, session, { used: Date.now() })]
                   .concat(sessions.filter(found => found.group !== session.group))
        comeForward()
    }

    // WhatsApp connects when Albatross starts, to tell about new messages. With
    // its notices off (Settings, Notices), only while Squid is open.
    Binding {
        target: WhatsApp
        property: "wanted"
        value: Prefs.whatsapp && !Prefs.whatsappWeb && WhatsApp.available
               && (Notices.allowed("whatsapp") || window.hasView("chat") || WhatsApp.held)
    }

    function openFromDeck(item) {
        if (item.kind === "file") {
            open({ name: "Files and folders", view: "files", path: item.path })
        } else if (item.kind === "cloud") {
            Prefs[item.service] = true
            open({ name: "Files and folders", view: "files" })
            // qmllint disable missing-property
            if (filesLoader.item)
                filesLoader.item.showCloud(item)
            // qmllint enable missing-property
        } else {
            const mail = item.kind === "mail"
            // It was asked for, also if it has been removed since.
            Prefs[item.service] = true
            open({ name: mail ? "Emails" : "Squid", view: item.kind })
            const tabs = mail ? mailLoader.item : squidLoader.item
            // qmllint disable missing-property
            if (tabs)
                tabs.showItem(item)
            // qmllint enable missing-property
        }
        backToDeck = true
    }

    function showRecent(index) {
        // qmllint disable missing-property
        ring.openFan(index, recentLoader.item
                     ? recentLoader.item.recent(4, apps[index].endings) : [])
        // qmllint enable missing-property
    }

    // What the search box looks among: every app, and the two that have their
    // own buttons by the bird.
    readonly property var searchable: allApps.concat([
        { name: "Settings", view: "settings", picture: "images/gear.svg" },
        { name: "Wi-Fi", also: ["wifi"], view: "wifi", picture: "images/network/wifi-3.svg" }
    ])

    function putSearchAway() {
        if (!search.expanded && !search.activeFocus)
            return
        search.close()
        stage.forceActiveFocus()
    }

    // Goes straight to what was chosen in the search box.
    function openFound(found) {
        stage.forceActiveFocus()
        backToDeck = false
        if (found.kind === "app")
            open(found.app)
        else if (found.kind === "web") {
            // The browser, with what is found by the one chosen under Settings, Search.
            const address = Prefs.searchEngine === "google" ? "https://www.google.com/search?q="
                                                            : "https://duckduckgo.com/?q="
            open({ name: "Web", icon: "firefox.png", view: "web",
                   url: address + encodeURIComponent(found.name) })
        } else if (found.kind === "ask")
            askAssistant(found.key, found.question)
        else if (found.kind === "setting")
            open({ name: "Settings", view: "settings", topic: found.topic, block: found.block ?? "" })
        else
            open({ name: "Files and folders", view: "files", path: found.path })
    }

    // The assistants whose app is installed and whose Ask this profile has turned on,
    // each as {key, name, picture}: for Search and for Inks.
    readonly property var askers: AssistantList.list.filter(
            one => Prefs[one.ask] && Packages.installed.some(app => app.id === one.package))

    // Opens the assistant's app with the question written in, not sent: the app waits
    // for it to be sent there. Its window comes in front if it is open.
    function askAssistant(key, question) {
        const one = AssistantList.find(key)
        if (!one || question.trim() === "")
            return
        if (!Packages.openLink(one.package, Assistants.link(key, question))) {
            Notices.post({ source: "", title: one.name, picture: one.picture, failure: true,
                           text: one.name + " could not be opened." })
            return
        }
        const shown = OtherWindows.list.find(found => appOfWindow(found.appId.toLowerCase())?.debian === one.package)
        if (shown)
            OtherWindows.activateApp(shown.appId)
    }

    // The window about Claude and ChatGPT, at their two boxes, or at one of them.
    function showAssistants(key) {
        putSearchAway()
        ring.closeFan()
        assistantSheet.wanted = key ?? ""
        if (assistantSheet.active)
            assistantSheet.item.begin(assistantSheet.wanted)
        else
            assistantSheet.active = true
    }

    // Straight from the home screen to one thing on deck. A note is only there.
    function openDeckItem(item) {
        if (item.kind === "note") {
            open(Apps.list.find(app => app.view === "ondeck"))
            return
        }
        openFromDeck(item)
        // Going back leads home, where one came from.
        backToDeck = false
    }

    // Other programs have no albatross button, so a strip with one lies above them:
    // on the screen Albatross is on, or on each screen when they are extended. Made
    // anew when the screens change, since a screen that is turned off takes its
    // panels with it.
    readonly property bool screensApart: OtherWindows.canCover && Screens.extended

    // The screen with the home screen: the first one (Screens: the built-in one,
    // else by name) that is on, else the one Albatross is on. With the screens
    // extended, the main window stays there and the apps go where they are moved.
    readonly property string homeScreenName: {
        const first = Screens.list.find(one => one.enabled)
        return first ? first.name : window.screen ? window.screen.name : ""
    }

    // Each app of Albatross's own in a window of its own, so that it can be on any
    // screen (decisions.md, "Each app in a window of its own"): with the screens
    // extended, or with the switch to measure it (OtherWindows.appWindows). With
    // one screen they are drawn in the main window, which costs no more memory.
    readonly property bool appsApart: Screens.extended || OtherWindows.appWindows
    // The windows, by the app they hold ("inks" and "cells" for all the documents
    // of each).
    property var appWindows: ({})
    // What the windows of Inks and Cells hold their documents in, by app.
    property var documentHosts: ({})
    // The window of Albatross's own that has the keys, or had them last: the
    // main one or an app's. The keyboard on the screen and the notices are drawn in it.
    property Window frontWindow: window

    // The window an app is drawn in: the documents of Inks share one, as do
    // those of Cells, with a tab for each.
    function hostOf(group) {
        return group.startsWith("inks:") ? "inks" : group.startsWith("cells:") ? "cells" : group
    }

    // What a window shows: of the apps in it, the one used last.
    function shownIn(host) {
        return sessions.find(session => hostOf(session.group) === host)?.group ?? ""
    }

    function loaderOf(host) {
        return ({ web: browserLoader, files: filesLoader, settings: settingsLoader, apps: appsLoader,
                  wifi: wifiLoader, ondeck: ondeckLoader, terminal: terminalLoader, mail: mailLoader,
                  chat: squidLoader })[host] ?? null
    }

    // Whether an app's view is seen: in its own window always, in the main window
    // when it is the one on screen.
    function shows(host) {
        if (appsApart)
            return appWindows[host] !== undefined
        return host === "files" ? shownKey === "files" || isDocument(shownKey) : shownKey === host
    }

    // The screen Albatross's own window in front is on, where an app opened from
    // it comes.
    function frontScreen() {
        const name = ownScreen(frontWindow ?? window)
        return Qt.application.screens.find(one => one.name === name) ?? window.screen
    }

    // The name of the screen a window of Albatross's own is on: as the window
    // manager says, which Qt learns only a while after the window is shown (seen
    // on the stick, 2026-12-29: the other screen's name on the built-in one at first).
    function ownScreen(own) {
        const told = OtherWindows.screenOfOwn(own.title)
        return told !== "" ? told : own.screen ? own.screen.name : ""
    }

    // Makes a window for each open app and moves its view there, or, no longer
    // apart, moves the views back to the main window. A window whose app was
    // closed is taken away. A new window comes on the screen named, else where
    // Albatross's window in front is.
    function placeApart(screenName) {
        const wanted = appsApart ? [...new Set(sessions.map(session => hostOf(session.group)))] : []
        const made = Object.assign({}, appWindows)
        let changed = false
        for (const host of Object.keys(made)) {
            if (wanted.includes(host) && (loaderOf(host) || documentHosts[host]))
                continue
            const loader = loaderOf(host)
            if (loader)
                loader.parent = appsHere
            // The documents go back to Diggy before their window goes.
            const shelf = documentHosts[host]
            if (shelf) {
                const rest = Object.assign({}, documentHosts)
                delete rest[host]
                documentHosts = rest
                shelf.destroy()
            }
            if (frontWindow === made[host])
                frontWindow = window
            made[host].destroy()
            delete made[host]
            changed = true
        }
        const where = Qt.application.screens.find(one => one.name === screenName) ?? frontScreen()
        for (const host of wanted) {
            if (made[host])
                continue
            const document = host === "inks" || host === "cells"
            const held = document ? documentHostMaker.createObject(window, { app: host }) : loaderOf(host)
            if (!held)
                continue
            const apart = appWindowMaker.createObject(window, {
                transientParent: null, key: host, held: held, fills: account.system,
                screen: where, madeOn: screenName || (where ? where.name : ""),
                x: where ? where.virtualX : 0, y: where ? where.virtualY : 0,
                width: account.system && where ? where.width : window.width,
                height: account.system && where ? where.height : window.height })
            held.parent = apart.contentItem
            if (document)
                documentHosts = Object.assign({}, documentHosts, { [host]: held })
            made[host] = apart
            changed = true
        }
        if (changed)
            appWindows = made
    }

    onSessionsChanged: {
        if (appsApart)
            placeApart()
    }
    onAppsApartChanged: {
        // The apps open now stay on the home screen until they are moved. Not where
        // the main window is said to be: mirrored, it is on both, and the other
        // one was taken (seen on the stick, 2026-12-29: Settings went to it).
        placeApart(homeScreenName)
        // The home screen stays in the main window; the app on screen is in front in its own.
        if (appsApart) {
            placeHome()
            const key = shownKey
            Qt.callLater(() => {
                if (key !== "" && appWindows[hostOf(key)])
                    raiseApart(key)
            })
        }
    }
    // With the apps apart the main window has only the home screen: in front,
    // that is what is on screen.
    onActiveChanged: {
        if (!active)
            return
        frontWindow = window
        if (appsApart && shownKey !== "" && !switcher.visible && !powerMenu.visible
                && portalShown === 0 && !OtherWindows.locked)
            showHome()
    }

    Component {
        id: appWindowMaker

        AppWindow {
            id: made

            onCame: {
                window.frontWindow = made
                window.cameForward(made.key)
            }
        }
    }

    // In the window of Inks or Cells: the documents, moved here from Diggy, of
    // which the one used last is seen (FileManager.qml, hosts).
    Component {
        id: documentHostMaker

        Item {
            property string app
            // The document shown, which has the keys when the window comes in front.
            // qmllint disable missing-property
            readonly property Item item: filesLoader.item ? filesLoader.item.documentView(window.shownIn(app)) : null
            // qmllint enable missing-property

            anchors.fill: parent
        }
    }

    // The home screen stays on its own screen: the main window goes back there
    // if it is elsewhere, as when it went with an app before the apps were apart.
    function placeHome() {
        const here = ownScreen(window)
        if (here === "" || homeScreenName === "" || here === homeScreenName)
            return
        const way = Screens.directionFrom(here)
        if (way !== "")
            OtherWindows.moveOwnToScreen("Albatross", way)
    }

    // An app's window came in front, by a click on it or from the window
    // manager: it is the app on screen.
    function cameForward(host) {
        const group = shownIn(host)
        const session = sessions.find(found => found.group === group)
        if (!session || switcher.visible)
            return
        openedApp = session.name
        openedUrl = session.url
        openedTopic = session.topic
        openedCommand = session.command
        openedDocument = session.document
        openedPath = session.path
        openedView = session.view
        shownKey = session.group
        // Used now, also when its window was only clicked: first in the list.
        sessions = [Object.assign({}, session, { used: Date.now() })]
                   .concat(sessions.filter(found => found.group !== session.group))
    }

    // Brings an app's window in front.
    function raiseApart(group) {
        const apart = appWindows[hostOf(group)]
        if (!apart)
            return false
        apart.raise()
        apart.requestActivate()
        OtherWindows.showAlbatross(apart.title)
        return true
    }

    // Albatross comes in front: the app on screen in its own window, else the main one.
    function comeForward() {
        if (appsApart && shownKey !== "" && raiseApart(shownKey))
            return
        OtherWindows.showAlbatross()
        window.requestActivate()
    }

    // A window of Albatross's own has the keys.
    function albatrossActive() {
        return window.active || Object.values(appWindows).some(apart => apart.active)
    }

    // Where each screen lies. When it changes, the strips and backgrounds are made
    // anew: one that is made lies on its screen, but when the screens move, Qt can
    // give it to another, and it does not come back by itself.
    readonly property string screenPlaces: Qt.application.screens
        .map(one => one.name + " " + one.virtualX + "," + one.virtualY + " " + one.width + "×" + one.height)
        .join("; ")
    property int screenWindowsMade: 0
    property int screenWindowsMended: 0
    onScreenPlacesChanged: {
        screenWindowsMended = 0
        screenWindowsMade++
    }

    // A strip or a background that ends on another screen than its own anyway is
    // made anew, a few times at most, so that it can never go on and on.
    function mendScreenWindow(what, made, on) {
        if (screenWindowsMended >= 3)
            return
        screenWindowsMended++
        console.info("Screens:", what, "for", made, "ended on", on + "; made anew")
        Qt.callLater(() => screenWindowsMade++)
    }

    Instantiator {
        model: window.screenWindowsMade >= 0 && window.screensApart ? Qt.application.screens.slice()
               : window.screen ? [window.screen] : []

        delegate: WindowStrip {
            required property var modelData
            required property int index

            objectName: index === 0 ? "strip" : "strip" + index
            screen: modelData
            // Where its screen lies, or Qt gives it to the screen in the top left
            // corner, which takes it from the screen it is for.
            x: modelData.virtualX
            y: modelData.virtualY
            output: window.screensApart ? modelData.name : ""
            playing: window.frontPlays
            onSwitchAsked: window.showSwitcherOn(modelData.name)
            onScreenChanged: {
                if (window.screensApart && screen && screen.name !== modelData.name)
                    window.mendScreenWindow("strip", modelData.name, screen.name)
            }
        }
    }

    // The background on the screens that Albatross is not on, with them extended.
    Instantiator {
        model: window.screenWindowsMade >= 0 && window.screensApart
               ? Qt.application.screens.filter(screen => !window.screen || screen.name !== window.screen.name)
               : []

        delegate: BackdropWindow {
            required property var modelData

            screen: modelData
            // As the strip: where its screen lies, so that it stays there.
            x: modelData.virtualX
            y: modelData.virtualY
            width: modelData.width
            height: modelData.height
            source: wallpaper.source
            onScreenChanged: {
                if (screen && screen.name !== modelData.name)
                    window.mendScreenWindow("background", modelData.name, screen.name)
            }
        }
    }

    // While the screens are arranged in Settings, each shows its name in a corner.
    Instantiator {
        model: OtherWindows.canCover && Screens.arranging ? Qt.application.screens : []

        delegate: ScreenNameWindow {
            required property var modelData

            screen: modelData
            text: Screens.roleOf(Screens.list.find(found => found.name === modelData.name))
        }
    }

    // A screen that is connected shows the same as this one, and that is told.
    Connections {
        target: Screens

        function onFound(label) {
            Notices.post({ source: "", picture: "images/settings/display.svg",
                           title: label !== "External screen" ? "New screen: " + label : "New screen",
                           text: "It shows the same as this screen. Press here for other choices.",
                           target: { kind: "settings", topic: "Display" } })
        }
    }

    // Alt+Tab, also over another program (SwitchKey): the list of open apps, and
    // pressed again, the next app in it. Letting go of Alt goes there (Switcher).
    property double lastSwitchKey: 0

    Connections {
        target: SwitchKey

        function onPressed() {
            if (OtherWindows.locked || powerMenu.visible)
                return
            // Held down, the keys come again many times a second: one step at a
            // time, so that what is passed can be seen.
            const now = Date.now()
            if (now - window.lastSwitchKey < 250)
                return
            window.lastSwitchKey = now
            if (switcher.visible) {
                switcher.next()
                return
            }
            switcher.byAltTab = true
            window.showSwitcher()
        }
    }

    // The button beside the albatross in an app.
    Connections {
        target: Switching

        function onAsked() {
            window.showSwitcher()
        }
    }

    // The middle button of a game controller (Xbox, PS) is the button beside the
    // albatross: the list of open apps, and pressed again, back. While another
    // program is in front the strip over it takes it, held (WindowStrip.qml).
    Connections {
        target: Gamepad

        function onHomePressed() {
            if (OtherWindows.locked || OtherWindows.inFront || powerMenu.visible
                    || !window.albatrossActive())
                return
            if (switcher.visible)
                window.closeSwitcher()
            else
                window.showSwitcher()
        }
    }

    Timer {
        id: browserTimer

        interval: 500
        onTriggered: OtherWindows.activateBrowser()
    }

    // Signing in to a mail service or a cloud drive, which is done in the browser.
    Connections {
        target: SigningIn

        function onPageOpened() {
            browserTimer.restart()
        }

        function onBackAsked(kind, service) {
            window.openNotice({ kind: kind, service: service, ref: "" })
        }
    }

    // The battery runs low without the cord: told at 20, 10 and 5 percent, each once,
    // and again only after the cord has been in. Started below 20, it is told at once.
    property int batteryTold: 101
    function watchBattery() {
        if (!Status.battery || Status.pluggedIn) {
            batteryTold = 101
            return
        }
        const step = [5, 10, 20].find(level => Status.charge <= level)
        if (step === undefined || step >= batteryTold)
            return
        batteryTold = step
        Notices.post({ source: "", picture: "images/settings/battery.svg", title: "Battery low",
                       text: Status.charge + "% left. "
                             + (step === 5 ? "Plug in the cord now, or the computer turns off soon."
                                           : "Plug in the cord soon."),
                       stay: step === 5 ? 30000 : 12000 })
    }
    Connections {
        target: Status

        function onChanged() {
            window.watchBattery()
        }
    }

    // A web page opened from the home screen is in the computer's browser. When
    // that is no longer in front, one is back, and so goes home.
    Connections {
        target: OtherWindows

        // Not while the list of open apps is shown over the browser: the browser is
        // then only behind it, and going home would take the highlight from the list
        // to the ring under it, so that both moved (tried from the USB stick,
        // 2026-12-24). What is chosen in the list decides where one goes.
        function onInFrontChanged() {
            if (!OtherWindows.inFront && window.openedUrl !== "" && !window.embeddedBrowser
                && !switcher.visible && !window.switcherAsked)
                window.goHome()
        }

        // A new window may be one too many.
        function onListChanged() {
            window.trim()
        }
    }

    Loader {
        id: recentLoader

        source: "RecentDocuments.qml"
    }

    // Goes home, or first closes an open document.
    function requestHome() {
        // qmllint disable missing-property
        if (isDocument(shownKey) && filesLoader.item)
            filesLoader.item.requestLeave(shownKey, () => {})
        else
            goHome()
        // qmllint enable missing-property
    }

    // What was saved while the mail app was called Robin Email, and Files and folders
    // Diggy: the groups it was in, the picture chosen for it and where it was moved to.
    function moveSavedNames() {
        for (const key of ["groups", "appIcons", "iconPlaces"]) {
            if (Prefs[key].includes("Robin Email"))
                Prefs[key] = Prefs[key].split("Robin Email").join("Emails")
            // Diggy is Files and folders since 0.9. Whole names only, in quotes.
            if (Prefs[key].includes('"Diggy"'))
                Prefs[key] = Prefs[key].split('"Diggy"').join('"Files and folders"')
        }
    }

    // Installed, Albatross is all there is on the screen.
    // Which way the mouse wheel moves a page, set in the window manager.
    readonly property bool reverseScroll: !Prefs.classicScroll
    onReverseScrollChanged: Scrolling.setReversed(reverseScroll)
    // Written only once a keyboard has been chosen.
    readonly property string keyboardLayout: Prefs.keyboard
    onKeyboardLayoutChanged: {
        if (keyboardLayout !== "")
            Keyboards.setLayout(keyboardLayout)
    }

    // How much larger everything is shown (Settings, Accessibility, Text size).
    readonly property int textSize: Prefs.textSize
    onTextSizeChanged: Screens.zoom = textSize / 100

    Component.onCompleted: {
        Scrolling.setReversed(reverseScroll)
        Screens.zoom = textSize / 100
        watchBattery()
        if (keyboardLayout !== "")
            Keyboards.setLayout(keyboardLayout)
        moveSavedNames()
        // Asks only the computer, which apps there are.
        Flathub.refresh()
        Packages.refresh()
        Screens.place = Prefs.screenPlace
        if (account.system)
            showFullScreen()
        Qt.callLater(greet)
    }

    // Quitting saves the open documents, and waits, showing the first one that
    // could not be written.
    // In the journal, to see how Albatross goes between screens.
    onScreenChanged: console.info("Screens: Albatross is on", screen ? screen.name : "no screen")

    onClosing: close => {
        // qmllint disable missing-property
        const failed = filesLoader.item ? filesLoader.item.unwritten() : ""
        if (failed !== "") {
            close.accepted = false
            shownKey = failed
            filesLoader.item.requestLeave(failed, () => Qt.quit())
        }
        // qmllint enable missing-property
    }

    // The most apps a group holds.
    readonly property int mostInAGroup: 7

    // Tries once more to add an app. One of Debian's needs the password, which
    // is given in its store.
    function addAgain(job) {
        if (job.source === "debian") {
            Jobs.forget(job.key)
            open({ name: "Debian packages", view: "apps", store: "debian" })
        } else if (job.source === "assistants") {
            Jobs.forget(job.key)
            showAssistants(job.assistant)
        } else if (job.source === "android") {
            // With an owner's password, in Settings.
            Jobs.forget(job.key)
            open({ name: "Settings", view: "settings", topic: "Apps" })
        } else {
            // Queued if another is being added.
            Flathub.install(job.id)
        }
    }

    // Lock, Sign out, Restart and Shut down, over the home screen seen blurred, from
    // a small picture of it. Esc held on the home screen, or the power button,
    // brings them.
    property Item powerFrom: null

    function showPowerMenu() {
        if (powerMenu.visible || OtherWindows.locked)
            return
        const from = window.activeFocusItem
        powerFrom = from === menuHold ? stage : from
        putSearchAway()
        ring.closeFan()
        const across = 320
        const started = window.contentItem.grabToImage(result => powerMenu.begin(result.image),
                Qt.size(across, Math.max(1, Math.round(across * window.height / Math.max(1, window.width)))))
        if (!started)
            powerMenu.begin(null)
    }

    function closePowerMenu() {
        powerMenu.close()
        if (powerFrom)
            powerFrom.forceActiveFocus()
        else
            stage.forceActiveFocus()
    }

    function powerChosen(key) {
        stage.forceActiveFocus()
        if (key === "lock")
            lock()
        else if (Jobs.busy)
            busySheet.begin(key)
        else
            power(key)
    }

    // Locks the screen: nothing can be seen or reached until the password of the
    // one logged in is given. Without a profile there is no password to ask for.
    property Item lockedFrom: null
    // Open again, while the lock fades away: it is gone a moment later.
    property bool unlockFading: false

    Timer {
        id: unlockFade

        interval: 280
        onTriggered: window.unlockFading = false
    }

    function lock() {
        if (account.currentId === "" || OtherWindows.locked)
            return
        // Still fading from the last time: made anew, ready for the password.
        if (unlockFading) {
            unlockFade.stop()
            unlockFading = false
        }
        lockedFrom = window.activeFocusItem
        putSearchAway()
        hideSwitcher()
        powerMenu.close()
        OtherWindows.locked = true
    }

    // Gives what is wrong, or nothing when the screen is open again.
    function unlock(password) {
        const problem = account.unlock(password)
        if (problem !== "")
            return problem
        OtherWindows.locked = false
        unlockFading = true
        unlockFade.restart()
        if (lockedFrom)
            lockedFrom.forceActiveFocus()
        else
            stage.forceActiveFocus()
        lockedFrom = null
        return ""
    }

    // Sign out, Restart or Shut down.
    function power(key) {
        if (key === "logout") {
            account.logOut()
            Qt.exit(account.exitCode)
        } else if (key === "restart") {
            machine.restart()
        } else {
            machine.shutDown()
        }
    }

    Binding {
        target: Notices
        property: "onHome"
        value: window.homeSeen
    }

    // The languages Inks checks the spelling in, as chosen under Regional settings.
    Binding {
        target: Spelling
        property: "languages"
        value: Prefs.spellLanguages.split(",").filter(code => code !== "")
    }

    // Goes to what a notice was about. It may have been pressed over another
    // program's window, which Albatross then comes in front of.
    function openNotice(target) {
        if (OtherWindows.inFront)
            comeForward()
        hideSwitcher()
        // Only to what was there already.
        if (target.kind === "front")
            return
        if (target.kind === "firefox") {
            firefoxSheet.begin()
        } else if (target.kind === "apps") {
            // An app that is ready: where what is installed is listed.
            open({ name: "Settings", view: "settings", topic: "Apps", block: "Installed apps" })
        } else if (target.kind === "deck") {
            open(Apps.list.find(app => app.view === "ondeck"))
        } else if (target.kind === "settings") {
            open({ name: "Settings", view: "settings", topic: target.topic })
        } else {
            openFromDeck(target)
            backToDeck = false
        }
    }

    // What the chats or the mail of a service are, if they are on the screen now.
    function seeing(kind, service) {
        if (window.shownKey !== kind || OtherWindows.inFront)
            return false
        const tabs = kind === "mail" ? mailLoader.item : squidLoader.item
        // qmllint disable missing-property
        return tabs !== null && tabs.current === service
        // qmllint enable missing-property
    }

    // A chat page that has more unread than before.
    function noticeChat(service, count) {
        if (!service || seeing("chat", service.key))
            return
        Notices.post({ source: service.key, icon: service.icon, title: service.name,
                       text: count === 1 ? "A new message" : count + " new messages",
                       target: { kind: "chat", service: service.key } })
    }

    Connections {
        target: WhatsApp

        function onArrived(chat) {
            if (window.seeing("chat", "whatsapp") && WhatsApp.openChat === chat.id)
                return
            Notices.post({ source: "whatsapp", icon: "whatsapp.png", title: chat.name,
                           text: chat.last || (chat.unread === 1 ? "A new message"
                                                                  : chat.unread + " new messages"),
                           target: { kind: "chat", service: "whatsapp", chat: chat.id } })
        }
    }

    // What is put on deck is told, also a mail starred or flagged elsewhere. It is
    // always told (source ""), but not to one who is looking at On Deck already.
    Connections {
        target: Deck

        function onAdded(item, count) {
            if (window.openedApp === "On Deck" && !OtherWindows.inFront)
                return
            Notices.post({ source: "", picture: "images/apps/ondeck.png", title: "On Deck",
                           text: count === 1 ? Deck.titleOf(item) + " is on deck."
                                             : count + " emails are on deck.",
                           target: { kind: "deck" } })
        }
    }

    Connections {
        target: Notices

        function onChosen(target) {
            window.openNotice(target)
        }
    }

    MailWatch {
        objectName: "mailWatch"
        onArrived: (account, mails) => {
            if (window.seeing("mail", account))
                return
            const entry = Mails.find(account)
            const one = mails.length === 1
            Notices.post({ source: account, icon: entry.icon,
                           title: one ? mails[0].from || entry.name : entry.name,
                           text: one ? mails[0].subject || "New mail" : mails.length + " new emails",
                           target: one ? { kind: "mail", service: account, ref: mails[0].ref }
                                       : { kind: "mail", service: account } })
        }
    }

    function say(text) {
        notice.text = text
        noticeTimer.restart()
    }

    function writeGroups(list) {
        Prefs.groups = JSON.stringify(list)
    }

    // The apps of a package that brought several are put in a group, once. After
    // that the group is the user's: it can be renamed or taken apart, and is not
    // made again. When the package is removed, the group goes with it.
    function groupCollections() {
        if (!Packages.listed || account.role === "restricted")
            return
        const made = Object.assign({}, readJson(Prefs.collections, {}))
        let list = groups.map(group => Object.assign({}, group))
        let changed = false
        for (const id of Object.keys(made)) {
            if (Packages.installed.some(app => app.id === id))
                continue
            list = list.filter(group => !group.members.every(name => made[id].includes(name)))
            delete made[id]
            changed = true
        }
        for (const app of Packages.installed) {
            if (made[app.id] || !((app.parts?.length ?? 0) > 1))
                continue
            const names = allApps.filter(one => one.package === app.id).map(one => one.name)
            if (names.length < 2)
                continue
            made[app.id] = names
            changed = true
            const free = names.filter(name => !list.some(group => group.members.includes(name)))
            if (free.length < 2)
                continue
            // More than fit in one group are shared evenly between several.
            const count = Math.ceil(free.length / mostInAGroup)
            const each = Math.ceil(free.length / count)
            const taken = allApps.map(one => one.name).concat(list.map(group => group.name))
            let number = 1
            for (let first = 0; first < free.length; first += each) {
                let name = app.name.slice(0, 21)
                while (taken.includes(number > 1 ? name + " " + number : name))
                    ++number
                if (number > 1)
                    name += " " + number
                taken.push(name)
                list.push({ name: name, glyph: "folder", tint: "#174f43",
                            members: free.slice(first, first + each) })
            }
        }
        if (!changed)
            return
        writeGroups(list)
        Prefs.collections = JSON.stringify(made)
    }

    Connections {
        target: Packages

        // Later, when the apps in the ring are the new ones.
        function onInstalledChanged() {
            Qt.callLater(window.groupCollections)
        }
    }

    function exists(name) {
        return allApps.some(app => app.name === name)
    }

    // An app was put on another: on a group it joins that, and on an app they
    // are asked about, to make a group of the two.
    function mergeApps(dragged, target) {
        if (!target.members) {
            groupSheet.pending = [target.name, dragged.name]
            groupSheet.editing = ""
            groupSheet.taken = allApps.map(app => app.name).concat(groups.map(group => group.name))
            groupSheet.begin("new", "", "", "")
            return
        }
        const list = groups.map(group => Object.assign({}, group))
        const found = list.find(group => group.name === target.name)
        if (!found)
            return
        found.members = found.members.filter(exists)
        if (found.members.length >= mostInAGroup) {
            say("A group holds at most " + mostInAGroup + " apps.")
            return
        }
        if (!found.members.includes(dragged.name))
            found.members.push(dragged.name)
        writeGroups(list)
    }

    function editGroup(group) {
        groupSheet.pending = []
        groupSheet.editing = group.name
        groupSheet.taken = allApps.map(app => app.name)
                .concat(groups.map(other => other.name).filter(name => name !== group.name))
        groupSheet.begin("edit", group.name, group.glyph, group.tint)
    }

    // Makes a group, or changes the one called "editing".
    function saveGroup(editing, members, name, glyph, tint) {
        const places = readJson(Prefs.iconPlaces, {})
        const list = groups.map(group => Object.assign({}, group))
        if (editing !== "") {
            const found = list.find(group => group.name === editing)
            if (!found)
                return
            // A group that has been moved keeps its place under the new name.
            if (places[editing] !== undefined && name !== editing) {
                places[name] = places[editing]
                delete places[editing]
                Prefs.iconPlaces = JSON.stringify(places)
            }
            found.name = name
            found.glyph = glyph
            found.tint = tint
        } else {
            // The group takes the place of the app that was landed on.
            if (places[members[0]] !== undefined)
                places[name] = places[members[0]]
            for (const member of members)
                delete places[member]
            Prefs.iconPlaces = JSON.stringify(places)
            list.push({ name: name, glyph: glyph, tint: tint, members: members })
        }
        writeGroups(list)
    }

    function removeGroup(name) {
        const places = readJson(Prefs.iconPlaces, {})
        if (places[name] !== undefined) {
            delete places[name]
            Prefs.iconPlaces = JSON.stringify(places)
        }
        writeGroups(groups.filter(group => group.name !== name))
    }

    // Closes the app on screen, and shows the home screen, or On Deck if the app
    // was opened from there.
    function goHome() {
        const toDeck = backToDeck
        backToDeck = false
        if (shownKey !== "")
            closeApp(shownKey)
        showHome()
        // A chat page that is now hidden must not keep the keyboard.
        window.requestActivate()
        if (toDeck)
            open(Apps.list.find(app => app.view === "ondeck"))
        else
            stage.forceActiveFocus()
    }

    Image {
        id: wallpaper

        objectName: "wallpaper"
        anchors.fill: parent
        source: Prefs.wallpaper === "custom" ? Prefs.wallpaperFile
                : "images/background-" + Prefs.wallpaper + ".jpg"
        fillMode: Image.PreserveAspectCrop
        // A picture of one's own that is gone is not to leave the screen empty.
        onStatusChanged: {
            if (status === Image.Error && Prefs.wallpaper === "custom")
                Prefs.wallpaper = "mystic"
        }
    }

    Binding {
        target: Pixels
        property: "stage"
        value: Math.max(1, Math.ceil(stage.scale * 2 - 0.01) / 2)
    }

    // Everything is drawn on a 1280×720 surface that is scaled to the window.
    Item {
        id: stage

        width: 1280
        height: 720
        anchors.centerIn: parent
        scale: Math.min(window.width / width, window.height / height)
        focus: true

        // How far the window reaches beyond this surface, for what belongs in
        // its corners.
        readonly property size edge: Qt.size((window.width / scale - width) / 2,
                                             (window.height / scale - height) / 2)
        // Enter has gone down on an icon, and not yet up.
        property bool pressing: false

        // Held a moment, Enter takes the icon up to be moved with the arrows.
        Timer {
            id: hold

            interval: 350
            onTriggered: {
                stage.pressing = false
                ring.lift(ring.currentIndex)
            }
        }

        onActiveFocusChanged: {
            if (!activeFocus) {
                hold.stop()
                pressing = false
                ring.moved = -1
            }
        }

        Keys.onReleased: event => {
            if (!pressing || event.isAutoRepeat
                    || (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter))
                return
            pressing = false
            hold.stop()
            ring.activate()
            event.accepted = true
        }

        // Past the outermost icon to the left is the volume, and downwards the
        // power button, the two ends of the arc of buttons around the bird.
        // Above the top ones is the search box.
        function arrow(dx, dy) {
            const before = ring.currentIndex
            ring.move(dx, dy)
            if (ring.currentIndex !== before)
                return
            if (dx < 0)
                buttons.enterVolume()
            else if (dy > 0)
                buttons.enterPower()
            else if (dy < 0)
                search.enter()
        }

        Keys.onPressed: event => {
            // On the home screen Space opens the search, wherever the highlight
            // is: nothing else there is pressed with it.
            if (event.key === Qt.Key_Space && window.openedApp === "") {
                if (!event.isAutoRepeat)
                    search.open()
                event.accepted = true
                return
            }
            if (window.openedApp !== "") {
                if (!event.isAutoRepeat && event.key === Qt.Key_Escape)
                    placeholderHome.startClosing()
                else if (!event.isAutoRepeat && (event.key === Qt.Key_Return
                         || event.key === Qt.Key_Enter))
                    window.goHome()
                event.accepted = true
                return
            }
            if (ring.fanOpen) {
                switch (event.key) {
                case Qt.Key_Left: ring.moveFan(-1, 0); break
                case Qt.Key_Right: ring.moveFan(1, 0); break
                case Qt.Key_Up: ring.moveFan(0, -1); break
                case Qt.Key_Down: ring.moveFan(0, 1); break
                case Qt.Key_Tab: ring.stepFan(1); break
                case Qt.Key_Backtab: ring.stepFan(-1); break
                case Qt.Key_Escape:
                case Qt.Key_Backspace:
                    if (!event.isAutoRepeat)
                        ring.closeFan()
                    break
                case Qt.Key_Return:
                case Qt.Key_Enter:
                    if (!event.isAutoRepeat)
                        ring.activate()
                    break
                default: return
                }
                event.accepted = true
                return
            }
            // An icon that is held: arrows move it, Enter puts it down.
            if (ring.moved >= 0) {
                switch (event.key) {
                case Qt.Key_Left: ring.push(-1, 0); break
                case Qt.Key_Right: ring.push(1, 0); break
                case Qt.Key_Up: ring.push(0, -1); break
                case Qt.Key_Down: ring.push(0, 1); break
                case Qt.Key_Escape: ring.moved = -1; break
                case Qt.Key_Return:
                case Qt.Key_Enter:
                    if (!event.isAutoRepeat)
                        ring.drop()
                    break
                }
                event.accepted = true
                return
            }
            switch (event.key) {
            case Qt.Key_Left: stage.arrow(-1, 0); break
            case Qt.Key_Right: ring.move(1, 0); break
            case Qt.Key_Up: stage.arrow(0, -1); break
            case Qt.Key_Down: stage.arrow(0, 1); break
            case Qt.Key_Tab:
                if (ring.currentIndex === ring.apps.length - 1) {
                    ring.currentIndex = 0
                    buttons.enterVolume()
                } else {
                    ring.step(1)
                }
                break
            case Qt.Key_Backtab:
                if (ring.currentIndex === 0) {
                    ring.currentIndex = ring.apps.length - 1
                    buttons.enterPower()
                } else {
                    ring.step(-1)
                }
                break
            case Qt.Key_Return:
            case Qt.Key_Enter:
                if (!event.isAutoRepeat) {
                    stage.pressing = true
                    hold.restart()
                }
                break
            case Qt.Key_F11:
                window.visibility = window.visibility === Window.FullScreen
                        ? Window.Windowed : Window.FullScreen
                break
            // Held, as the albatross in an app is, it brings Lock, Sign out,
            // Restart and Shut down.
            case Qt.Key_Escape:
                if (!event.isAutoRepeat)
                    menuHold.startClosing()
                break
            default: return
            }
            event.accepted = true
        }

        Ring {
            id: ring

            anchors.fill: parent
            apps: window.apps
            openApps: window.listedApps
            playingApps: window.playingApps
            newApps: window.newApps
            awake: window.homeSeen
            backdrop: wallpaper
            floorY: stage.height + stage.edge.height
            onDeck: Deck.count
            // qmllint disable missing-property
            unread: (squidLoader.item ? squidLoader.item.unread : 0) + WhatsApp.unread
            // qmllint enable missing-property
            elsewhere: search.activeFocus || search.expanded ? "Search"
                       : buttons.activeFocus ? buttons.label
                       : menuHold.closing ? "Keep holding" : ""
            onActivated: app => window.open(app)
            onRecentRequested: index => window.showRecent(index)
            onTouched: stage.forceActiveFocus()
            onMergeRequested: (dragged, target) => window.mergeApps(dragged, target)
            onGroupEditRequested: group => window.editGroup(group)
        }

        // The circle that closes around the bird while Esc is held. Only for the
        // key: a press on the bird goes to what is under it.
        HomeButton {
            id: menuHold

            objectName: "menuHold"
            x: ring.hubCentre.x - width / 2
            y: ring.hubCentre.y - 31 - height / 2
            width: 84
            height: 84
            bare: true
            picture: ""
            takesPointer: false
            spaceHolds: false
            activeFocusOnTab: false
            onClicked: window.showPowerMenu()
        }

        SearchBox {
            id: search

            anchors.fill: parent
            // Above the icons and the buttons while it is open.
            z: expanded ? 20 : 0
            edge: stage.edge
            apps: window.searchable
            topics: Topics.list(account.currentId !== "", account.role)
            blocks: Topics.blocks(account.currentId !== "", account.role)
            web: Prefs.webSearch
            askers: window.askers
            screenKeyboard: Prefs.screenKeyboard
            layout: Prefs.keyboard || Keyboards.computer
            onExpandedChanged: {
                if (expanded) {
                    ring.closeFan()
                    ring.moved = -1
                }
            }
            onTouched: ring.closeFan()
            onPicked: result => window.openFound(result)
            onHandedBack: stage.forceActiveFocus()
        }

        GroupSheet {
            id: groupSheet

            // The names of the group's apps while it is made, or its own name
            // while it is changed.
            property var pending: []
            property string editing: ""

            onChosen: (name, glyph, tint) => window.saveGroup(editing, pending, name, glyph, tint)
            onUngrouped: window.removeGroup(editing)
            onVisibleChanged: {
                if (!visible)
                    stage.forceActiveFocus()
            }
        }

        // A short word that goes by itself.
        Rectangle {
            id: notice

            property alias text: noticeText.text

            objectName: "notice"
            anchors.horizontalCenter: parent.horizontalCenter
            y: 40
            z: 30
            width: noticeText.implicitWidth + 40
            height: 40
            radius: 20
            color: Theme.panel
            border.color: Theme.edge
            visible: noticeTimer.running

            Text {
                id: noticeText

                anchors.centerIn: parent
                color: Theme.text
                font.pixelSize: 17
            }
            Timer {
                id: noticeTimer

                interval: 3000
            }
        }

        CornerButtons {
            id: buttons

            anchors.fill: parent
            hub: ring.hubCentre
            backdrop: wallpaper
            onHandedBack: stage.forceActiveFocus()
            onSettingsWanted: window.open({ name: "Settings", view: "settings" })
            onNetworkWanted: window.open({ name: "Wi-Fi", view: "wifi" })
            onPowerWanted: window.showPowerMenu()
            onAssistantsWanted: window.showAssistants("")
        }

        // Made only while it is shown.
        Loader {
            id: assistantSheet

            // The assistant it opens at, or "" for both.
            property string wanted: ""

            anchors.fill: parent
            z: 20
            active: false
            sourceComponent: AssistantSheet {
                owner: account.role === "owner"
                onClosed: {
                    Qt.callLater(() => assistantSheet.active = false)
                    buttons.enterAssistants()
                }
            }
            onLoaded: item.begin(wanted)
        }

        // Made only while it is shown.
        Loader {
            id: registerSheet

            anchors.fill: parent
            z: 20
            active: false
            sourceComponent: RegisterSheet {
                onClosed: {
                    Qt.callLater(() => registerSheet.active = false)
                    stage.forceActiveFocus()
                }
                // Started afresh, Android asks Google anew.
                onRegistered: Android.openAfresh(window.playId)
            }
            onLoaded: item.begin()
        }

        FailedSheet {
            id: failedSheet

            onRetry: job => window.addAgain(job)
            onClosed: stage.forceActiveFocus()
        }

        FirefoxSheet {
            id: firefoxSheet

            onAccepted: window.updateFirefox()
            onClosed: stage.forceActiveFocus()
        }

        BusySheet {
            id: busySheet

            onAccepted: key => window.power(key)
            onClosed: stage.forceActiveFocus()
        }

        // On Deck from the keyboard on the screen, for what is chosen in a field.
        DeckSheet {
            id: keyboardDeck

            // The field it came from, which gets the keys back.
            property Item backTo: null

            objectName: "keyboardDeckSheet"
            inputName: "keyboardDeckInput"
            onAccepted: text => {
                Deck.add({ kind: "note", title: text, source: window.openedApp })
                backTo?.forceActiveFocus()
            }
            onCancelled: backTo?.forceActiveFocus()
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 668
            width: warning.implicitWidth + 40
            height: 40
            radius: 20
            color: Theme.danger
            visible: window.withoutProgram

            Text {
                id: warning

                anchors.centerIn: parent
                text: "Files and folders, and Inks, do not work this way. Quit, then start with ./run.sh"
                color: "white"
                font.pixelSize: 18
                font.bold: true
            }
        }

        // Placeholder until real programs can be started (step 3).
        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 2
            height: parent.height * 2
            color: "#f2f8f6f2"
            // Not behind an app in a window of its own: the main window is the home screen.
            visible: window.openedApp !== "" && !(window.appsApart && window.shownKey !== "")

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
            }

            Column {
                anchors.centerIn: parent
                spacing: 24

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: window.openedApp
                    color: Theme.text
                    font.pixelSize: 40
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: filesLoader.status === Loader.Error
                            ? window.openedApp + " needs the built program. Start Albatross with ./run.sh"
                            : window.openedUrl !== ""
                              ? "DuckDuckGo opens in the computer's browser."
                              : "This app will start here later."
                    color: Theme.muted
                    font.pixelSize: 18
                }
            }

            HomeButton {
                id: placeholderHome

                objectName: "placeholderHome"

                x: parent.width / 4 + 12
                y: parent.height / 4 + 12
                onClicked: window.goHome()
            }
        }
    }

    // The apps of Albatross's own, drawn here unless each is in a window of its
    // own (placeApart), and back here when they are no longer.
    Item {
        id: appsHere

        anchors.fill: parent

        // Loaded only when opened, so that the web engine costs nothing otherwise.
        Loader {
            id: browserLoader

            anchors.fill: parent
            active: window.embeddedBrowser && window.hasView("web")
            visible: window.shows("web")
            Appearing {}
            source: "Browser.qml"
            // The type is unknown here, because Main must not depend on QtWebView.
            // qmllint disable missing-property
            onLoaded: {
                item.url = window.openedUrl
                item.homeClicked.connect(() => window.leave("web"))
            }
            onVisibleChanged: {
                if (visible && item)
                    item.forceActiveFocus()
            }
            // qmllint enable missing-property
            // Without the web component the computer's browser is used.
            onStatusChanged: {
                if (status === Loader.Error)
                    Qt.openUrlExternally(window.openedUrl)
            }
        }

        Loader {
            id: filesLoader

            anchors.fill: parent
            // The documents of Inks and Cells live in Diggy too, which is where their
            // files are kept: it is there while Diggy or one of them is open.
            active: window.hasView("files") || window.sessions.some(session => window.isDocument(session.group))
            visible: window.shows("files")
            Appearing {}
            source: "FileManager.qml"
            // qmllint disable missing-property
            onLoaded: {
                item.embedded = window.embeddedBrowser
                item.openers = Qt.binding(() => window.openers)
                // In windows of their own, the documents are in those of Inks and
                // Cells, and Diggy's shows only Diggy.
                item.shownDoc = Qt.binding(() => !window.appsApart && window.isDocument(window.shownKey)
                                                  ? window.shownKey : "")
                item.apart = Qt.binding(() => window.appsApart)
                item.hosts = Qt.binding(() => window.documentHosts)
                item.shownIn = Qt.binding(() => ({ inks: window.shownIn("inks"), cells: window.shownIn("cells") }))
                item.tabChosen.connect(window.showOpen)
                item.documentAsked.connect(window.openDocument)
                item.documentLeft.connect(window.documentLeft)
                item.settingsWanted.connect(topic => window.open({ name: "Settings", view: "settings",
                                                                   topic: topic }))
                item.askWanted.connect(window.askAssistant)
                window.syncDocuments()
                item.homeClicked.connect(() => window.leave("files"))
                window.arrive("files")
            }
            onVisibleChanged: {
                if (visible && item) {
                    item.forceActiveFocus()
                    if (item.shownDoc !== "")
                        item.focusDocument()
                }
            }
            // qmllint enable missing-property
        }

        Loader {
            id: settingsLoader

            anchors.fill: parent
            active: window.hasView("settings")
            visible: window.shows("settings")
            Appearing {}
            source: "SettingsView.qml"
            // qmllint disable missing-property
            onLoaded: {
                item.homeClicked.connect(() => window.leave("settings"))
                window.arrive("settings")
            }
            onVisibleChanged: {
                if (visible && item)
                    item.forceActiveFocus()
            }
            // qmllint enable missing-property
        }

        Loader {
            id: appsLoader

            anchors.fill: parent
            active: window.hasView("apps")
            visible: window.shows("apps")
            Appearing {}
            source: "Software.qml"
            // qmllint disable missing-property
            onLoaded: {
                if (window.openedStore !== "")
                    item.tab = window.openedStore
                item.homeClicked.connect(() => window.leave("apps"))
                item.settingsClicked.connect(() => {
                    window.goHome()
                    window.open({ name: "Settings", view: "settings", topic: "Apps", block: "Installed apps" })
                })
            }
            onVisibleChanged: {
                if (visible && item)
                    item.forceActiveFocus()
            }
            // qmllint enable missing-property
        }

        Loader {
            id: wifiLoader

            anchors.fill: parent
            active: window.hasView("wifi")
            visible: window.shows("wifi")
            Appearing {}
            source: "WifiView.qml"
            // qmllint disable missing-property
            onLoaded: {
                item.homeClicked.connect(() => window.leave("wifi"))
                item.owner = Qt.binding(() => account.role === "owner")
            }
            onVisibleChanged: {
                if (visible && item)
                    item.forceActiveFocus()
            }
            // qmllint enable missing-property
        }

        Loader {
            id: ondeckLoader

            anchors.fill: parent
            active: window.hasView("ondeck")
            visible: window.shows("ondeck")
            Appearing {}
            source: "OnDeck.qml"
            // qmllint disable missing-property
            onLoaded: {
                item.homeClicked.connect(() => window.leave("ondeck"))
                item.openRequested.connect(window.openFromDeck)
            }
            onVisibleChanged: {
                if (visible && item)
                    item.forceActiveFocus()
            }
            // qmllint enable missing-property
        }

        Loader {
            id: terminalLoader

            anchors.fill: parent
            anchors.bottomMargin: autoTyping.room
            active: window.hasView("terminal")
            visible: window.shows("terminal")
            Appearing {}
            sourceComponent: TerminalView {
                command: window.openedCommand
                onHomeClicked: window.leave("terminal")
            }
        }

        Loader {
            id: mailLoader

            anchors.fill: parent
            active: window.hasView("mail")
            visible: window.shows("mail")
            Appearing {}
            source: "Emails.qml"
            // qmllint disable missing-property
            onLoaded: {
                item.embedded = window.embeddedBrowser
                item.homeClicked.connect(() => window.leave("mail"))
                item.open()
            }
            onVisibleChanged: {
                if (visible && item)
                    item.open()
            }
            // qmllint enable missing-property
        }

        Loader {
            id: squidLoader

            // The chats that are on with their notices on (Settings, Notices) also run unseen.
            readonly property bool listening: Chats.list.some(chat => Prefs[chat.key]
                                                                     && Notices.allowed(chat.key))

            anchors.fill: parent
            anchors.bottomMargin: autoTyping.room
            active: window.hasView("chat") || listening
            visible: window.shows("chat")
            Appearing {}
            source: "Squid.qml"
            // qmllint disable missing-property
            onLoaded: {
                item.embedded = window.embeddedBrowser
                item.homeClicked.connect(() => window.leave("chat"))
                item.grew.connect(window.noticeChat)
                if (visible)
                    item.open()
            }
            onVisibleChanged: {
                if (visible && item)
                    item.open()
            }
            // qmllint enable missing-property
        }
    }

    // A program from Flathub asks to open or save a file. Albatross comes in
    // front for it, and the program's window is brought back when it is answered.
    property int portalFrom: 0
    property var portalQueue: []
    property int portalShown: 0

    function portalName(appId) {
        const app = Flathub.installed.find(found => found.id === appId)
        return app ? app.name : ""
    }

    function askForFile(request) {
        if (portalShown !== 0) {
            portalQueue = portalQueue.concat([request])
            return
        }
        const front = OtherWindows.list.find(found => found.front)
        if (front && portalFrom === 0)
            portalFrom = front.id
        if (front) {
            OtherWindows.showAlbatross()
            window.requestActivate()
        }
        portalShown = request.id
        portalLoader.active = true
        portalLoader.item.begin(request, portalName(request.appId))
    }

    // The dialog was answered, or the program gave up.
    function portalDone() {
        portalShown = 0
        if (portalQueue.length > 0) {
            const next = portalQueue[0]
            portalQueue = portalQueue.slice(1)
            Qt.callLater(() => window.askForFile(next))
            return
        }
        Qt.callLater(() => {
            // Another program may have asked in the meantime.
            if (portalShown !== 0)
                return
            portalLoader.active = false
            if (portalFrom !== 0)
                OtherWindows.activate(portalFrom)
            portalFrom = 0
        })
    }

    Connections {
        target: FileChooser

        function onAsked(request) {
            window.askForFile(request)
        }

        function onWithdrawn(id) {
            if (id === window.portalShown && portalLoader.item)
                portalLoader.item.cancel()
            else
                window.portalQueue = window.portalQueue.filter(request => request.id !== id)
        }
    }

    // "Show in folder" in another program, such as the downloads in Firefox:
    // Diggy comes in front of it, in the folder of the file, with the file chosen.
    Connections {
        target: ShowInFolder

        function onAsked(path) {
            if (OtherWindows.inFront)
                window.comeForward()
            window.hideSwitcher()
            window.open({ name: "Files and folders", view: "files", path: path })
        }
    }

    Loader {
        id: portalLoader

        anchors.fill: parent
        z: 50
        active: false
        sourceComponent: PortalDialog {
            onChosen: (id, paths) => {
                FileChooser.answer(id, paths)
                window.portalDone()
            }
            onCancelled: id => {
                FileChooser.cancel(id)
                window.portalDone()
            }
        }
    }

    Switcher {
        id: switcher

        canMove: Screens.extended
        background: wallpaper.source
        onDismissed: window.closeSwitcher()
        onPicked: entry => window.goTo(entry)
        onCloseAsked: entry => window.closeEntry(entry)
        onMoveAsked: entry => window.moveEntry(entry)
    }

    PowerMenu {
        id: powerMenu

        avatar: account.currentAvatar
        // Empty when nobody is logged in, and then there is no Lock.
        name: account.currentName
        background: wallpaper.source
        onDismissed: window.closePowerMenu()
        onChosen: key => window.powerChosen(key)
    }

    // Welcome to Albatross after the first login, and What's new after an update, each
    // once (Prefs). As large as the home screen that they lie over.
    Item {
        anchors.centerIn: parent
        width: window.width / stage.scale
        height: window.height / stage.scale
        scale: stage.scale
        z: 45

        FirstSteps {
            id: firstSteps

            objectName: "welcome"
            anchors.fill: parent
            role: account.role
            onNetworkAsked: window.open({ name: "Wi-Fi", view: "wifi" })
            onRegionAsked: window.open({ name: "Settings", view: "settings", topic: "Regional settings" })
            onFinished: {
                Prefs.welcomed = true
                Prefs.seenVersion = Qt.application.version
                stage.forceActiveFocus()
            }
        }
        WhatsNew {
            id: whatsNew

            onClosed: stage.forceActiveFocus()
        }
    }

    // Home again from what Welcome to Albatross led to.
    onShownKeyChanged: {
        if (shownKey === "" && firstSteps.away)
            Qt.callLater(() => {
                if (window.shownKey === "")
                    firstSteps.goOn()
            })
    }

    // Once it has started. What is new is told only after an update, so a first login
    // notes the version and says nothing of it.
    function greet() {
        if (!Prefs.welcomed) {
            firstSteps.begin(false)
            return
        }
        const version = Qt.application.version
        const news = News.since(Prefs.seenVersion, version)
        if (Prefs.seenVersion === version)
            return
        Prefs.seenVersion = version
        if (news.length > 0)
            whatsNew.begin(news)
    }

    // The login screen ends in black (Login.qml), and Albatross comes softly out of it.
    // It takes no clicks or keys, so nothing waits for it.
    Rectangle {
        anchors.fill: parent
        z: 200
        color: "black"
        visible: opacity > 0

        NumberAnimation on opacity {
            from: 1
            to: 0
            duration: Theme.ms(600)
            easing.type: Easing.InOutQuad
        }
    }

    // The lock: in a window over all others where that can be done, as installed
    // on Linux, one for each screen; otherwise over everything in this window.
    Loader {
        anchors.fill: parent
        z: 100
        active: (OtherWindows.locked || window.unlockFading) && !OtherWindows.canCover

        sourceComponent: LockScreen {
            leaving: !OtherWindows.locked
            avatar: account.currentAvatar
            name: account.currentName
            background: wallpaper.source
            check: password => window.unlock(password)
        }
        // qmllint disable missing-property
        onLoaded: item.begin()
        // qmllint enable missing-property
    }

    Instantiator {
        active: (OtherWindows.locked || window.unlockFading) && OtherWindows.canCover
        model: Qt.application.screens

        delegate: LockWindow {
            required property var modelData
            required property int index

            leaving: !OtherWindows.locked
            screen: modelData
            // The password on the home screen, the others dark.
            main: window.homeScreenName !== "" ? modelData.name === window.homeScreenName : index === 0
            // Where its screen lies, or Qt gives it to the screen in the top left
            // corner, and one screen stays uncovered (as with the strips).
            x: modelData.virtualX
            y: modelData.virtualY
            width: modelData.width
            height: modelData.height
            avatar: account.currentAvatar
            name: account.currentName
            background: wallpaper.source
            check: password => window.unlock(password)
        }
    }

    // With Touch keyboard on, the keyboard on the screen comes by itself when a field
    // in Albatross's own window gets the keys, as on a telephone, and goes again
    // at a press beside it. The search has one of its own. It lies along the bottom, or along the top when the place
    // being written would be under it, as the apps keep their size.
    Item {
        id: autoTyping

        // In the window of Albatross's own that has the keys.
        readonly property Window host: window.frontWindow ?? window
        // As the home screen's 1280×720 surface is scaled in it.
        readonly property real unit: Math.min(host.width / 1280, host.height / 720)
        readonly property real edgeHeight: (host.height / unit - 720) / 2

        parent: host.contentItem

        // Where it writes.
        property Item field: null
        // Put away for this field by a press beside it, or Esc: it comes again
        // for the next, or when the field itself is pressed.
        property Item closedFor: null
        // A field that did not keep what is chosen when it lost the keys, and
        // now does while the keyboard is shown for it, so that Copy and ⌫ still
        // have it when the keyboard is walked with the arrows.
        property Item held: null
        // Something is chosen in the field that may be copied: not a password.
        readonly property bool chosen: field !== null && (field.selectedText ?? "") !== ""
                                       && (field.echoMode ?? TextInput.Normal) === TextInput.Normal
        readonly property bool wanted: Prefs.screenKeyboard && field !== null && field !== closedFor
        // How far down the window the line being written ends. Looked at again
        // when the cursor or the field moves.
        readonly property real written: {
            if (!field)
                return 0
            // The terminal has no cursor to ask for: its foot.
            const cursor = field.cursorRectangle ?? Qt.rect(0, field.height - 1, 0, 1)
            return field.y * 0 + field.mapToItem(null, 0, cursor.y + cursor.height).y
        }
        // Squid and the terminal write at their foot, so they are pressed together
        // above the keyboard instead, which then stays at the foot of the screen.
        readonly property bool makesRoom: {
            for (let up = field; up; up = up.parent) {
                if (up === squidLoader || up === terminalLoader)
                    return true
            }
            return false
        }
        // What the keyboard takes of the foot of the 1280×720 surface, with a gap.
        readonly property real room: makesRoom && autoLoader.item
                                     ? Math.max(0, autoLoader.height + 16 - edgeHeight) : 0
        readonly property bool high: !makesRoom
                                     && written > host.height - (autoLoader.height + 16) * unit

        function look() {
            const item = host.activeFocusItem
            // Walked with the arrows, the keyboard has the keys and writes on.
            for (let up = item; up; up = up.parent) {
                if (up === autoLoader)
                    return
            }
            const found = item && !item.ownKeyboard && Typing.kindOf(item) !== "" ? item : null
            if (found !== field) {
                autoTyping.hold(found)
                field = found
                closedFor = null
            }
        }

        // The field that was written in gets back its own way, and the new one
        // keeps what is chosen while the keyboard has the keys.
        function hold(next) {
            if (held) {
                held.persistentSelection = false
                if (!held.activeFocus)
                    held.deselect()
                held = null
            }
            if (next && next.persistentSelection === false && Prefs.screenKeyboard) {
                next.persistentSelection = true
                held = next
            }
        }

        // On Deck, with what is chosen as the suggestion, as in Inks.
        function askForDeck() {
            if (!chosen)
                return
            keyboardDeck.backTo = field
            keyboardDeck.ask(field.selectedText.replace(/\s+/g, " ").trim().substring(0, 200))
        }

        // A press beside the keyboard puts it away. Once the press has done what
        // it does: on another field, the keyboard goes on writing there.
        function pressedAt(x, y) {
            const before = field
            if (!before || choiceHandles.holds(x, y))
                return
            const board = autoLoader.item
            if (board && board.contains(board.mapFromItem(null, x, y)))
                return
            Qt.callLater(() => {
                if (field !== before)
                    return
                closedFor = before.contains(before.mapFromItem(null, x, y)) ? null : before
            })
        }

        Component.onCompleted: Typing.watch(window)

        Connections {
            target: Typing

            function onPressed(where, x, y) {
                if (where !== autoTyping.host)
                    return
                autoTyping.pressedAt(x, y)
                choiceHandles.pressedAt(x, y)
            }

            function onDoubleTapped(where, item, x, y) {
                if (where === autoTyping.host)
                    choiceHandles.begin(item, x, y)
            }
        }

        Connections {
            target: autoTyping.host

            function onActiveFocusItemChanged() {
                autoTyping.look()
            }
        }
        onHostChanged: look()

        // Select ends with the field.
        onFieldChanged: {
            if (autoLoader.item)
                autoLoader.item.choosing = false
        }

        anchors.fill: parent
        z: 55

        // What is chosen with a finger: Copy is on the keyboard when it is there.
        ChoiceHandles {
            id: choiceHandles

            anchors.fill: parent
            copyChoice: !autoLoader.item
        }

        // Made only while it is shown.
        Loader {
            id: autoLoader

            active: autoTyping.wanted
            x: (parent.width - width) / 2
            y: autoTyping.high ? 8 * autoTyping.unit : parent.height - height - 8 * autoTyping.unit
            scale: autoTyping.unit
            transformOrigin: autoTyping.high ? Item.Top : Item.Bottom

            sourceComponent: ScreenKeyboard {
                objectName: "autoKeyboard"
                kind: autoTyping.field ? Typing.kindOf(autoTyping.field) : "letters"
                layout: Prefs.keyboard || Keyboards.computer
                room: autoTyping.host.width / autoTyping.unit - 16
                width: implicitWidth
                height: implicitHeight
                onTyped: text => Typing.type(autoTyping.field, text)
                onErased: Typing.erase(autoTyping.field)
                onEntered: Typing.enter(autoTyping.field)
                // Copy, Paste and On Deck, for writing that is not only numbers.
                tools: kind === "letters"
                canCopy: autoTyping.chosen
                canPaste: autoTyping.field?.canPaste ?? false
                onCopyAsked: Typing.copy(autoTyping.field)
                onPasteAsked: Typing.paste(autoTyping.field)
                onDeckAsked: autoTyping.askForDeck()
                // Select, for writing there is, not a password.
                canChoose: (autoTyping.field?.length ?? 0) > 0
                           && (autoTyping.field?.echoMode ?? TextInput.Normal) === TextInput.Normal
                onChooseMoved: key => Typing.choose(autoTyping.field, key)
                onClosed: {
                    // Walked with the arrows, the writing gets the keys back.
                    const field = autoTyping.field
                    if (activeFocus)
                        field?.forceActiveFocus()
                    autoTyping.closedFor = field
                }
                onLeftUpwards: autoTyping.field?.forceActiveFocus()
            }
        }
    }

    // A restricted profile may only use the networks that are saved.
    Binding {
        target: Wifi
        property: "onlySaved"
        value: account.role === "restricted"
    }

    // Other programs ask for the keyboard through the window manager.
    Binding {
        target: Typing
        property: "outside"
        value: Prefs.screenKeyboard
    }
    // Over another program, the keyboard and the notices come on the screen of
    // the program in front (was later.md 35), else where Albatross is. A name, so
    // that they are made anew only when it changes, not each time the list does.
    readonly property string outsideScreenName: {
        const front = OtherWindows.list.find(found => found.front)
        const there = front ? Qt.application.screens.find(one => one.name === front.screen) : null
        return there ? there.name : window.screen ? window.screen.name : ""
    }
    readonly property var outsideScreens: window.screenWindowsMade >= 0
            ? Qt.application.screens.filter(one => one.name === outsideScreenName) : []

    // Made anew when it moves (see the strip).
    Instantiator {
        model: window.outsideScreens

        delegate: KeyboardWindow {
            required property var modelData

            screen: modelData
            // Where its screen lies, or Qt gives it to the screen in the top left
            // corner (as the strip; seen on the stick, 2026-12-29).
            x: modelData.virtualX
            y: modelData.virtualY
        }
    }

    // Above all of Albatross's own, so that it is seen also inside an app. Over
    // another program's window it is in a window of its own.
    NoticeCard {
        // In the window of Albatross's own that has the keys, as the keyboard.
        parent: autoTyping.host.contentItem
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 16
        z: 60
        scale: autoTyping.unit
        transformOrigin: Item.BottomRight
    }

    Instantiator {
        model: window.outsideScreens

        delegate: NoticeWindow {
            required property var modelData

            screen: modelData
            // As the keyboard: where its screen lies.
            x: modelData.virtualX
            y: modelData.virtualY
        }
    }

    // A notice is never highlighted, so that what one is doing keeps the keys.
    // Ctrl+Enter goes to what it is about.
    Shortcut {
        sequences: ["Ctrl+Return", "Ctrl+Enter"]
        context: Qt.ApplicationShortcut
        enabled: Notices.shown !== null && !!Notices.shown.target && window.openedView !== "terminal"
                 && !OtherWindows.locked
        onActivated: Notices.open()
    }

    // Above all of Albatross's own: it shows when the volume keys are used.
    VolumeBar {
        parent: autoTyping.host.contentItem
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 16
    }

    // Installed, the window manager takes these keys before they get here.
    Shortcut {
        sequence: "Volume Up"
        context: Qt.ApplicationShortcut
        onActivated: Sound.change("up")
    }
    Shortcut {
        sequence: "Volume Down"
        context: Qt.ApplicationShortcut
        onActivated: Sound.change("down")
    }
    Shortcut {
        sequence: "Volume Mute"
        context: Qt.ApplicationShortcut
        onActivated: Sound.change("mute")
    }

    Shortcut {
        sequences: [StandardKey.Close]
        // Also in an app's window of its own; other programs' keys never come here.
        context: Qt.ApplicationShortcut
        // In a terminal, Ctrl+W takes away a word.
        enabled: window.openedApp !== "" && window.openedView !== "terminal" && !OtherWindows.locked
        onActivated: window.requestHome()
    }
}
