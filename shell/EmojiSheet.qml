pragma ComponentBehavior: Bound

import QtQuick

// The common emojis, to be chosen with arrows, pointer or finger.
Sheet {
    id: sheet

    readonly property var emojis: ("😀 😃 😄 😁 😆 😅 😂 🤣 🙂 🙃 😉 😊 😇 🥰 😍 🤩 "
        + "😘 😚 😋 😛 😜 🤪 🤗 🤭 🤔 🤐 😐 😏 😒 🙄 😬 😌 "
        + "😔 😴 🤒 🤢 🤯 🥳 😎 🤓 😕 😟 🙁 😮 😳 🥺 😢 😭 "
        + "😱 😤 😡 🤬 💀 💩 🤡 👻 🙈 🙉 🙊 💔 ❤️ 🧡 💛 💚 "
        + "💙 💜 🖤 🤍 💯 💥 💤 👋 🤚 👌 ✌️ 🤞 🤙 👈 👉 👆 "
        + "👇 👍 👎 ✊ 👊 👏 🙌 🙏 💪 🤝 🎉 🎂 🎁 🎈 🔥 ✨ "
        + "⭐ 🌞 🌙 🌧️ ❄️ 🌈 🌸 🌹 🌳 🐶 🐱 🐻 🐝 🐦 ☕ 🍺 "
        + "🍷 🍕 🍔 🍓 🍰 ⚽ 🏃 🚗 ✈️ 🏠 📞 📷 🎵 ✅ ❌ ❓").split(" ")

    signal picked(string emoji)

    function ask() {
        visible = true
        grid.currentIndex = 0
        grid.positionViewAtBeginning()
        grid.forceActiveFocus()
    }

    title: "Emoji"
    closable: true
    closeName: "emojiClose"
    panelWidth: 16 * cellSize / 2 + 48
    panelHeight: 520

    readonly property int cellSize: 56

    GridView {
        id: grid

        objectName: "emojiGrid"
        anchors.fill: parent
        clip: true
        cellWidth: sheet.cellSize
        cellHeight: sheet.cellSize
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true
        model: sheet.emojis

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                    || event.key === Qt.Key_Space) {
                if (!event.isAutoRepeat)
                    sheet.picked(sheet.emojis[currentIndex])
                event.accepted = true
            }
        }

        delegate: Rectangle {
            id: cell

            required property string modelData
            required property int index

            objectName: "emoji-" + index
            width: sheet.cellSize - 4
            height: sheet.cellSize - 4
            radius: 10
            color: GridView.isCurrentItem ? Theme.accentSoft : "transparent"
            border.color: Theme.focus
            border.width: GridView.isCurrentItem && grid.activeFocus ? 3 : 0

            Text {
                anchors.centerIn: parent
                text: cell.modelData
                font.pixelSize: 30
            }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    grid.currentIndex = cell.index
                    sheet.picked(cell.modelData)
                }
            }
        }
    }
}
