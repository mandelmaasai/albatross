.pragma library

// The page of Web in the ring. Firefox is only sent it when it cannot be started on
// its own (Main.open): otherwise it opens with the tabs it had.
const webHome = "https://duckduckgo.com/"

// The apps in the ring, clockwise from the top. Settings is not among them: it
// has a place of its own by the bird.
const list = [
    { name: "Web", icon: "firefox.png", view: "web", url: webHome },
    { name: "Emails", icon: "email.svg", view: "mail" },
    { name: "Squid", icon: "squid.png", view: "chat" },
    { name: "On Deck", icon: "ondeck.svg", view: "ondeck" },
    { name: "Tick Tock", icon: "clock" },
    { name: "Files and folders", icon: "folders.png", view: "files" },
    { name: "Terminal", icon: "terminal.svg", view: "terminal" },
    { name: "Inks", icon: "inks.svg", view: "inks", recent: true, endings: [".docx", ".html", ".txt"],
      fileIcon: "documents.svg", newLabel: "New document" },
    { name: "Cells", icon: "cells.svg", view: "cells", recent: true, endings: [".xlsx", ".csv"],
      fileIcon: "cells.svg", newLabel: "New spreadsheet" },
    // The stores, Steam and Cloud games in small icons around it, and only
    // there when one of them is (Main.qml, storesOn).
    { name: "Apps", icon: "software.svg", view: "apps" }
]
