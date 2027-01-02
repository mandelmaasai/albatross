pragma Singleton

import QtCore
import QtQml

// What the user has chosen in Settings, kept in ~/.config/albatross/settings.ini.
Settings {
    location: StandardPaths.writableLocation(StandardPaths.HomeLocation)
              + "/.config/albatross/settings.ini"

    // One of the backgrounds below, or "custom" for a picture of one's own, which is
    // at wallpaperFile. Each is images/background-<value>.jpg.
    property string wallpaper: "mystic"
    property string wallpaperFile: ""
    readonly property var backgrounds: [
        { label: "Mystic", value: "mystic" },
        { label: "Aurora", value: "aurora" },
        { label: "Blue mountains", value: "blue-mountains" },
        { label: "Misty", value: "misty" },
        { label: "Midnight", value: "midnight" },
        { label: "Sunrise", value: "sunrise" }
    ]
    // The background by its name today: those before 0.8.4.4 become the one closest to
    // them, and a name that is not known becomes Mystic.
    function knownBackground(name: string): string {
        const was = { dawn: "sunrise", night: "midnight", forest: "misty" }
        if (was[name])
            return was[name]
        if (name === "custom" || backgrounds.some(b => b.value === name))
            return name
        return "mystic"
    }
    Component.onCompleted: wallpaper = knownBackground(wallpaper)
    property bool clock24: true
    // The page moves as on computers before phones: a turn of the wheel towards
    // oneself, or two fingers down, takes it up. Off, it follows the fingers as on a
    // phone, which is what Albatross starts with. (Before 0.8.3 it was the other
    // way round, under the name reverseScroll, which is not read any more.)
    property bool classicScroll: false
    // The language of the keyboard, such as "se"; empty while the one that the
    // computer was set up with is used.
    property string keyboard: ""
    // Touch keyboard: a keyboard on the screen, for touch screens, which comes by itself
    // where there is something to write, in other programs too.
    property bool screenKeyboard: false
    // The languages that Inks checks the spelling in, all at once, as Hunspell's names
    // ("sv_SE,en_US"), under Settings, Regional settings (src/spelling.h).
    property string spellLanguages: "sv_SE,en_US"
    // How dates are written: "iso" (2026-12-29), "long" (29 December 2026) or "short"
    // (29/12/2026). See dates.js.
    property string dateFormat: "iso"
    // The time zone for which the suggested keyboard and spell check were turned
    // down with Not now, so that they are not suggested again for it.
    property string regionDeclined: ""
    // With the screens extended, the side of the primary screen that the external
    // one stands on: "left", "right", "above" or "below" (Settings, Display).
    property string screenPlace: "right"
    // Chat services are off until the user turns them on.
    property bool whatsapp: false
    property bool messenger: false
    property bool telegram: false
    property bool discord: false
    property bool slack: false
    property bool googlemessages: false
    property bool element: false
    // The email accounts, as [{id, name, service}], and how many have been made, so
    // that none gets the id of one that was removed. See Mails.
    property string mailAccounts: "[]"
    property int mailMade: 0
    // What mail can be ended with, the same for all the accounts.
    property string signature: ""
    // It is put in every new mail and answer by itself.
    property bool signatureNew: false
    // From when there was one account for each service. Mails takes them over.
    property bool gmail: false
    property bool outlook: false
    // Which app Diggy opens the files of an ending with, as {".drawio": "flatpak:..."}.
    property string openWith: "{}"
    // Whether Diggy shows the folders as large buttons above the files, or as rows
    // among them; and the order: "name", "nameDown", "newest", "oldest", "largest"
    // or "smallest".
    property bool folderTiles: true
    property string fileOrder: "name"
    // Cloud drives shown in Diggy, also off until added.
    property bool onedrive: false
    property bool googledrive: false
    property bool dropbox: false
    property bool protondrive: false
    // Whether the search box also asks on the internet for searches to suggest,
    // and whom: "duckduckgo" or "google".
    property bool webSearch: true
    property string searchEngine: "duckduckgo"
    // Apps from Flathub, off until the user turns it on.
    property bool flathub: false
    // Apps from Debian's own archive, also off until the user turns it on.
    property bool debian: false
    // Cloud games (Xbox games over the internet) under Apps on the home screen
    // (src/cloudgames.h).
    property bool xcloud: false
    // Google Play and the Android apps, once an owner has set up Android on the
    // computer (src/android.h). Each profile turns it on for itself.
    property bool android: false
    // The number of the profile's Android that was registered with Google, or "" if
    // none was (RegisterSheet.qml). Google Play asks for it first until then.
    property string androidRegistered: ""
    // Ask in Search and in Inks hands a question to Claude or ChatGPT, once its app
    // is installed (src/assistants.h). Each profile turns it on for itself.
    property bool askClaude: false
    property bool askChatgpt: false
    // Groups of apps on the home screen, as [{name, glyph, tint, members: [names]}].
    property string groups: "[]"
    // The packages whose apps have been put in a group, as {package: [names]}.
    property string collections: "{}"
    // The picture chosen for apps that have none of their own, as {key: {glyph, tint}}.
    property string appIcons: "{}"
    // How On Deck is shown: by section or in one list, and sorted by a column.
    property bool deckGrouped: false
    property string deckSort: ""
    property bool deckTurned: false
    // Set when the service's web page is wanted instead of Albatross's own view.
    property bool whatsappWeb: false
    property bool onedriveWeb: false
    property bool googledriveWeb: false
    property bool dropboxWeb: false
    // What may not show a notice in the corner, by the key of an email account or a
    // chat service, or "flathub" and "debian" for apps that are ready, as ["mail1"].
    property string quietNotices: "[]"
    // When Firefox starts, Debian is asked whether there is a newer one (at most
    // once an hour), and the user is asked whether to install it.
    property bool firefoxUpdates: true
    // This profile's apps from Flathub are updated by themselves, once a day
    // (Settings, About, Updates, Automatic updates), and when that was last done, in
    // milliseconds.
    property bool appsUpdate: true
    property real appsUpdatedAt: 0
    // After how many minutes without use the screen goes dark and the computer is
    // locked (Settings, Devices, Screen); 0 for never.
    property int screenSleep: 2
    // Where icons on the home screen have been moved to, as {name: [x, y]}. The
    // others have their places in the ring.
    property string iconPlaces: "{}"
    // How the icons on the home screen lie: "circle", or "rows", two rows.
    property string iconLayout: "circle"
    // What has been added and not opened yet, which says "new" on the home screen:
    // apps by their key ("flatpak:id", "debian:id") and app stores ("store:flathub",
    // "store:debian", "store:xcloud"), as ["flatpak:org.example.Game"].
    property string newApps: "[]"
    // Settings, Accessibility (and the button on the login screen, which keeps its own):
    // how much larger text and everything else is shown, in percent (src/screens.h);
    // darker words and lines; nothing seen through; nothing that moves.
    property int textSize: 100
    property bool highContrast: false
    property bool reduceTransparency: false
    property bool reduceMotion: false
    // The steps of Getting started that are done, as ["emails/read"] (GettingStarted.qml).
    property string startedSteps: "[]"
    // Welcome to Albatross has been gone through or left (FirstSteps.qml), and the
    // version whose news has been seen (WhatsNew.qml); empty before the first login.
    property bool welcomed: false
    property string seenVersion: ""
    // The apps that no longer greet with their picture when opened (Welcome.qml,
    // "Don't show this again"), as ["inks"].
    property string quietWelcomes: "[]"

    function welcomeQuiet(app) {
        try {
            const found = JSON.parse(quietWelcomes)
            return Array.isArray(found) && found.includes(app)
        } catch (error) {
            return false
        }
    }

    function quietWelcome(app) {
        if (welcomeQuiet(app))
            return
        let found = []
        try {
            found = JSON.parse(quietWelcomes)
        } catch (error) {
        }
        quietWelcomes = JSON.stringify((Array.isArray(found) ? found : []).concat([app]))
    }

    // A step of Getting started has been done, such as "emails/read".
    function stepDone(key) {
        try {
            return JSON.parse(startedSteps).includes(key)
        } catch (error) {
            return false
        }
    }

    function finishStep(key) {
        if (stepDone(key))
            return
        let found = []
        try {
            found = JSON.parse(startedSteps)
        } catch (error) {
        }
        startedSteps = JSON.stringify((Array.isArray(found) ? found : []).concat([key]))
    }

    function newKeys() {
        try {
            const found = JSON.parse(newApps)
            return Array.isArray(found) ? found : []
        } catch (error) {
            return []
        }
    }

    function markNew(key) {
        newApps = JSON.stringify(newKeys().filter(one => one !== key).concat([key]))
    }

    // Opened, or taken away: no longer new.
    function notNew(key) {
        if (newKeys().includes(key))
            newApps = JSON.stringify(newKeys().filter(one => one !== key))
    }
}
