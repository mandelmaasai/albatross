pragma Singleton

import QtCore

// What the user has chosen in Settings, kept in ~/.config/albatross/settings.ini.
Settings {
    location: StandardPaths.writableLocation(StandardPaths.HomeLocation)
              + "/.config/albatross/settings.ini"

    property string background: "dawn"
    property bool clock24: true
    property real holdSeconds: 1.3
    // Chat services are off until the user turns them on.
    property bool whatsapp: false
    property bool messenger: false
}
