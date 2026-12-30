import QtQuick

// The bar at the top of an app: the albatross, the app's icon and name, and
// whatever the app puts beside them, or, in two rows, below them. At the far
// right, the ? for help (HelpButton) when the app gives its name in help.
Rectangle {
    id: bar

    property string title
    property url icon
    property alias homeButton: home
    property alias switchButton: switcher
    property alias homeObjectName: home.objectName
    // The app's name for the ?, as "About Squid"; empty for no ?.
    property string help: ""
    readonly property alias helpButton: question
    // What the keyboard goes to after and before the ?.
    property Item helpNext: null
    property Item helpPrevious: null
    // As big as the gear beside it.
    property int helpSize: 52
    // What the app puts at its right edge ends here, left of the ?.
    readonly property real helpRoom: help !== "" ? question.width + 8 : 0
    default property alias content: slot.data

    // What the keyboard goes to after and before the albatross.
    property Item following: null
    property Item previous: null
    // What the app puts in a row of its own below the albatross, as Inks and Cells
    // do in a window of their own.
    property bool twoRows: false

    signal homeClicked()

    implicitHeight: twoRows ? Theme.barHeight * 2 - 8 : Theme.barHeight
    color: Theme.panel

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 2
        color: Theme.line
    }

    Row {
        id: heading

        x: 8
        y: ((bar.twoRows ? Theme.barHeight - 4 : bar.height) - height) / 2
        spacing: 10

        HomeButton {
            id: home

            KeyNavigation.tab: switcher
            KeyNavigation.backtab: bar.previous
            onClicked: bar.homeClicked()
        }
        SwitchButton {
            id: switcher

            objectName: "switchButton"
            KeyNavigation.tab: bar.following
            KeyNavigation.backtab: home
            onClicked: Switching.asked()
        }
        Image {
            anchors.verticalCenter: parent.verticalCenter
            source: bar.icon
            sourceSize: Qt.size(40, 40)
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            // Makes room in a narrow window.
            visible: bar.twoRows || bar.width > 760
            text: bar.title
            color: Theme.text
            font.pixelSize: 22
            font.bold: true
        }
    }

    Item {
        id: slot

        anchors.left: bar.twoRows ? parent.left : heading.right
        anchors.leftMargin: bar.twoRows ? 8 : 14
        anchors.right: parent.right
        anchors.rightMargin: 8 + (bar.twoRows ? 0 : bar.helpRoom)
        y: bar.twoRows ? Theme.barHeight - 8 : 0
        height: bar.twoRows ? Theme.barHeight - 2 : parent.height
    }

    // In the first row, also with two.
    HelpButton {
        id: question

        anchors.right: parent.right
        anchors.rightMargin: 8
        y: ((bar.twoRows ? Theme.barHeight - 4 : bar.height) - height) / 2
        visible: bar.help !== ""
        implicitWidth: bar.helpSize
        implicitHeight: bar.helpSize
        app: bar.help
        KeyNavigation.tab: bar.helpNext
        KeyNavigation.backtab: bar.helpPrevious
    }
}
