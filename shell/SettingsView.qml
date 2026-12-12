pragma ComponentBehavior: Bound

import QtQuick
import "chats.js" as Chats

// Settings: topics to the left, the choices for the chosen topic to the right.
FocusScope {
    id: settings

    objectName: "settings"

    readonly property var topics: ["Appearance", "Controls", "Squid", "Privacy", "About"]
    property string topic: topics[0]

    signal homeClicked()

    function step(direction) {
        const index = topics.indexOf(topic) + direction
        topic = topics[Math.max(0, Math.min(topics.length - 1, index))]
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
        color: "#26344f"

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    Rectangle {
        id: topBar

        width: parent.width
        height: 64
        color: "#1b2742"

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
                color: "white"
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
        color: "#202d4a"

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
                    color: current ? "#33ffffff" : "transparent"
                    border.color: "#9cc8ff"
                    border.width: current && topicList.activeFocus ? 3 : 0

                    Text {
                        x: 14
                        anchors.verticalCenter: parent.verticalCenter
                        text: row.modelData
                        color: "white"
                        font.pixelSize: 18
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            settings.topic = row.modelData
                            topicList.forceActiveFocus()
                        }
                    }
                }
            }
        }
    }

    Flickable {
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

            Column {
                width: parent.width
                spacing: 24
                visible: settings.topic === "Appearance"

                Options {
                    width: parent.width
                    title: "Background"
                    value: Prefs.background
                    choices: [
                        { label: "Dawn", value: "dawn" },
                        { label: "Night", value: "night" },
                        { label: "Forest", value: "forest" }
                    ]
                    onChosen: value => Prefs.background = value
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
                visible: settings.topic === "Squid"

                Repeater {
                    model: Chats.list

                    delegate: Toggle {
                        required property var modelData

                        objectName: "toggle-" + modelData.key
                        width: parent.width
                        text: modelData.name
                        checked: Prefs[modelData.key]
                        onToggled: Prefs[modelData.key] = !Prefs[modelData.key]
                    }
                }
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: "WhatsApp and Messenger belong to Meta, which collects data when you use them. "
                          + "Nothing is contacted until a chat is turned on and opened in Squid."
                    color: "#c8d3ea"
                    font.pixelSize: 15
                }
            }

            Text {
                width: parent.width
                wrapMode: Text.Wrap
                visible: settings.topic === "Privacy"
                text: "Albatross sends no telemetry and no usage statistics.\n\n"
                      + "Web pages and chats that you open connect to the companies behind them."
                color: "white"
                font.pixelSize: 18
            }

            Text {
                width: parent.width
                wrapMode: Text.Wrap
                visible: settings.topic === "About"
                text: "Albatross, an early prototype.\n\n"
                      + "Your documents are in the folder Albatross in your home folder."
                color: "white"
                font.pixelSize: 18
            }
        }
    }
}
