pragma Singleton

import QtCore

// What the user has chosen in Settings, kept in ~/.config/albatross/settings.ini.
Settings {
    location: StandardPaths.writableLocation(StandardPaths.HomeLocation)
              + "/.config/albatross/settings.ini"

    // "aurora" and the others that Albatross has, or "custom" for a picture of one's own,
    // which is at wallpaperFile.
    property string wallpaper: "aurora"
    property string wallpaperFile: ""
    property bool clock24: true
    // The page moves as on computers before phones: a turn of the wheel towards
    // oneself, or two fingers down, takes it up. Off, it follows the fingers as on a
    // phone, which is what Albatross starts with. (Before 0.8.3 it was the other
    // way round, under the name reverseScroll, which is not read any more.)
    property bool classicScroll: false
    // The language of the keyboard, such as "se"; empty while the one that the
    // computer was set up with is used.
    property string keyboard: ""
    // A keyboard can be shown on the screen, for touch screens.
    property bool screenKeyboard: false
    // It comes by itself where there is something to write, in other programs too.
    property bool autoKeyboard: false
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
    // From when there was one account for each service. Mails takes them over.
    property bool gmail: false
    property bool outlook: false
    // Which app Diggy opens the files of an ending with, as {".drawio": "flatpak:..."}.
    property string openWith: "{}"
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
    // Cloud games (Xbox games over the internet) under Apps on the home screen. It
    // does nothing yet.
    property bool xcloud: false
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
    // Keeps the chats running to show new messages on the home screen. That
    // costs memory, so it can be turned off.
    property bool showUnread: true
    // What may not show a notice in the corner, by the key of an email account or a
    // chat service, or "flathub" and "debian" for apps that are ready, as ["mail1"].
    property string quietNotices: "[]"
    // When Firefox starts, Debian is asked whether there is a newer one (at most
    // once an hour), and the user is asked whether to install it.
    property bool firefoxUpdates: true
    // Where icons on the home screen have been moved to, as {name: [x, y]}. The
    // others have their places in the ring.
    property string iconPlaces: "{}"
    // How the icons on the home screen lie: "circle", or "rows", two rows.
    property string iconLayout: "circle"
}
