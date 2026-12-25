.pragma library

// The topics of Settings, which the search on the home screen also looks in.
// About comes first, and Settings opens on it. "Profile" is there when somebody
// has logged in, and "Apps" and "Time and Date" not for a restricted profile.
// "Security Center" comes last, only for an owner who has logged in.
function list(loggedIn, role) {
    return ["About"].concat(loggedIn ? ["Profile"] : [])
            .concat(["Appearance", "Controls", "Bluetooth", "Time and Date", "Files and folders", "Emails", "Squid", "Apps",
                     "Notices", "Search"])
            .filter(topic => !["Apps", "Time and Date"].includes(topic) || role !== "restricted")
            .concat(loggedIn && role === "owner" ? ["Security Center"] : [])
}

// Some topics have the picture of an app.
const apps = { "Files and folders": "folders.png", "Emails": "email.svg", "Squid": "squid.png",
               "Apps": "apps.png" }

function icon(topic) {
    return apps[topic] ? "images/apps/" + apps[topic]
                       : "images/settings/" + topic.toLowerCase().replace(/ /g, "-") + ".svg"
}

// The titles of the blocks inside the topics, which the search looks for too, so that
// "Keyboards" is found under Controls. Each is as it is written on its page, and the
// ones that have the name of a topic are not here, as the topic is found already.
// "also" are other words people search with, such as "gamepad" or "patching":
// they find the block but are not shown.
const inside = [
    { name: "Profiles on this computer", topic: "Profile" },
    { name: "Background", topic: "Appearance",
      also: ["wallpaper", "desktop picture", "photo"] },
    { name: "Arrange icons", topic: "Appearance" },
    { name: "Mouse", topic: "Controls",
      also: ["touchpad", "trackpad", "cursor", "pointer", "scrolling"] },
    { name: "Keyboards", topic: "Controls",
      also: ["on-screen keyboard", "touch keyboard", "typing"] },
    { name: "Language of the keyboard", topic: "Controls" },
    { name: "Game controller", topic: "Controls",
      also: ["gamepad", "game pad", "joypad", "joystick", "controller", "xbox controller", "playstation", "ps4", "ps5", "dualshock", "dualsense", "switch pro", "8bitdo", "buttons", "play games"] },
    { name: "Paired devices", topic: "Bluetooth",
      also: ["pair", "pairing", "wireless", "connect", "headphones", "headset", "earbuds", "airpods", "speaker"] },
    { name: "Time zone", topic: "Time and Date",
      also: ["timezone", "country", "region", "regional settings", "locale", "location", "city", "where I live", "daylight saving", "summer time", "utc", "gmt"] },
    { name: "Clock", topic: "Time and Date",
      also: ["time format", "24-hour", "am/pm", "wrong time"] },
    { name: "Cloud drives", topic: "Files and folders" },
    { name: "Storage", topic: "Files and folders",
      also: ["disk", "hard drive", "space", "free space", "full"] },
    { name: "Email accounts", topic: "Emails" },
    { name: "Signature", topic: "Emails" },
    { name: "Chats", topic: "Squid" },
    { name: "App stores", topic: "Apps",
      also: ["store", "shop", "install apps", "get apps", "flathub", "debian", "debian packages",
             "steam", "valve", "games", "cloud games", "xbox", "xbox games", "xcloud", "game pass",
             "cloud gaming", "stream games"] },
    { name: "Installed apps", topic: "Apps",
      also: ["uninstall", "remove app", "delete program", "programs"] },
    { name: "This computer", topic: "About",
      also: ["memory", "ram", "processor", "cpu", "battery", "model", "specs"] },
    { name: "Updates", topic: "About",
      also: ["update", "updating", "upgrade", "upgrading", "patch", "patching", "security update", "software update", "new version", "latest version", "check for updates", "uppdate", "uppdating", "upate"] },
    { name: "Privacy", topic: "About" },
    { name: "Security overview", topic: "Security Center",
      also: ["security", "safety", "secure", "protect", "two-factor", "2fa", "mfa",
             "weak password", "password strength", "strong password", "encryption", "encrypted",
             "firewall", "ports", "incoming connections"] }
]

// Those that are on a page that is shown to this person.
function blocks(loggedIn, role) {
    const shown = list(loggedIn, role)
    return inside.filter(block => shown.includes(block.topic))
}
