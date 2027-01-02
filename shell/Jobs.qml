pragma Singleton

import QtQuick
import "assistants.js" as AssistantList

// What is being added, removed, updated or started, for whoever shows it: the
// ring, the notice and the buttons. A percent of -1 means it is not known. Each
// app has a key, "flatpak:id" or "debian:id".
Item {
    id: jobs

    // Apps being added or removed: {key, id, name, picture, source, removing}.
    // One of Debian's only once the password has been accepted. Without the
    // percent, so that the home screen is not made anew at every step.
    readonly property var working: {
        const result = []
        if (Flathub.working !== "")
            result.push({ key: "flatpak:" + Flathub.working, id: Flathub.working,
                          name: Flathub.workingName, picture: Flathub.workingIcon,
                          source: "flathub", removing: Flathub.removing })
        if (Packages.begun)
            result.push({ key: "debian:" + Packages.working, id: Packages.working,
                          name: Packages.workingName, picture: Packages.workingIcon,
                          source: "debian", removing: Packages.removing })
        // Android, set up or removed for the whole computer as Google Play.
        if (Android.begun)
            result.push({ key: jobs.androidKey, id: "android", name: "Google Play",
                          picture: "images/settings/google-play.svg",
                          source: "android", removing: Android.working === "remove" })
        // Claude or ChatGPT, whose app is then among Debian's.
        if (Assistants.begun) {
            const one = AssistantList.find(Assistants.working)
            result.push({ key: "debian:" + one.package, id: one.package, name: one.name,
                          picture: one.picture, source: "assistants", assistant: one.key,
                          removing: Assistants.removing })
        }
        return result
    }
    // Apps waiting for their turn to be added, after what is being done in their store:
    // {key, id, name, picture, source}.
    readonly property var queued: Flathub.queued.map(app => ({
            key: "flatpak:" + app.id, id: app.id, name: app.name, picture: app.icon, source: "flathub" }))
        .concat(Packages.queued.map(app => ({
            key: "debian:" + app.id, id: app.id, name: app.name, picture: app.icon, source: "debian" })))
    readonly property string androidKey: "android:com.android.vending"
    // Those that could not be added, kept until tried again or taken away.
    property var failed: []
    // Those that were started and have no window yet: {key, name, windows, since, told}.
    property var starting: []
    // Something is being changed that shutting down would cut off.
    readonly property bool updating: Updater.state === "installing"
    readonly property bool updatingFirefox: Updater.firefoxState === "installing"
    readonly property bool busy: updating || updatingFirefox || working.length > 0

    // The icons of the home screen for apps that are not there yet.
    readonly property var placeholders: working
            .filter(job => !job.removing)
            .concat(queued)
            .concat(failed)
            .filter(job => !installed(job.key))
            .map(job => ({ name: job.name, job: job.key, pending: true, icon: "software.svg",
                           picture: RoundIcons.of(job.picture) }))

    // After this long without a window it is said that it takes a while, and
    // after much longer it is not waited for any more.
    property int slowAfter: 8000
    property int patience: 180000

    // Said for a moment in the corner, by Notices. What is said about an app
    // from Flathub or Debian can be turned off there, but not what went wrong.
    function say(text, wrong, extra) {
        Notices.post(Object.assign({ source: "", text: text, failure: wrong }, extra ?? {}))
    }

    function installed(key) {
        return Flathub.installed.some(app => "flatpak:" + app.id === key)
               || Packages.installed.some(app => "debian:" + app.id === key)
               || (key === androidKey && Android.ready)
    }

    function failedJob(key) {
        return failed.find(job => job.key === key) ?? null
    }

    function forget(key) {
        failed = failed.filter(job => job.key !== key)
    }

    // What is being done with the app: {kind, percent}, where kind is "install",
    // "remove", "queued", "start" or "failed". Null if nothing is.
    function doing(key) {
        if (!key)
            return null
        const work = working.find(job => job.key === key)
        if (work)
            return { kind: work.removing ? "remove" : "install",
                     percent: work.source === "flathub" ? Flathub.percent
                              : work.source === "android" ? Android.percent
                              : work.source === "assistants" ? Assistants.percent : Packages.percent }
        if (queued.some(job => job.key === key))
            return { kind: "queued", percent: -1 }
        if (failedJob(key))
            return { kind: "failed", percent: -1 }
        return starting.some(job => job.key === key) ? { kind: "start", percent: -1 } : null
    }

    // The same for an icon of the ring, which can be a group, or Apps with Steam
    // among its small icons.
    function doingWith(app) {
        const one = busyOne(app)
        return one ? doingWithOne(one) : null
    }

    // The app in it that something is done with, or null.
    function busyOne(app) {
        if (!app)
            return null
        const inside = app.members ?? app.stores
        if (!inside)
            return doingWithOne(app) ? app : null
        return inside.find(member => doingWithOne(member) !== null) ?? null
    }

    // The browser is Web in the ring, and is updated by itself.
    function doingWithOne(app) {
        if (app.view === "web" && updatingFirefox)
            return { kind: "update", percent: Updater.percent }
        return doing(app.job)
    }

    // What is written by the bird for an icon that something is done with.
    function label(app) {
        const now = doingWith(app)
        if (!now)
            return ""
        // Said of the app in a group, or of Steam under Apps.
        app = busyOne(app)
        const name = now.kind === "update" ? "Firefox"
                     : app.name.length > 18 ? app.name.slice(0, 17) + "…" : app.name
        if (now.kind === "failed")
            return name + " was not added"
        if (now.kind === "queued")
            return "Queued: " + name
        const verb = now.kind === "install" ? "Adding " : now.kind === "remove" ? "Removing "
                     : now.kind === "update" ? "Updating " : "Starting "
        return verb + name + (now.percent >= 0 ? " · " + now.percent + "%" : "…")
    }

    function ended(key, id, name, picture, source, removed, ok) {
        forget(key)
        const about = { picture: RoundIcons.of(picture) || "images/apps/software.svg" }
        if (ok && removed) {
            Prefs.notNew(key)
            say(name + " is removed.", false, Object.assign({ source: source }, about))
        } else if (ok) {
            Prefs.markNew(key)
            // A click goes to Apps, where it is among those that are installed.
            say(name + " is ready.", false,
                Object.assign({ source: source, target: { kind: "apps" } }, about))
        } else if (removed) {
            say(name + " could not be removed.", true)
        } else {
            failed = failed.concat([{ key: key, id: id, name: name, picture: picture,
                                      source: source }])
            say(name + " could not be added.", true)
        }
    }

    function started(key) {
        // Opened once, from wherever: no longer new on the home screen.
        Prefs.notNew(key)
        const app = Flathub.installed.find(found => "flatpak:" + found.id === key)
                    ?? Packages.installed.find(found => "debian:" + found.id === key)
        // One that has a window already is only brought forward. Some, such as
        // Steam, call their windows by the last part of their id.
        const names = app ? [app.id.toLowerCase(), app.id.split(".").pop().toLowerCase()] : []
        if (!app || OtherWindows.list.some(found => names.includes(found.appId.toLowerCase())))
            return
        starting = starting.filter(job => job.key !== key).concat([{
            key: key, name: app.name, windows: OtherWindows.list.map(found => found.id),
            since: Date.now(), told: false }])
    }

    // An Android app that was opened, until its window comes. Android may have to
    // start first, which takes a while.
    function startedAndroid(id) {
        const key = "android:" + id
        Prefs.notNew(key)
        const app = Android.apps.find(found => found.id === id)
        const name = id === "com.android.vending" ? "Google Play" : app ? app.name : id
        if (OtherWindows.list.some(found => found.appId.toLowerCase() === "waydroid." + id.toLowerCase()))
            return
        starting = starting.filter(job => job.key !== key).concat([{
            key: key, name: name, windows: OtherWindows.list.map(found => found.id),
            since: Date.now(), told: false }])
    }

    // What is queued anew is no longer what failed.
    onQueuedChanged: {
        for (const job of queued) {
            if (failedJob(job.key))
                forget(job.key)
        }
    }
    // What is being worked on anew is no longer what failed.
    onWorkingChanged: {
        for (const job of working) {
            if (failedJob(job.key))
                forget(job.key)
            if (job.removing)
                starting = starting.filter(one => one.key !== job.key)
        }
    }

    Connections {
        target: Flathub

        function onFinished(id, name, icon, removed, ok) {
            jobs.ended("flatpak:" + id, id, name, icon, "flathub", removed, ok)
        }

        function onOpened(id) {
            jobs.started("flatpak:" + id)
        }
    }

    Connections {
        target: Packages

        function onFinished(id, name, icon, removed, ok) {
            jobs.ended("debian:" + id, id, name, icon, "debian", removed, ok)
        }

        function onOpened(name) {
            jobs.started("debian:" + name)
        }
    }

    Connections {
        target: Android

        function onFinished(removed, ok) {
            // Set up by this profile, an owner: turned on for them at once. Its first
            // press asks to register with Google, as Android is new.
            if (ok && !removed)
                Prefs.android = true
            // A new Android, or none: it has to be registered again.
            if (ok)
                Prefs.androidRegistered = ""
            jobs.ended(jobs.androidKey, "android", "Google Play", "images/settings/google-play.svg",
                       "android", removed, ok)
        }

        function onOpened(id) {
            jobs.startedAndroid(id)
        }

        // A profile removed its own Android.
        function onCleared(ok) {
            Notices.post({ source: "", title: "Google Play", picture: "images/settings/google-play.svg",
                           text: ok ? "Your apps and Google account in it are removed."
                                    : Android.problem || "Your Google Play could not be removed." })
        }
    }

    Connections {
        target: Assistants

        function onFinished(key, removed, ok) {
            const one = AssistantList.find(key)
            jobs.ended("debian:" + one.package, one.package, one.name, one.picture, "assistants",
                       removed, ok)
            if (!ok && !removed)
                jobs.failed = jobs.failed.map(job => job.key === "debian:" + one.package
                                              ? Object.assign({ assistant: key }, job) : job)
        }
    }

    Connections {
        target: Updater

        function onFinishedInstalling(ok) {
            jobs.say(ok ? jobs.updatedText() : "The update did not work.", !ok,
                     { target: { kind: "settings", topic: "About" } })
        }

        function onFirefoxInstalled(ok) {
            jobs.say(ok ? "Firefox is updated." : "Firefox could not be updated.", !ok,
                     { picture: "images/apps/firefox.png",
                       target: ok ? { kind: "front" } : { kind: "settings", topic: "About" } })
        }
    }

    // Names as they are said: "Drawio", "Drawio and GIMP", "Drawio, GIMP and Krita",
    // or for more "your apps".
    function namesOf(list) {
        return list.length === 0 ? ""
             : list.length === 1 ? list[0]
             : list.length <= 3 ? list.slice(0, -1).join(", ") + " and " + list[list.length - 1]
             : "your apps"
    }

    // What is said when the updates are installed.
    function updatedText() {
        const albatross = Updater.installedAlbatross
        if (Updater.restart && Updater.installedDebian)
            return (albatross ? "Albatross " + Updater.version + " and Debian's updates are"
                              : "Debian's updates are")
                   + " installed. Restart the computer to use them."
        if (albatross)
            return "Albatross " + Updater.version + " is installed. Log in again to use it."
        if (!Updater.installedDebian && Updater.installedFlathub) {
            const named = namesOf(Updater.flathubApps)
            return named === "" || named === "your apps" ? "Your apps are updated."
                 : named + (Updater.flathubApps.length === 1 ? " is updated." : " are updated.")
        }
        return "Debian's updates are installed."
               + (Updater.firefox !== "" ? " Close Firefox and open it again to use the new one." : "")
    }

    // A window that was not there before, or one that comes to the front, is
    // taken to be the one waited for: what a program calls itself is not always
    // what it was started as.
    Connections {
        target: OtherWindows

        function onListChanged() {
            const still = jobs.starting.filter(job => OtherWindows.list.every(
                    found => !found.front && job.windows.includes(found.id)))
            if (still.length !== jobs.starting.length)
                jobs.starting = still
        }
    }

    Timer {
        interval: Math.min(1000, jobs.slowAfter)
        running: jobs.starting.length > 0
        repeat: true
        onTriggered: {
            const now = Date.now()
            for (const job of jobs.starting) {
                if (!job.told && now - job.since >= jobs.slowAfter) {
                    job.told = true
                    jobs.say(job.name + " is still starting. The first time can take a while.",
                             false)
                }
            }
            const still = jobs.starting.filter(job => now - job.since < jobs.patience)
            if (still.length !== jobs.starting.length)
                jobs.starting = still
        }
    }
}
