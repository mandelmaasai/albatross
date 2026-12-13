pragma Singleton

import QtCore

// What the user has chosen in Settings, kept in ~/.config/albatross/settings.ini.
Settings {
    location: StandardPaths.writableLocation(StandardPaths.HomeLocation)
              + "/.config/albatross/settings.ini"

    property string wallpaper: "aurora"
    property bool clock24: true
    property real holdSeconds: 1.3
    // Chat services are off until the user turns them on.
    property bool whatsapp: false
    property bool messenger: false
    property bool telegram: false
    property bool discord: false
    property bool slack: false
    property bool googlemessages: false
    property bool element: false
    // Mail services in Robin Email, off until added.
    property bool gmail: false
    property bool outlook: false
    property bool protonmail: false
    property bool icloudmail: false
    property bool yahoomail: false
    // Where the Outlook inbox turned up after signing in.
    property string outlookAddress: ""
    // Cloud drives shown in Diggy, also off until added.
    property bool onedrive: false
    property bool googledrive: false
    property bool dropbox: false
    property bool protondrive: false
    // Keeps the chats running to show new messages on the home screen. Off by
    // default, as that costs memory.
    property bool notices: false
}
