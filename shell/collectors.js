.pragma library

// Who collects what, for what can be turned on in Albatross besides the chats (whose
// lists are in chats.js): told before it is set up, and gathered in the Privacy summary
// of Security Control. "who" is the company, "what" what it keeps. The lists for email
// accounts and cloud drives were checked against each company's privacy policy on
// 2026-12-25 (docs/decisions.md).

// The app stores, by their key in StoreBoxes.qml.
const stores = {
    flathub: { who: "Flathub", what: ["Your network address", "Which apps you download"] },
    debian: { who: "Debian", what: ["Your network address", "Which apps you download"] },
    steam: { who: "Valve", what: ["Your account and what you buy", "What you play, and for how long",
                                  "Your friends and chats", "Your network address"] },
    xcloud: { who: "Microsoft", what: ["Your account", "What you play, and for how long",
                                       "Your saved games", "Your friends and chats",
                                       "Your network address"] },
    // Google Play and Google's services in Android, while Android runs.
    android: { who: "Google", what: ["Your Google account, and the apps you download and buy",
                                     "Which apps you use, and for how long",
                                     "A number for this computer, and which device it is",
                                     "Your location, if you let an app use it",
                                     "Your network address"] }
}

// The AI assistants, by their key in assistants.js: from each company's privacy
// policy, read on 2027-01-02 (docs/decisions.md).
const assistants = {
    claude: { who: "Anthropic", what: ["Your account: name, email address and phone number",
                                       "Your chats and what you upload, kept on its servers",
                                       "Your chats, to train its AI, unless you turn that off in Claude's settings",
                                       "How you use it, your device and network address"] },
    chatgpt: { who: "OpenAI", what: ["Your account: name, email address and phone number",
                                     "Your chats and what you upload, kept on its servers",
                                     "Your chats, to train its AI, unless you turn that off in ChatGPT's settings",
                                     "What it remembers about you between chats, if that is on",
                                     "How you use it, your device and network address"] }
}

// The email accounts, by their key in mail.js. Yahoo looks at the mail that shops and
// companies send to choose its ads, which can be turned off at Yahoo; the others say
// they do not use what is in the mail for ads.
const ordinaryMail = ["Your emails and contacts, kept on its servers", "Who you write to and when",
                      "Your device and network address"]
const mails = {
    gmail: ordinaryMail,
    outlook: ordinaryMail,
    icloudmail: ordinaryMail,
    yahoomail: ordinaryMail.concat(["Which shops and companies email you, for its ads"])
}
function mail(service) {
    return mails[service] ?? ordinaryMail
}

// The cloud drives, by their key in drives.js.
const drives = {
    onedrive: { who: "Microsoft", what: ["The files you keep there", "What you do with them",
                                         "Your device and network address"] },
    googledrive: { who: "Google", what: ["The files you keep there", "What you do with them",
                                         "Your device and network address"] },
    dropbox: { who: "Dropbox", what: ["The files you keep there",
                                      "What you do with them, and whom you share them with",
                                      "Your device and network address"] },
    protondrive: { who: "Proton", what: ["Your account, but not your files or their names, which "
                                         + "are encrypted",
                                         "When files are added or changed, and whom they are shared with",
                                         "Your network address, for a short time"] }
}

// The suggestions in the search box on the home screen (Settings, Search).
function search(engine) {
    return { who: engine === "google" ? "Google" : "DuckDuckGo",
             what: ["What you type in the search box", "Your network address"] }
}
