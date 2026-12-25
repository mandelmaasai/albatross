pragma ComponentBehavior: Bound

import QtQuick

// The word "new" in twenty languages, which leaves an icon that has not been opened
// yet one word after another, as the notes leave one that plays (Ring.qml). Each word
// has one of Albatross's colours, chosen at random. The scripts that Poppins has no
// letters for come from small cuts of Noto (fonts/AlbatrossNew-*.ttf).
Item {
    id: words

    // How far the words have come, counting up by one for each three words.
    property real beats: 0
    // The name of the icon, for the tests.
    property string name: ""
    // How far from the middle of the icon a word starts, and how much further it goes.
    property real start: 38
    property real travel: 40
    property int pixelSize: 15

    readonly property var list: [
        { text: "New" }, { text: "新", font: "Albatross New CJK" }, { text: "नया" },
        { text: "Nuevo" }, { text: "جديد", font: "Albatross New Arabic" }, { text: "Nouveau" },
        { text: "নতুন", font: "Albatross New Bengali" }, { text: "Novo" },
        { text: "Новый", font: "Albatross New LGC" }, { text: "Baru" },
        { text: "نیا", font: "Albatross New Arabic" }, { text: "Neu" },
        { text: "新しい", font: "Albatross New CJK" }, { text: "New" },
        { text: "חדש", font: "Albatross New Hebrew" }, { text: "नवीन" },
        { text: "Mới", font: "Albatross New LGC" }, { text: "కొత్త", font: "Albatross New Telugu" },
        { text: "Sabo" }, { text: "Yeni" }
    ]
    // Albatross's colours, and the edge that keeps each one readable on any picture.
    readonly property var colours: [
        { fill: Theme.aurora, edge: "#ccffffff" }, { fill: Theme.forest, edge: "#ccffffff" },
        { fill: Theme.granite, edge: "#ccffffff" }, { fill: Theme.night, edge: "#ccffffff" },
        { fill: Theme.pine, edge: "#b306283b" }, { fill: Theme.snow, edge: "#b306283b" }
    ]

    anchors.fill: parent

    Repeater {
        model: 3

        delegate: Text {
            id: word

            required property int index
            readonly property real along: (words.beats + index / 3) % 1
            // The how-manyeth word this is, which stays the same on its way out.
            readonly property int count: 3 * Math.floor(words.beats + index / 3) - index
            readonly property var colour: words.colours[Math.abs(Math.imul(count + 7, 2654435761)) % 6]
            readonly property var entry: words.list[((count % 20) + 20) % 20]
            readonly property real angle: [-50, 55, 0][index] * Math.PI / 180
            readonly property real far: words.start + words.travel * along

            objectName: "new-" + words.name + "-" + index
            x: words.width / 2 + far * Math.sin(angle) - width / 2
            y: words.height / 2 - far * Math.cos(angle) - height / 2
            text: entry.text
            font.family: entry.font ?? Qt.application.font.family
            font.pixelSize: words.pixelSize
            font.weight: Font.DemiBold
            color: colour.fill
            style: Text.Outline
            styleColor: colour.edge
            // There at once, and fading towards the end.
            opacity: Math.min(1, along * 8, (1 - along) * 2.5)
        }
    }
}
