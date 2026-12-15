.pragma library

// The apps in the ring, clockwise from the top. Settings is not among them: it
// has a place of its own by the bird.
const list = [
    { name: "Web", icon: "duckduckgo.png", view: "web", url: "https://duckduckgo.com/" },
    // The bird has no disc of its own, so it is drawn a little larger.
    { name: "Robin Email", icon: "robin.png", size: 80, view: "mail" },
    { name: "Squid", icon: "squid.svg", view: "chat" },
    { name: "Music", icon: "music.svg" },
    { name: "On Deck", icon: "ondeck.svg", view: "ondeck" },
    { name: "Tick Tock", icon: "clock" },
    { name: "Video", icon: "video.svg" },
    { name: "Diggy", icon: "diggy.svg", view: "files" },
    { name: "Terminal", icon: "terminal.svg", view: "terminal" },
    { name: "Inks", icon: "inks.svg", view: "inks", recent: true, endings: [".docx", ".html"],
      fileIcon: "documents.svg", newLabel: "New document" },
    { name: "Cells", icon: "cells.svg", view: "cells", recent: true, endings: [".xlsx", ".csv"],
      fileIcon: "cells.svg", newLabel: "New spreadsheet" },
    // Only there when "needs" is turned on in Settings.
    { name: "Apps", icon: "software.svg", view: "apps", needs: "flathub" }
]
