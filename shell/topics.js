.pragma library

// The topics of Settings, which the search on the home screen also looks in.
// About comes first, and Settings opens on it. "Profile" is there when somebody
// has logged in, and "Apps" and "Time and Date" not for a restricted profile.
function list(loggedIn, role) {
    return ["About"].concat(loggedIn ? ["Profile"] : [])
            .concat(["Appearance", "Controls", "Bluetooth", "Time and Date", "Files and folders", "Emails", "Squid", "Apps",
                     "Notices", "Search"])
            .filter(topic => !["Apps", "Time and Date"].includes(topic) || role !== "restricted")
}

// Some topics have the picture of an app.
const apps = { "Files and folders": "folders.png", "Emails": "email.svg", "Squid": "squid.png",
               "Apps": "software.svg" }

function icon(topic) {
    return apps[topic] ? "images/apps/" + apps[topic]
                       : "images/settings/" + topic.toLowerCase().replace(/ /g, "-") + ".svg"
}

// The titles of the blocks inside the topics, which the search looks for too, so that
// "Keyboards" is found under Controls. Each is as it is written on its page, and the
// ones that have the name of a topic are not here, as the topic is found already.
const inside = [
    { name: "Profiles on this computer", topic: "Profile" },
    { name: "Background", topic: "Appearance" },
    { name: "Arrange icons", topic: "Appearance" },
    { name: "Mouse", topic: "Controls" },
    { name: "Keyboards", topic: "Controls" },
    { name: "Language of the keyboard", topic: "Controls" },
    { name: "Game controller", topic: "Controls" },
    { name: "Paired devices", topic: "Bluetooth" },
    { name: "Time zone", topic: "Time and Date" },
    { name: "Clock", topic: "Time and Date" },
    { name: "Cloud drives", topic: "Files and folders" },
    { name: "Storage", topic: "Files and folders" },
    { name: "Email accounts", topic: "Emails" },
    { name: "Signature", topic: "Emails" },
    { name: "Chats", topic: "Squid" },
    { name: "Flathub", topic: "Apps" },
    { name: "Debian packages", topic: "Apps" },
    { name: "Xbox Cloud Gaming", topic: "Apps" },
    { name: "Installed apps", topic: "Apps" },
    { name: "This computer", topic: "About" },
    { name: "Updates", topic: "About" },
    { name: "Privacy", topic: "About" }
]

// Those that are on a page that is shown to this person.
function blocks(loggedIn, role) {
    const shown = list(loggedIn, role)
    return inside.filter(block => shown.includes(block.topic))
}
