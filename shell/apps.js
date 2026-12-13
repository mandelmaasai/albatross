.pragma library

// The apps in the ring, clockwise from the top.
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
    { name: "Terminal", icon: "terminal.svg" },
    { name: "Inks", icon: "inks.svg", view: "inks", recent: true, ending: ".html",
      fileIcon: "documents.svg", newLabel: "New document" },
    { name: "Cells", icon: "cells.svg", view: "cells", recent: true, ending: ".csv",
      fileIcon: "cells.svg", newLabel: "New spreadsheet" },
    { name: "Apps", icon: "software.svg" },
    { name: "Settings", icon: "settings.svg", view: "settings" }
]
