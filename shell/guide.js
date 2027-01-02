.pragma library

// The user guide (GuideSheet.qml): a chapter for each app and for what every app has in
// common. It comes with Albatross and is read without a network. Written to the rules
// for the interface's language in CLAUDE.md: what something is and what one can do with
// it, in few words. When an app changes, its chapter changes with it.
//
// Each part has a small moving picture (GuideShow.qml): show.kind says which, and
// show.pictures gives the images for the kinds that take some.
const chapters = [
    { key: "home", title: "Home screen", icon: "images/settings/home.svg", parts: [
        { title: "Your apps", text: "The icons around the bird are your apps. Choose one to open it.",
          show: { kind: "ring" } },
        { title: "Search", text: "Press Space and write. It finds apps, files and settings, and can search the internet.",
          show: { kind: "space" } },
        { title: "Move and group icons", text: "Hold an icon and move it. Put it on another to make a group. Settings, Appearance puts them all back.",
          show: { kind: "drag", pictures: ["images/apps/inks.png", "images/apps/cells.png"] } },
        { title: "By the bird", text: "The volume, the AI assistants, Settings, the network and the power button: lock, sign out, restart or shut down.",
          show: { kind: "bird" } }
    ] },
    { key: "around", title: "Getting around", icon: "images/settings/devices.svg", parts: [
        { title: "Go back", text: "Hold Esc, or the albatross at the top left, until the circle closes. Let go early to stay.",
          show: { kind: "esc" } },
        { title: "Switch apps", text: "Alt+Tab shows your open apps. So do the button beside the albatross and the middle button of a game controller.",
          show: { kind: "switch" } },
        { title: "Keyboard", text: "The arrows move the ring, and Enter chooses. Each app lists its keys under ?, Keyboard shortcuts.",
          show: { kind: "arrows" } },
        { title: "Touch", text: "Press to choose, drag to scroll, hold for more. Settings, Devices, Keyboard has one on the screen.",
          show: { kind: "touch" } },
        { title: "Game controller", text: "Connect it with a cable or Bluetooth. The left stick moves; Settings, Devices shows the buttons.",
          show: { kind: "pictures", pictures: ["images/settings/gamepad-picture.svg"] } }
    ] },
    { key: "files", title: "Files and folders", icon: "images/apps/folders.png", app: "Files and folders", parts: [
        { title: "Find your way", text: "At the left: the computer, your cloud drives, On Deck and your folders. In the middle: what the folder holds.",
          show: { kind: "pictures", pictures: ["images/settings/computer.svg", "images/folder-open.svg", "images/apps/ondeck.png"] } },
        { title: "Create", text: "A new folder, or a document in Inks or Cells.",
          show: { kind: "pictures", pictures: ["images/folder-closed.svg", "images/apps/inks.png", "images/apps/cells.png"] } },
        { title: "Move and rename", text: "Choose a file to rename, move or remove it, or drag it to another folder. Tick the circles to take several at once.",
          show: { kind: "drag", pictures: ["images/file.svg", "images/folder-closed.svg"] } },
        { title: "Removed files", text: "They go to the trash at the bottom left. Put back returns one; Empty removes them for good.",
          show: { kind: "trash" } },
        { title: "Cloud drives", text: "Add account… under the gear. Their files need a network.",
          show: { kind: "pictures", pictures: ["images/services/googledrive.png", "images/services/dropbox.png", "images/services/onedrive.svg"] } }
    ] },
    { key: "inks", title: "Inks", icon: "images/apps/inks.png", app: "Inks", parts: [
        { title: "Write", text: "Letters, notes and reports. Saved automatically.",
          show: { kind: "pictures", pictures: ["images/apps/inks.png"] } },
        { title: "Titles", text: "Title 1 to 4 make headings. The list at the side takes you to each.",
          show: { kind: "pictures", pictures: ["images/help/guide.svg"] } },
        { title: "Pictures and tables", text: "Add them from the buttons at the top, and drag them into place. Tables calculate, as in Cells.",
          show: { kind: "pictures", pictures: ["images/apps/photos.svg", "images/apps/cells.png"] } },
        { title: "Spelling", text: "A wavy line marks a word that may be misspelt. Hold it, or right-click, for suggestions.",
          show: { kind: "wave" } },
        { title: "Kinds of file", text: "The pencil changes the name and the kind: Word document (DOCX) or plain text (TXT).",
          show: { kind: "pictures", pictures: ["images/apps/documents.svg", "images/file.svg"] } }
    ] },
    { key: "cells", title: "Cells", icon: "images/apps/cells.png", app: "Cells", parts: [
        { title: "Calculate", text: "Start a cell with = to calculate. Saved automatically.",
          show: { kind: "formula", formula: "=A1+A2" } },
        { title: "Functions", text: "fx lists SUM, AVERAGE, IF and more, and helps you fill them in.",
          show: { kind: "formula", formula: "=SUM(A1:A2)" } },
        { title: "Formatting", text: "Choose cells, then a font, size, colour or alignment at the top.",
          show: { kind: "bigger" } },
        { title: "Kinds of file", text: "Excel workbooks (XLSX) keep the formatting. CSV keeps only what the cells hold.",
          show: { kind: "pictures", pictures: ["images/apps/cells.png", "images/file.svg"] } }
    ] },
    { key: "emails", title: "Emails", icon: "images/apps/email.png", app: "Emails", parts: [
        { title: "Accounts", text: "Up to five, with Add account… under the gear. Each has a tab.",
          show: { kind: "pictures", pictures: ["images/services/gmail.png", "images/services/outlook.png", "images/services/icloudmail.png"] } },
        { title: "Read and write", text: "Choose an email to read it. New writes one, Reply answers, Attach adds files.",
          show: { kind: "pictures", pictures: ["images/apps/email.png"] } },
        { title: "Signature", text: "Your sign-off, under the gear, ready to add to any email.",
          show: { kind: "pictures", pictures: ["images/settings/signature.svg"] } },
        { title: "Star or flag", text: "A starred or flagged email appears in On Deck. Tick it off there to clear it.",
          show: { kind: "star" } }
    ] },
    { key: "squid", title: "Squid", icon: "images/apps/squid.png", app: "Squid", parts: [
        { title: "Your chats", text: "WhatsApp, Messenger, Telegram and more in one place, each with a tab. Add account… is under the gear.",
          show: { kind: "pictures", pictures: ["images/services/whatsapp.png", "images/services/messenger.png", "images/services/telegram.png"] } },
        { title: "Write", text: "Write at the bottom and press Enter to send. Chats other than WhatsApp show their own page.",
          show: { kind: "pictures", pictures: ["images/settings/chats.svg"] } },
        { title: "Notices", text: "Settings, Notices decides which chats may tell you about new messages.",
          show: { kind: "pictures", pictures: ["images/settings/notices.svg"] } }
    ] },
    { key: "ondeck", title: "On Deck", icon: "images/apps/ondeck.png", app: "On Deck", parts: [
        { title: "Your tasks", text: "One list for what to deal with. New adds a task or a category; open one to change it.",
          show: { kind: "pictures", pictures: ["images/apps/ondeck.png"] } },
        { title: "From other apps", text: "On Deck in Files and folders, Inks and Squid adds a file, a passage or a message. Starred email comes by itself.",
          show: { kind: "pictures", pictures: ["images/apps/folders.png", "images/apps/inks.png", "images/apps/squid.png"] } },
        { title: "Done", text: "A ticked task moves to Complete. Clear complete empties that list.",
          show: { kind: "tick" } }
    ] },
    { key: "apps", title: "More apps", icon: "images/apps/apps.png", parts: [
        { title: "App stores", text: "Settings, Apps has the stores, each off until you turn it on. Then they are under Apps on the home screen.",
          show: { kind: "pictures", pictures: ["images/settings/flathub.svg", "images/settings/debian.svg", "images/settings/google-play.svg"] } },
        { title: "Remove an app", text: "Settings, Apps lists what is installed, with Remove beside each.",
          show: { kind: "pictures", pictures: ["images/apps/apps.png", "images/trash.svg"] } },
        { title: "Who can add apps", text: "Some apps need an owner's password. A restricted profile has only the apps that come with Albatross.",
          show: { kind: "pictures", pictures: ["images/settings/profile.svg", "images/lock-bark.svg"] } }
    ] },
    { key: "settings", title: "Settings", icon: "images/gear.svg", app: "Settings", parts: [
        { title: "Topics", text: "Choose a topic at the left. Under it are the parts of its page.",
          show: { kind: "pictures", pictures: ["images/gear.svg"] } },
        { title: "Updates", text: "Settings, About shows what is new. Automatic updates installs it for you.",
          show: { kind: "pictures", pictures: ["images/settings/updates.svg"] } },
        { title: "Profiles", text: "Everyone can have their own files, apps and password. An owner adds them under Profiles.",
          show: { kind: "pictures", pictures: ["images/settings/profile.svg", "images/settings/profiles.svg"] } }
    ] },
    { key: "accessibility", title: "Accessibility", icon: "images/settings/accessibility.svg", parts: [
        { title: "See better", text: "Larger text, high contrast and solid surfaces, in Settings, Accessibility.",
          show: { kind: "bigger" } },
        { title: "Less movement", text: "Reduce motion makes windows and notices appear at once, and keeps these pictures still.",
          show: { kind: "pictures", pictures: ["images/settings/accessibility.svg"] } },
        { title: "Before you sign in", text: "The round button at the bottom right of the sign-in screen has contrast, transparency and motion.",
          show: { kind: "pictures", pictures: ["images/accessibility.svg"] } }
    ] },
    { key: "assistants", title: "AI assistants", icon: "images/assistants/orb.gif", parts: [
        { title: "Claude and ChatGPT", text: "The round button between the volume and Settings, or Settings, AI assistants. An owner installs them.",
          show: { kind: "pictures", pictures: ["images/assistants/claude.svg", "images/assistants/chatgpt.svg"] } },
        { title: "Ask", text: "From Search, or about chosen text in Inks. The app opens with your question, and nothing is sent until you send it there.",
          show: { kind: "ask", pictures: ["images/assistants/claude.svg"] } },
        { title: "Put the answer in place", text: "Copy the answer in the app, and Inks offers to put it in place of the text.",
          show: { kind: "pictures", pictures: ["images/apps/inks.png"] } },
        { title: "Your chats", text: "Anthropic and OpenAI keep them in your account. What they collect is shown before you install.",
          show: { kind: "pictures", pictures: ["images/settings/privacy.svg"] } }
    ] },
    { key: "privacy", title: "Privacy and security", icon: "images/settings/privacy.svg", parts: [
        { title: "What Albatross sends", text: "Nothing about you or how you use it.",
          show: { kind: "pictures", pictures: ["images/settings/privacy.svg"] } },
        { title: "What others collect", text: "Chats, email, cloud drives and app stores belong to other companies. Before you add one, Albatross shows what it collects.",
          show: { kind: "pictures", pictures: ["images/services/google.svg", "images/services/outlook.png", "images/services/whatsapp.png"] } },
        { title: "Security Control", text: "Last in Settings, for an owner: what can be made safer, the firewall, and a summary of privacy.",
          show: { kind: "pictures", pictures: ["images/settings/security-control.svg", "images/settings/firewall.svg"] } }
    ] }
]

// The chapter of an app, or the first.
function chapterOf(app) {
    return Math.max(0, chapters.findIndex(chapter => chapter.app === app))
}
