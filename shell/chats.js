.pragma library

// The chat services Squid can show. "key" is the name of the setting in Prefs.
// "company" is who is behind it and "collects" what it keeps, told before it is
// turned on.
const list = [
    { key: "whatsapp", icon: "whatsapp.png", name: "WhatsApp", color: "#25a366",
      company: "Meta", collects: ["Your phone number and contacts", "Who you write to, when and how often", "Your device and network address"],
      url: "https://web.whatsapp.com/" },
    // messenger.com was closed in April 2026.
    { key: "messenger", icon: "messenger.png", name: "Messenger", color: "#3b7ae0",
      company: "Meta", collects: ["Your Facebook account and friends", "Who you write to, when and how often", "Your device and network address"],
      url: "https://www.facebook.com/messages/" },
    { key: "telegram", icon: "telegram.png", name: "Telegram", color: "#2a9fd8",
      company: "Telegram", collects: ["Your phone number and contacts", "Your messages, kept on its servers", "Your network address"],
      url: "https://web.telegram.org/" },
    { key: "discord", icon: "discord.png", name: "Discord", color: "#5865f2",
      company: "Discord", collects: ["Your account and servers", "Your messages, kept on its servers", "Your device and network address"],
      url: "https://discord.com/app" },
    { key: "slack", icon: "slack.png", name: "Slack", color: "#611f69",
      company: "Salesforce", collects: ["Your account and workspaces", "Your messages, also seen by your workplace", "Your device and network address"],
      url: "https://slack.com/signin",
      // Slack turns away WebKit on Linux.
      agent: "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/26.0 Safari/605.1.15" },
    { key: "googlemessages", icon: "googlemessages.png", name: "Google Messages", color: "#1a73e8",
      company: "Google", collects: ["Your phone number and contacts", "Who you write to, when and how often", "Your device and network address"],
      url: "https://messages.google.com/web" },
    { key: "element", icon: "element.png", name: "Element", color: "#0dbd8b",
      company: "Element", collects: ["Your account", "Who you write to and when", "Your network address"],
      url: "https://app.element.io/" }
]

// The unread messages a chat page announces in its title, as in "(2) WhatsApp".
function unreadIn(title) {
    const found = /^\((\d+)\+?\)/.exec(title)
    return found ? Number(found[1]) : 0
}
