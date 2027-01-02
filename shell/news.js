.pragma library

// What is new in each version, the newest first, for What's new after an update
// (WhatsNew.qml). Only what one notices. A new version's news is added here before it
// is made; a version without any shows nothing.
const list = [
    { version: "0.8.5", items: [
        { title: "AI assistants", icon: "images/assistants/orb.gif",
          text: "Claude and ChatGPT, from the round button between the volume and Settings. Ask them in Search, or about chosen text in Inks. An owner installs them." },
        { title: "New in Files and folders", icon: "images/apps/folders.png",
          text: "Tick the circles to move or remove several at once. The list stays where you are, and Remove forever is beside what it removes." }
    ] },
    { version: "0.8.4.4", items: [
        { title: "Accessibility", icon: "images/settings/accessibility.svg",
          text: "Larger text, high contrast, and less transparency and motion. The last three are at the sign-in screen too." },
        { title: "Help in every app", icon: "images/help.svg",
          text: "The ? has a shorter user guide with moving pictures, the app's keyboard shortcuts, and a tour of Emails, Files and folders and Settings." },
        { title: "New backgrounds", icon: "images/settings/appearance.svg",
          text: "Six to choose from, in Settings, Appearance." },
        { title: "Google Play", icon: "images/settings/google-play.svg",
          text: "Android apps and games, each in a window of its own. An owner installs it in Settings, Apps." }
    ] }
]

// -1, 0 or 1, as "0.8.4.3" comes before "0.8.4.4". What is not a number counts as 0.
function compare(a, b) {
    const left = String(a).split(".")
    const right = String(b).split(".")
    for (let i = 0; i < Math.max(left.length, right.length); ++i) {
        const difference = (parseInt(left[i]) || 0) - (parseInt(right[i]) || 0)
        if (difference !== 0)
            return Math.sign(difference)
    }
    return 0
}

// The news after the version that was seen, up to the one that runs.
function since(seen, current) {
    return list.filter(entry => compare(entry.version, seen) > 0 && compare(entry.version, current) <= 0)
}
