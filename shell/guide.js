.pragma library

// The user guide (GuideSheet.qml): a chapter for each app and for what every app has in
// common. It comes with Albatross and is read without a network. Written to the rules
// for the interface's language in CLAUDE.md: what something is and what one can do with
// it, in few words. When an app changes, its chapter changes with it.
const chapters = [
    { key: "home", title: "Home screen", icon: "images/settings/home.svg", parts: [
        { title: "Your apps", text: "The icons around the bird are your apps. Choose one to open it. Some open smaller icons around themselves first, such as your recent documents." },
        { title: "Search", text: "The box at the top finds apps, files and settings, and can search the internet. Space opens it from the home screen." },
        { title: "Move and group icons", text: "Hold an icon, then move it where you want it. Put one icon on another to make a group. To put them all back, go to Settings, Appearance, Arrange icons." },
        { title: "By the bird", text: "Here are the volume, the network, Settings and the power button, where you lock, sign out, restart or shut down." }
    ] },
    { key: "around", title: "Getting around", icon: "images/settings/devices.svg", parts: [
        { title: "Go back", text: "Hold the albatross at the top left, or hold Esc, until the circle closes. Let go early to stay." },
        { title: "Switch apps", text: "The button beside the albatross shows your open apps. So does Alt+Tab, or the middle button of a game controller." },
        { title: "Keyboard", text: "The arrows move between things, and the one with a thick ring is chosen with Enter. Each app lists its keys under ?, Keyboard shortcuts." },
        { title: "Touch", text: "Press to choose, drag to scroll, and hold for more choices. A keyboard on the screen can be turned on in Settings, Devices, Keyboard." },
        { title: "Game controller", text: "Connect it with a cable or Bluetooth. The left stick moves, and Settings, Devices shows what the buttons do." }
    ] },
    { key: "files", title: "Files and folders", icon: "images/apps/folders.png", app: "Files and folders", parts: [
        { title: "Find your way", text: "The left side has the computer, your cloud drives, On Deck and your folders. The middle shows what is in the chosen folder." },
        { title: "Create", text: "Create makes a new folder, or a document in Inks or Cells." },
        { title: "Move and rename", text: "Choose a file to see it, and to rename, move or remove it. You can also drag it to another folder." },
        { title: "Removed files", text: "What you remove goes to the trash, at the bottom left. Put back returns it, and Empty removes everything there for good." },
        { title: "Cloud drives", text: "Add a drive with Add account… under the gear. Its files are opened from the drive, so you need a network." }
    ] },
    { key: "inks", title: "Inks", icon: "images/apps/inks.png", app: "Inks", parts: [
        { title: "Write", text: "A word processor for letters, notes and reports. Your writing is saved automatically." },
        { title: "Titles", text: "Title 1 to 4 make headings, which are listed in the table of contents at the side. Press one there to go to it." },
        { title: "Pictures and tables", text: "Add them from the buttons at the top, and drag them into place. Tables can calculate, as in Cells." },
        { title: "Spelling", text: "Words that may be misspelt have a wavy line. Right-click or hold one for suggestions. Languages are in Settings, Regional settings." },
        { title: "Kinds of file", text: "The pencil changes the name and the kind of file: Word document (DOCX) or plain text (TXT)." }
    ] },
    { key: "cells", title: "Cells", icon: "images/apps/cells.png", app: "Cells", parts: [
        { title: "Calculate", text: "Write a number or text in a cell. Start with = to calculate, as in =A1+A2. Your work is saved automatically." },
        { title: "Functions", text: "fx lists functions such as SUM, AVERAGE and IF, and helps you fill them in." },
        { title: "Formatting", text: "Choose cells, then a font, size, colour or alignment from the buttons at the top." },
        { title: "Kinds of file", text: "Excel workbooks (XLSX) keep the formatting. CSV files keep only what the cells hold." }
    ] },
    { key: "emails", title: "Emails", icon: "images/apps/email.png", app: "Emails", parts: [
        { title: "Accounts", text: "Add up to five with Add account… under the gear: Gmail, Outlook, iCloud Mail or Yahoo Mail. Each has a tab." },
        { title: "Read and write", text: "Choose an email to read it. New writes one, and Reply answers the one you are reading. Attach adds files." },
        { title: "Signature", text: "Write it under the gear. It can be added to every new email." },
        { title: "Star or flag", text: "An email you star or flag appears in On Deck. Tick it off there, and the star or flag goes away." }
    ] },
    { key: "squid", title: "Squid", icon: "images/apps/squid.png", app: "Squid", parts: [
        { title: "Your chats", text: "WhatsApp, Messenger, Telegram and more in one place. Add one with Add account… under the gear; each has a tab." },
        { title: "Write", text: "WhatsApp is shown by Albatross: write at the bottom, and press Enter to send. The other chats show their own page." },
        { title: "Notices", text: "Settings, Notices decides which chats may tell you about new messages." }
    ] },
    { key: "ondeck", title: "On Deck", icon: "images/apps/ondeck.png", app: "On Deck", parts: [
        { title: "Your tasks", text: "One list for what you want to deal with. New adds a task or a category. Open a task to change its date, category or progress." },
        { title: "From other apps", text: "On Deck in Files and folders, Inks and Squid adds a file, a passage or a message. Starred and flagged email comes by itself." },
        { title: "Done", text: "Tick off a task and it moves to Complete. Clear complete empties that list." }
    ] },
    { key: "apps", title: "More apps", icon: "images/apps/apps.png", parts: [
        { title: "App stores", text: "Settings, Apps has the stores, each off until you turn it on. Turned on, they are found under Apps on the home screen." },
        { title: "Remove an app", text: "Settings, Apps lists what is installed, with Remove beside it." },
        { title: "Who can add apps", text: "Some apps need an owner's password. A restricted profile has only the apps that come with Albatross." }
    ] },
    { key: "settings", title: "Settings", icon: "images/gear.svg", app: "Settings", parts: [
        { title: "Topics", text: "Choose a topic at the left. Under it are the parts of its page." },
        { title: "Updates", text: "Settings, About shows whether there is anything new. Automatic updates installs it for you." },
        { title: "Profiles", text: "Everyone can have a profile of their own, with their own files, apps and password. An owner adds them under Profiles." }
    ] },
    { key: "accessibility", title: "Accessibility", icon: "images/settings/accessibility.svg", parts: [
        { title: "See better", text: "Settings, Accessibility has larger text, high contrast and solid surfaces." },
        { title: "Less movement", text: "Reduce motion makes windows and notices appear at once." },
        { title: "Before you sign in", text: "The round button at the bottom right of the sign-in screen has contrast, transparency and motion for that screen." }
    ] },
    { key: "privacy", title: "Privacy and security", icon: "images/settings/privacy.svg", parts: [
        { title: "What Albatross sends", text: "Albatross collects nothing about you or how you use it." },
        { title: "What others collect", text: "Chats, email, cloud drives and app stores belong to other companies. Before you add one, Albatross shows what the company collects." },
        { title: "Security Control", text: "An owner finds it last in Settings: what can be made safer, the firewall, and a summary of privacy." }
    ] }
]

// The chapter of an app, or the first.
function chapterOf(app) {
    return Math.max(0, chapters.findIndex(chapter => chapter.app === app))
}
