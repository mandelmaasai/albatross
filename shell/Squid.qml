pragma ComponentBehavior: Bound

import QtQuick
import "chats.js" as Chats

// Squid: the chats turned on in Settings, one tab each.
FocusScope {
    id: squid

    objectName: "squid"

    // Set by Main: whether web pages can be shown inside the window.
    property bool embedded: false
    readonly property var chats: Chats.list.filter(chat => Prefs[chat.key])
    property string current: chats.length > 0 ? chats[0].key : ""
    // Chats that have been looked at are kept loaded while Squid is open.
    property var seen: ({})

    signal homeClicked()
    signal settingsClicked()

    function select(key) {
        current = key
        seen = Object.assign({ [key]: true }, seen)
    }

    Component.onCompleted: {
        if (current !== "") {
            select(current)
            tabs.itemAt(0).forceActiveFocus()
        } else {
            settingsButton.forceActiveFocus()
        }
    }

    Keys.onEscapePressed: event => {
        if (!event.isAutoRepeat)
            homeButton.startClosing()
    }

    Rectangle {
        anchors.fill: parent
        color: "#1b2742"

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    Row {
        x: 8
        y: 6
        spacing: 10

        HomeButton {
            id: homeButton

            objectName: "homeButton"
            onClicked: squid.homeClicked()
        }
        Image {
            anchors.verticalCenter: parent.verticalCenter
            source: "images/apps/squid.svg"
            sourceSize: Qt.size(40, 40)
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            rightPadding: 16
            text: "Squid"
            color: "white"
            font.pixelSize: 22
            font.bold: true
        }
        Repeater {
            id: tabs

            model: squid.chats

            delegate: BarButton {
                required property var modelData

                objectName: "tab-" + modelData.key
                anchors.verticalCenter: parent.verticalCenter
                text: modelData.name
                checked: squid.current === modelData.key
                onClicked: squid.select(modelData.key)
            }
        }
    }

    Item {
        id: page

        anchors.fill: parent
        anchors.topMargin: 64

        Repeater {
            model: squid.chats

            delegate: Item {
                id: chat

                required property var modelData

                anchors.fill: parent
                visible: squid.current === modelData.key

                Loader {
                    id: view

                    anchors.fill: parent
                    active: squid.embedded && squid.seen[chat.modelData.key] === true
                    source: "ChatView.qml"
                    // The type is unknown here, so that Squid does not depend on QtWebView.
                    // qmllint disable missing-property
                    onLoaded: item.start = chat.modelData.url
                    // qmllint enable missing-property
                }

                Column {
                    anchors.centerIn: parent
                    spacing: 16
                    visible: !squid.embedded || view.status === Loader.Error

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: chat.modelData.name + " opens in the computer's browser."
                        color: "#c8d3ea"
                        font.pixelSize: 18
                    }
                    BarButton {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "Open"
                        onClicked: Qt.openUrlExternally(chat.modelData.url)
                    }
                }
            }
        }

        Column {
            anchors.centerIn: parent
            spacing: 16
            visible: squid.chats.length === 0

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "No chats yet. Turn them on in Settings."
                color: "#c8d3ea"
                font.pixelSize: 20
            }
            BarButton {
                id: settingsButton

                objectName: "openSettings"
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Open Settings"
                onClicked: squid.settingsClicked()
            }
        }
    }
}
