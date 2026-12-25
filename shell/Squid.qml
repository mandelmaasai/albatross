import QtQuick
import "chats.js" as Chats

// Squid: the chats.
ServiceTabs {
    objectName: "squid"
    deckKind: "chat"
    title: "Squid"
    icon: "images/apps/squid.png"
    services: Chats.list
    emptyText: "No chats yet. Add one in Settings."
    // A chat with notices on (Settings, Notices) stays connected, to count new messages.
    keep: key => Notices.allowed(key)
    clientFor: key => key === "whatsapp" && WhatsApp.available && !Prefs.whatsappWeb
                      ? "ChatClient.qml" : ""
    hasClient: key => key === "whatsapp" && WhatsApp.available
}
