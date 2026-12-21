.pragma library

// The topics of Settings, which the search on the home screen also looks in.
// "Profile" is there when somebody has logged in, and "App stores" not for a
// restricted profile.
function list(loggedIn, role) {
    return (loggedIn ? ["Profile"] : [])
            .concat(["About", "Appearance", "Controls", "Diggy", "Emails", "Squid", "App stores",
                     "Notices", "Search", "Privacy"])
            .filter(topic => topic !== "App stores" || role !== "restricted")
}

// Some topics have the picture of an app.
const apps = { "Diggy": "diggy", "Emails": "email", "Squid": "squid", "App stores": "software" }

function icon(topic) {
    return apps[topic] ? "images/apps/" + apps[topic] + ".svg"
                       : "images/settings/" + topic.toLowerCase() + ".svg"
}

// The titles of the blocks inside the topics, which the search looks for too, so that
// "Keyboards" is found under Controls. Each is as it is written on its page, and the
// ones that have the name of a topic are not here, as the topic is found already.
const inside = [
    { name: "Your profile", topic: "Profile" },
    { name: "Profiles on this computer", topic: "Profile" },
    { name: "Background", topic: "Appearance" },
    { name: "Clock", topic: "Appearance" },
    { name: "Home screen", topic: "Appearance" },
    { name: "Mouse", topic: "Controls" },
    { name: "Keyboards", topic: "Controls" },
    { name: "Language of the keyboard", topic: "Controls" },
    { name: "Cloud drives", topic: "Diggy" },
    { name: "Storage", topic: "Diggy" },
    { name: "Email accounts", topic: "Emails" },
    { name: "Signature", topic: "Emails" },
    { name: "Chats", topic: "Squid" },
    { name: "Flathub", topic: "App stores" },
    { name: "Debian packages", topic: "App stores" },
    { name: "What connects to the internet", topic: "Privacy" },
    { name: "Updates", topic: "About" }
]

// Those that are on a page that is shown to this person.
function blocks(loggedIn, role) {
    const shown = list(loggedIn, role)
    return inside.filter(block => shown.includes(block.topic))
}
