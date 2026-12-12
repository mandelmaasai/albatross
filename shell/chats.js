.pragma library

// The chat services Squid can show. "key" is the name of the setting in Prefs.
const list = [
    { key: "whatsapp", icon: "whatsapp.png", name: "WhatsApp", color: "#25a366", url: "https://web.whatsapp.com/" },
    // messenger.com was closed in April 2026.
    { key: "messenger", icon: "messenger.png", name: "Messenger", color: "#3b7ae0", url: "https://www.facebook.com/messages/" },
    { key: "telegram", icon: "telegram.png", name: "Telegram", color: "#2a9fd8", url: "https://web.telegram.org/" },
    { key: "discord", icon: "discord.png", name: "Discord", color: "#5865f2", url: "https://discord.com/app" },
    { key: "slack", icon: "slack.png", name: "Slack", color: "#611f69", url: "https://slack.com/signin",
      // Slack turns away WebKit on Linux.
      agent: "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/26.0 Safari/605.1.15" },
    { key: "googlemessages", icon: "googlemessages.png", name: "Google Messages", color: "#1a73e8", url: "https://messages.google.com/web" },
    { key: "element", icon: "element.png", name: "Element", color: "#0dbd8b", url: "https://app.element.io/" }
]

// The unread messages a chat page announces in its title, as in "(2) WhatsApp".
function unreadIn(title) {
    const found = /^\((\d+)\+?\)/.exec(title)
    return found ? Number(found[1]) : 0
}
