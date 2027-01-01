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
    startSteps: {
        const own = Prefs.whatsapp && WhatsApp.available && !Prefs.whatsappWeb
        return [
            { key: "add", text: "Add a chat", action: true, done: squid.added.length > 0,
              about: "WhatsApp, Messenger, Telegram and more, step by step." },
            { key: "another", text: "Add one more", action: true, done: squid.added.length > 1,
              about: "Each chat has its own tab at the top." }
        ].concat(own ? [{ key: "send", text: "Send a message", done: Prefs.stepDone("squid/send"),
                          about: "Open a chat in WhatsApp, write at the bottom and press Enter." }] : [])
         .concat([{ key: "deck", text: "Add a message to On Deck", done: Prefs.stepDone("squid/deck"),
                    about: "On Deck keeps what you want to come back to." }])
    }
    onStartChosen: accounts.begin("add")

    welcomePicture: "images/welcome/squid.jpg"
    welcomeKey: "squid"
    aboutPicture: "images/welcome/squid-about.jpg"
    // Take a tour: the chats together, adding them, and writing with emojis and pictures.
    tourSteps: [
        { target: null, title: "Squid", sample: sampleBanner,
          text: "All your chats in one place: WhatsApp, Messenger, Telegram and more, "
                + "answered without switching apps." },
        { target: squid.gearButton, title: "Add a chat", sample: sampleChats,
          text: "Add account… under the gear adds a chat, step by step, and Manage accounts… "
                + "takes one away. Before a chat is added, you see what its company collects." },
        { target: squid.added.length > 0 ? squid.tabsRow : squid.firstAccountButton,
          title: "Your chats",
          text: "Each chat you add gets a tab here. Press one to open it." },
        { target: null, title: "Write", sample: sampleWrite,
          text: "In WhatsApp, write at the bottom of a chat and press Enter or Send. The other "
                + "chats open their own page, with their own buttons." },
        { target: null, title: "Emojis and pictures", sample: sampleWrite,
          text: "The face opens the emojis. The picture sends a picture from your files, "
                + "with a caption if you like." },
        { target: squid.questionButton, title: "Help",
          text: "Take this tour again from here whenever you like." }
    ]

    // The chats coming together, as on the welcome before any is added.
    Component {
        id: sampleBanner

        ServiceBanner {
            services: squid.bannerServices
            lines: squid.bannerLines
            center: squid.bannerCenter
        }
    }

    // The chats that can be added, with their own icons.
    Component {
        id: sampleChats

        Flow {
            spacing: 10

            Repeater {
                model: Chats.list

                delegate: ServiceIcon {
                    required property var modelData

                    icon: modelData.icon
                    size: 40
                    Accessible.name: modelData.name
                }
            }
        }
    }

    // A made-up row for writing, as at the bottom of a chat.
    Component {
        id: sampleWrite

        Row {
            spacing: 6

            Repeater {
                model: ["images/editor/image.svg", "images/editor/emoji.svg"]

                delegate: Rectangle {
                    required property string modelData

                    width: 44
                    height: 44
                    radius: 22
                    color: Theme.panel
                    border.color: Theme.edge
                    border.width: 2

                    Image {
                        anchors.centerIn: parent
                        source: parent.modelData
                        sourceSize: Qt.size(24, 24)
                    }
                }
            }
            Rectangle {
                width: 220
                height: 44
                radius: Theme.fieldRadius
                color: Theme.panel
                border.color: Theme.line
                border.width: 2

                Text {
                    x: 14
                    anchors.verticalCenter: parent.verticalCenter
                    text: "See you at 7 🙂"
                    color: Theme.text
                    font.pixelSize: 16
                }
            }
            Rectangle {
                width: 72
                height: 44
                radius: 22
                color: Theme.accent

                Text {
                    anchors.centerIn: parent
                    text: "Send"
                    color: Theme.onDark
                    font.pixelSize: 16
                    font.weight: Font.Medium
                }
            }
        }
    }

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
