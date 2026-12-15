pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import "chats.js" as Chats
import "drives.js" as Drives
import "mail.js" as Mail

// Settings: topics to the left, the choices for the chosen topic to the right.
FocusScope {
    id: settings

    objectName: "settings"

    // "Profile" is there when somebody has logged in.
    readonly property var topics: (account.currentId !== "" ? ["Profile"] : [])
            .concat(["Appearance", "Controls", "Diggy", "Robin Email", "Squid", "App stores",
                     "Privacy", "About"])
    property string topic: topics[0]

    signal homeClicked()

    Profiles {
        id: account
    }

    function step(direction) {
        const index = topics.indexOf(topic) + direction
        topic = topics[Math.max(0, Math.min(topics.length - 1, index))]
        page.contentY = 0
    }

    // Moves the keyboard to the first choice on the page, if there is one.
    function enterPage() {
        const next = topicList.nextItemInFocusChain(true)
        if (next && next !== homeButton)
            next.forceActiveFocus()
    }

    Component.onCompleted: topicList.forceActiveFocus()

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape) {
            if (!event.isAutoRepeat)
                homeButton.startClosing()
        } else if (event.key === Qt.Key_Left) {
            topicList.forceActiveFocus()
        } else {
            return
        }
        event.accepted = true
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.page

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    Rectangle {
        id: topBar

        width: parent.width
        height: 64
        color: Theme.panel

        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 2
            color: Theme.line
        }

        Row {
            x: 8
            y: 6
            spacing: 12

            HomeButton {
                id: homeButton

                objectName: "homeButton"
                onClicked: settings.homeClicked()
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "Settings"
                color: Theme.text
                font.pixelSize: 22
                font.bold: true
            }
        }
    }

    Rectangle {
        id: sidebar

        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        // A fifth of the window, but wide enough for the words.
        width: Math.max(170, parent.width * 0.2)
        color: Theme.panel

        Column {
            id: topicList

            objectName: "topicList"
            x: 6
            y: 6
            width: parent.width - 12
            spacing: 4
            activeFocusOnTab: true

            Keys.onPressed: event => {
                if (event.key === Qt.Key_Up)
                    settings.step(-1)
                else if (event.key === Qt.Key_Down)
                    settings.step(1)
                else if (event.key === Qt.Key_Right || event.key === Qt.Key_Return
                         || event.key === Qt.Key_Enter)
                    settings.enterPage()
                else
                    return
                event.accepted = true
            }

            Repeater {
                model: settings.topics

                delegate: Rectangle {
                    id: row

                    required property string modelData
                    readonly property bool current: settings.topic === modelData

                    objectName: "topic-" + modelData
                    width: topicList.width
                    height: 48
                    radius: 8
                    color: current ? Theme.accentSoft : "transparent"
                    border.color: Theme.focus
                    border.width: current && topicList.activeFocus ? 3 : 0

                    Image {
                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        source: row.modelData === "Squid" ? "images/apps/squid.svg"
                                : row.modelData === "Robin Email" ? "images/apps/robin.png"
                                : row.modelData === "Diggy" ? "images/apps/diggy.svg"
                                : row.modelData === "App stores" ? "images/apps/software.svg"
                                : "images/settings/" + row.modelData.toLowerCase() + ".svg"
                        sourceSize: Qt.size(32, 32)
                    }
                    Text {
                        x: 52
                        anchors.verticalCenter: parent.verticalCenter
                        text: row.modelData
                        color: row.current ? Theme.accent : Theme.label
                        font.pixelSize: 18
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            settings.topic = row.modelData
                            page.contentY = 0
                            topicList.forceActiveFocus()
                        }
                    }
                }
            }
        }
    }

    // Keeps the choice that has the keyboard in view.
    readonly property Item focusItem: Window.activeFocusItem
    onFocusItemChanged: {
        let parentItem = focusItem
        while (parentItem && parentItem !== pages)
            parentItem = parentItem.parent
        if (!parentItem)
            return
        const top = focusItem.mapToItem(pages, 0, 0).y
        if (top < page.contentY)
            page.contentY = top
        else if (top + focusItem.height > page.contentY + page.height)
            page.contentY = top + focusItem.height - page.height
    }

    Flickable {
        id: page

        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: sidebar.right
        anchors.right: parent.right
        anchors.margins: 24
        contentHeight: pages.height
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Item {
            id: pages

            width: Math.min(640, parent.width)
            height: childrenRect.height

            ProfileSettings {
                width: parent.width
                visible: settings.topic === "Profile"
                profiles: account
            }

            Column {
                width: parent.width
                spacing: 24
                visible: settings.topic === "Appearance"

                Options {
                    width: parent.width
                    title: "Background"
                    value: Prefs.wallpaper
                    choices: [
                        { label: "Aurora", value: "aurora" },
                        { label: "Dawn", value: "dawn" },
                        { label: "Night", value: "night" },
                        { label: "Forest", value: "forest" }
                    ]
                    onChosen: value => Prefs.wallpaper = value
                }
                Options {
                    width: parent.width
                    title: "Clock"
                    value: Prefs.clock24
                    choices: [
                        { label: "24-hour", value: true },
                        { label: "12-hour", value: false }
                    ]
                    onChosen: value => Prefs.clock24 = value
                }
                BarButton {
                    objectName: "resetIcons"
                    visible: Prefs.iconPlaces !== "{}"
                    text: "Put the icons back in the ring"
                    onClicked: Prefs.iconPlaces = "{}"
                }
            }

            Column {
                width: parent.width
                spacing: 16
                visible: settings.topic === "Controls"

                Options {
                    width: parent.width
                    title: "How long to hold Esc or the albatross to close"
                    value: Prefs.holdSeconds
                    choices: [
                        { label: "0.8 seconds", value: 0.8 },
                        { label: "1.3 seconds", value: 1.3 },
                        { label: "2 seconds", value: 2 }
                    ]
                    onChosen: value => Prefs.holdSeconds = value
                }
            }

            Column {
                width: parent.width
                spacing: 12
                visible: settings.topic === "Diggy"

                Repeater {
                    model: Drives.list

                    delegate: Toggle {
                        required property var modelData

                        objectName: "toggle-" + modelData.key
                        width: parent.width
                        text: modelData.name
                        icon: modelData.icon
                        checked: Prefs[modelData.key]
                        onToggled: Prefs[modelData.key] = !Prefs[modelData.key]
                    }
                }
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: "A drive that is on appears in Diggy, where it shows the service's own web "
                          + "page. Nothing is contacted until you open it there."
                    color: Theme.muted
                    font.pixelSize: 15
                }
            }

            Column {
                width: parent.width
                spacing: 12
                visible: settings.topic === "Robin Email"

                Repeater {
                    model: Mail.list

                    delegate: Toggle {
                        required property var modelData

                        objectName: "toggle-" + modelData.key
                        width: parent.width
                        text: modelData.name
                        icon: modelData.icon
                        checked: Prefs[modelData.key]
                        onToggled: Prefs[modelData.key] = !Prefs[modelData.key]
                    }
                }
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: "A service that is on appears in Robin Email, where it shows its own web "
                          + "mail. You sign in there. Nothing is contacted until you open it."
                    color: Theme.muted
                    font.pixelSize: 15
                }
            }

            Column {
                width: parent.width
                spacing: 12
                visible: settings.topic === "Squid"

                Repeater {
                    model: Chats.list

                    delegate: Toggle {
                        required property var modelData

                        objectName: "toggle-" + modelData.key
                        width: parent.width
                        text: modelData.name
                        icon: modelData.icon
                        checked: Prefs[modelData.key]
                        onToggled: Prefs[modelData.key] = !Prefs[modelData.key]
                    }
                }
                Toggle {
                    objectName: "toggle-notices"
                    width: parent.width
                    text: "Show new messages on the home screen"
                    checked: Prefs.showUnread
                    onToggled: Prefs.showUnread = !Prefs.showUnread
                }
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: "Each chat belongs to a company that can collect data when you use it. "
                          + "WhatsApp and Messenger belong to Meta. "
                          + (Prefs.showUnread
                             ? "The chats that are on connect as soon as Albatross starts, and stay "
                               + "connected to count new messages. This uses more memory."
                             : "A chat is not contacted until Squid is opened.")
                    color: Theme.muted
                    font.pixelSize: 15
                }
            }

            Column {
                width: parent.width
                spacing: 12
                visible: settings.topic === "App stores"

                Toggle {
                    objectName: "toggle-flathub"
                    width: parent.width
                    text: "Flathub"
                    checked: Prefs.flathub
                    onToggled: Prefs.flathub = !Prefs.flathub
                }
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: "Turning on Flathub adds Apps to the home screen. The apps there are made "
                          + "by others, and only reach the files in Diggy. Flathub sees your network "
                          + "address and what you fetch. Nothing is contacted until you search or "
                          + "install. Apps you have installed stay when it is turned off."
                    color: Theme.muted
                    font.pixelSize: 15
                }
            }

            Text {
                width: parent.width
                wrapMode: Text.Wrap
                visible: settings.topic === "Privacy"
                text: "Albatross sends no telemetry and no usage statistics.\n\n"
                      + "Web pages, mail, chats and apps that you open connect to the companies behind them.\n\n"
                      + "Flathub, if turned on, is contacted when you search or install.\n\n"
                      + "Under About, Check for updates connects to GitHub, and installing also to "
                      + "Debian. Nothing is looked for until you ask."
                color: Theme.text
                font.pixelSize: 18
            }

            Column {
                width: parent.width
                spacing: 24
                visible: settings.topic === "About"

                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: "Albatross, an early prototype.\n"
                          + "Version " + (Qt.application.version || "unknown") + "\n\n"
                          + "Your documents are in the folder Albatross in your home folder."
                    color: Theme.text
                    font.pixelSize: 18
                }
                UpdateSettings {
                    width: parent.width
                    profiles: account
                }
            }
        }
    }
}
