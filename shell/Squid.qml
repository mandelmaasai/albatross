import QtQuick
import "chats.js" as Chats

// Squid: the chats. They are added and removed under the gear in the corner.
ServiceTabs {
    id: squid

    // A chat is taken away: from Squid, with a notice.
    function remove(key) {
        Prefs[key] = false
        const chat = Chats.list.find(entry => entry.key === key)
        Notices.post({ source: "", icon: chat?.icon ?? "", title: chat?.name ?? "", text: "Removed from Squid." })
    }

    objectName: "squid"
    deckKind: "chat"
    title: "Squid"
    icon: "images/apps/squid.png"
    services: Chats.list
    welcome: "All your chats in one place. Add WhatsApp, Messenger, Telegram and more, and answer "
             + "them without switching apps."
    bannerServices: Chats.list
    // A message comes in, and an answer goes out.
    bannerLines: [
        { key: "whatsapp", text: "How are you?", mine: false },
        { key: "whatsapp", text: "👍", mine: true },
        { key: "telegram", text: "Dinner at 7?", mine: false },
        { key: "telegram", text: "See you there", mine: true },
        { key: "slack", text: "Meeting moved to 3", mine: false },
        { key: "slack", text: "Thanks!", mine: true },
        { key: "messenger", text: "Happy birthday! 🎉", mine: false },
        { key: "messenger", text: "❤️", mine: true },
        { key: "discord", text: "Game tonight?", mine: false },
        { key: "discord", text: "I'm in", mine: true },
        { key: "googlemessages", text: "On my way", mine: false },
        { key: "googlemessages", text: "👋", mine: true },
        { key: "element", text: "Got the photos?", mine: false },
        { key: "element", text: "Lovely!", mine: true }
    ]
    // A chat with notices on (Settings, Notices) stays connected, to count new messages.
    keep: key => Notices.allowed(key)
    clientFor: key => key === "whatsapp" && WhatsApp.available && !Prefs.whatsappWeb
                      ? "ChatClient.qml" : ""
    hasClient: key => key === "whatsapp" && WhatsApp.available
    gearMenu: [{ key: "add", label: "Add account…" }, { key: "manage", label: "Manage accounts…" }]
    onGearChosen: key => accounts.begin(key)

    AccountsSheet {
        id: accounts

        entries: Chats.list.filter(chat => (Prefs[chat.key] === true) === (mode === "manage"))
                           .map(chat => ({ key: chat.key, name: chat.name, icon: chat.icon }))
        emptyText: mode === "add" ? "Every chat is added." : "No chats yet."
        onPicked: key => {
            visible = false
            chatSheet.begin(key)
        }
        // Taking WhatsApp away unlinks it, which is asked first.
        onActed: key => {
            if (key === "whatsapp" && WhatsApp.available && !Prefs.whatsappWeb && WhatsApp.state !== "unlinked") {
                unlinkSheet.ask()
            } else {
                squid.remove(key)
                focusRow(0)
            }
        }
        onClosed: squid.focusCurrent()
    }

    // Leads through turning a chat on.
    ChatSheet {
        id: chatSheet

        onClosed: squid.focusCurrent()
    }

    // Turning WhatsApp off unlinks it, which removes what is kept of it on this computer.
    Sheet {
        id: unlinkSheet

        objectName: "unlinkSheet"

        function ask() {
            visible = true
            keepChat.forceActiveFocus()
        }

        function close() {
            visible = false
            accounts.focusRow(0)
        }

        title: "Turn off WhatsApp?"
        panelHeight: 200
        z: 30
        onDismissed: close()

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "This computer is unlinked, and the messages kept on it are removed. They stay on "
                  + "your phone."
            color: Theme.text
            font.pixelSize: 16
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: keepChat

                objectName: "keepChat"
                text: "Cancel"
                KeyNavigation.tab: confirmUnlink
                Keys.onRightPressed: confirmUnlink.forceActiveFocus()
                onClicked: unlinkSheet.close()
            }
            BarButton {
                id: confirmUnlink

                objectName: "confirmUnlink"
                danger: true
                text: "Turn off"
                KeyNavigation.tab: keepChat
                Keys.onLeftPressed: keepChat.forceActiveFocus()
                onClicked: {
                    WhatsApp.unlink()
                    squid.remove("whatsapp")
                    unlinkSheet.close()
                }
            }
        }
    }
}
