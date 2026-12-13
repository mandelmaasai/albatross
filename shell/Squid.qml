import QtQuick
import "chats.js" as Chats

// Squid: the chats.
ServiceTabs {
    objectName: "squid"
    deckKind: "chat"
    title: "Squid"
    icon: "images/apps/squid.svg"
    services: Chats.list
    addName: "addChat"
    adderTitle: "Add or remove chats"
    emptyText: "No chats yet. Add one with + or in Settings."
    keepAll: Prefs.notices
}
