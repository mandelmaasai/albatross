.pragma library

// The topics of Settings, which the search on the home screen also looks in.
// About comes first, and Settings opens on it. "Profile" is there when somebody
// has logged in, shown at the side by that one's name, and "Profiles", the others on
// the computer, after it for an owner. "Apps" and "AI assistants" are not for a
// restricted profile, which sees only Spell check in "Regional settings".
// "Security Control" comes last, only for an owner who has logged in.
function list(loggedIn, role) {
    return ["About"].concat(loggedIn ? ["Profile"] : [])
            .concat(loggedIn && role === "owner" ? ["Profiles"] : [])
            .concat(["Appearance", "Accessibility", "Devices", "Display", "Bluetooth", "Regional settings", "Apps",
                     "AI assistants", "Notices", "Search"])
            .filter(topic => (topic !== "Apps" && topic !== "AI assistants") || role !== "restricted")
            .concat(loggedIn && role === "owner" ? ["Security Control"] : [])
}

// Some topics have the picture of an app, and AI assistants the still first picture
// of the AI button.
const apps = { "Apps": "apps.png" }

function icon(topic) {
    if (topic === "AI assistants")
        return "images/assistants/orb.gif"
    return apps[topic] ? "images/apps/" + apps[topic]
                       : "images/settings/" + topic.toLowerCase().replace(/ /g, "-") + ".svg"
}

// The titles of the blocks inside the topics, which the search looks for too, so that
// "Keyboard" is found under Devices. Each is as it is written on its page, and the
// ones that have the name of a topic are not here, as the topic is found already.
// "also" are other words people search with, such as "gamepad" or "patching":
// they find the block but are not shown. "shows" is the block a row of a table is
// in, such as Serial number in This computer, which is brought into view for it.
const inside = [
    { name: "Background", topic: "Appearance",
      also: ["wallpaper", "desktop picture", "photo"] },
    { name: "Arrange icons", topic: "Appearance" },
    { name: "Text size", topic: "Accessibility",
      also: ["font size", "larger text", "big text", "bigger", "zoom", "magnify", "magnifier",
             "scale", "scaling", "see better", "vision"] },
    { name: "High contrast", topic: "Accessibility", shows: "Contrast and motion",
      also: ["contrast", "colours", "colors", "easier to read", "vision"] },
    { name: "Reduce transparency", topic: "Accessibility", shows: "Contrast and motion",
      also: ["transparency", "transparent", "glass", "frosted glass", "blur"] },
    { name: "Reduce motion", topic: "Accessibility", shows: "Contrast and motion",
      also: ["motion", "animation", "animations", "moving", "dizzy"] },
    { name: "Mouse", topic: "Devices",
      also: ["touchpad", "trackpad", "cursor", "pointer", "scrolling"] },
    { name: "Keyboard", topic: "Devices",
      also: ["keyboards", "on-screen keyboard", "touch keyboard", "typing", "language of the keyboard",
             "keyboard layout", "layout"] },
    { name: "Game controller", topic: "Devices",
      also: ["gamepad", "game pad", "joypad", "joystick", "controller", "xbox controller", "playstation", "ps4", "ps5", "dualshock", "dualsense", "switch pro", "8bitdo", "buttons", "play games"] },
    { name: "Screen", topic: "Devices",
      also: ["display", "monitor", "screen off", "turn off screen", "sleep", "screen saver",
             "lock screen", "lock", "power saving", "idle"] },
    { name: "External screen", topic: "Display",
      also: ["screens", "second screen", "two screens", "dual screen", "monitor", "external monitor",
             "hdmi", "tv", "projector", "mirror", "mirroring", "extend", "extended desktop",
             "duplicate", "arrange screens", "switch screen"] },
    { name: "Paired devices", topic: "Bluetooth",
      also: ["pair", "pairing", "wireless", "connect", "headphones", "headset", "earbuds", "airpods", "speaker"] },
    { name: "Time zone", topic: "Regional settings", restricted: false,
      also: ["timezone", "country", "region", "locale", "location", "city", "where I live", "daylight saving", "summer time", "utc", "gmt", "time and date"] },
    { name: "Keyboard", topic: "Regional settings", restricted: false,
      also: ["keyboard layout", "layout", "language of the keyboard", "touch keyboard", "on-screen keyboard"] },
    { name: "Spell check", topic: "Regional settings",
      also: ["spelling", "spellcheck", "spell checking", "dictionary", "dictionaries", "misspelt", "misspelled", "language", "languages", "hunspell"] },
    { name: "Clock and date", topic: "Regional settings", restricted: false,
      also: ["clock", "time format", "date format", "24-hour", "am/pm", "wrong time", "time and date", "date"] },
    { name: "Storage", topic: "About",
      also: ["disk", "hard drive", "space", "free space", "full", "disk size", "encrypt disk"] },
    { name: "App stores", topic: "Apps",
      also: ["store", "shop", "install apps", "get apps", "flathub", "debian", "debian packages",
             "steam", "valve", "games", "cloud games", "xbox", "xbox games", "xcloud", "game pass",
             "cloud gaming", "stream games", "google play", "play store", "android", "android apps",
             "waydroid"] },
    { name: "Claude and ChatGPT", topic: "AI assistants",
      also: ["ai", "artificial intelligence", "claude", "chatgpt", "chat gpt", "gpt", "openai", "anthropic",
             "assistant", "chatbot", "chat bot", "ask", "ask ai", "copilot", "llm"] },
    { name: "Installed apps", topic: "Apps",
      also: ["uninstall", "remove app", "delete program", "programs"] },
    { name: "This computer", topic: "About",
      also: ["battery", "model", "specs", "hardware", "about this computer"] },
    { name: "Name", topic: "About", shows: "This computer",
      also: ["computer name", "name of the computer", "hostname", "host name"] },
    { name: "OS", topic: "About", shows: "This computer",
      also: ["operating system", "system version", "albatross version", "version of albatross"] },
    { name: "Serial number", topic: "About", shows: "This computer",
      also: ["serial", "service tag"] },
    { name: "Memory", topic: "About", shows: "This computer",
      also: ["ram", "working memory"] },
    { name: "Processor", topic: "About", shows: "This computer",
      also: ["cpu", "chip"] },
    { name: "Updates", topic: "About",
      also: ["update", "updating", "upgrade", "upgrading", "patch", "patching", "security update", "software update", "new version", "latest version", "check for updates", "automatic updates", "auto update", "update automatically", "what's new", "news", "uppdate", "uppdating", "upate"] },
    { name: "Security overview", topic: "Security Control",
      also: ["security", "safety", "secure", "protect", "two-factor", "2fa", "mfa",
             "weak password", "password strength", "strong password", "encryption", "encrypted",
             "security center", "security control"] },
    { name: "Privacy summary", topic: "Security Control",
      also: ["privacy", "data", "tracking", "collects", "collected", "what companies know"] },
    { name: "Firewall", topic: "Security Control",
      also: ["firewall", "port", "ports", "open port", "incoming connections", "outgoing",
             "incoming", "ssh", "nftables", "iptables"] }
]

// Those that are on a page that is shown to this person. "restricted: false" are
// not shown to a restricted profile.
function blocks(loggedIn, role) {
    const shown = list(loggedIn, role)
    return inside.filter(block => shown.includes(block.topic)
                         && (role !== "restricted" || block.restricted !== false))
}
