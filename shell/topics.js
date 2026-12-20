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
