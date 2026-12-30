import QtQuick

// The top bar of Inks and Cells: the document's name in bold, and a pencil that
// opens the window for changing the name and the kind of file, which also says
// where it is. With several documents open, a tab for each in place of the name.
// In a window of its own, in two rows.
AppBar {
    id: bar

    // The name of the document, shown but not edited here.
    property string name
    property alias renameButton: pencil
    // The gear, for a tour to point at.
    readonly property alias menuButton: gear
    // The last of the bar for the keyboard: the ? for help.
    readonly property Item lastButton: bar.helpButton
    // The gear's list at the top right, {key, label}, such as Search; empty for no gear.
    property var menu: []
    // What the keyboard goes to after the pencil.
    property Item next: null
    // What the app puts to the right of the name.
    property alias trailing: extras.data
    // The documents open in the app's window, {key, name} in the order they were
    // opened, and the one shown here.
    property var tabs: []
    property string tabKey: ""
    readonly property bool tabbed: tabs.length > 1

    signal renameRequested()
    signal tabChosen(string key)
    signal menuChosen(string key)

    // Opens the gear's list, with the keys on its first choice.
    function openMenu() {
        menuList.visible = true
        menuItems.itemAt(0)?.forceActiveFocus()
    }

    function closeMenu() {
        if (!menuList.visible)
            return
        menuList.visible = false
        gear.forceActiveFocus()
    }

    following: tabbed && tabItems.count > 0 ? tabItems.itemAt(0) : pencil

    // Between the name of the app and that of the document, on the dark green.
    Rectangle {
        id: divider

        visible: bar.contentOnDark
        anchors.verticalCenter: parent.verticalCenter
        width: visible ? 2 : 0
        height: 30
        radius: 1
        color: Theme.onDark
        opacity: 0.45
    }

    Row {
        id: tabRow

        visible: bar.tabbed
        x: divider.width > 0 ? divider.width + 16 : 0
        anchors.verticalCenter: parent.verticalCenter
        spacing: 10

        Repeater {
            id: tabItems

            model: bar.tabbed ? bar.tabs : []

            delegate: BarButton {
                id: tab

                required property var modelData
                required property int index

                objectName: "documentTab-" + modelData.key
                width: Math.min(implicitWidth, 280)
                text: modelData.name
                checked: modelData.key === bar.tabKey
                KeyNavigation.tab: index + 1 < tabItems.count ? tabItems.itemAt(index + 1) : pencil
                KeyNavigation.backtab: index > 0 ? tabItems.itemAt(index - 1) : bar.switchButton
                KeyNavigation.right: index + 1 < tabItems.count ? tabItems.itemAt(index + 1) : pencil
                KeyNavigation.left: index > 0 ? tabItems.itemAt(index - 1) : null
                onClicked: bar.tabChosen(modelData.key)
            }
        }
    }

    Text {
        id: label

        objectName: "documentName"
        visible: !bar.tabbed
        x: divider.width > 0 ? divider.width + 16 : 0
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, Math.max(80, bar.width - x - pencil.width - 24
                                                     - (extras.width > 0 ? extras.width + 12 : 0)
                                                     - (gear.visible ? gear.width + 16 : 0)
                                                     - (bar.twoRows ? 0 : bar.helpRoom)))
        textFormat: Text.PlainText
        elide: Text.ElideMiddle
        text: bar.name
        color: bar.contentOnDark ? Theme.onDark : Theme.text
        font.pixelSize: 19
        font.bold: true
    }
    Rectangle {
        id: pencil

        objectName: "renameDocument"
        anchors.left: bar.tabbed ? tabRow.right : label.right
        anchors.leftMargin: bar.tabbed ? 10 : 6
        anchors.verticalCenter: parent.verticalCenter
        width: 44
        height: 44
        radius: 8
        color: area.containsMouse ? (bar.contentOnDark ? Theme.fir : Theme.hover) : "transparent"
        border.color: bar.contentOnDark ? Theme.focusOnDark : Theme.focus
        border.width: activeFocus ? 3 : 0
        activeFocusOnTab: true
        KeyNavigation.tab: gear.visible ? gear : bar.helpButton
        KeyNavigation.backtab: bar.tabbed && tabItems.count > 0 ? tabItems.itemAt(tabItems.count - 1) : bar.switchButton

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                    || event.key === Qt.Key_Space) {
                if (!event.isAutoRepeat)
                    bar.renameRequested()
                event.accepted = true
            }
        }

        Text {
            anchors.centerIn: parent
            text: "✎"
            color: bar.contentOnDark ? Theme.onDark : Theme.muted
            font.pixelSize: 22
        }
        MouseArea {
            id: area

            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                pencil.forceActiveFocus()
                bar.renameRequested()
            }
        }
    }
    Row {
        id: extras

        anchors.left: pencil.right
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8
    }

    help: title
    helpSize: 44
    helpNext: bar.next
    helpPrevious: gear.visible ? gear : pencil

    // At the top right, in the first row, left of the ?: a small list of what more
    // there is.
    ToolButton {
        id: gear

        objectName: "documentGear"
        parent: bar
        // Not anchored: it is made before it is moved to the bar beside the ?.
        x: bar.helpButton.x - width - 8
        y: ((bar.twoRows ? Theme.barHeight - 4 : bar.height) - height) / 2
        visible: bar.menu.length > 0
        icon: "images/gear.svg"
        KeyNavigation.backtab: pencil
        KeyNavigation.tab: bar.helpButton
        KeyNavigation.right: bar.helpButton
        Keys.onDownPressed: bar.openMenu()
        onClicked: menuList.visible ? bar.closeMenu() : bar.openMenu()
    }

    FocusScope {
        id: menuList

        objectName: "documentMenu"
        parent: bar
        anchors.right: gear.right
        anchors.top: gear.bottom
        anchors.topMargin: 6
        z: 100
        visible: false
        width: Math.max(180, choices.implicitWidth + 24)
        height: choices.implicitHeight + 24

        Rectangle {
            anchors.fill: parent
            radius: 12
            color: Theme.panel
            border.color: Theme.line
        }

        // Away when the keys leave it, as when something else is pressed.
        onActiveFocusChanged: {
            if (!activeFocus)
                Qt.callLater(() => {
                    if (!menuList.activeFocus)
                        menuList.visible = false
                })
        }
        // A press on Esc closes the list, as a window that asks.
        Keys.onPressed: event => {
            if (event.key === Qt.Key_Escape) {
                if (!event.isAutoRepeat)
                    bar.closeMenu()
                event.accepted = true
            }
        }

        Column {
            id: choices

            x: 12
            y: 12
            spacing: 8

            Repeater {
                id: menuItems

                model: bar.menu

                delegate: BarButton {
                    required property var modelData
                    required property int index

                    objectName: "documentMenu-" + modelData.key
                    width: Math.max(implicitWidth, menuList.width - 24)
                    text: modelData.label
                    KeyNavigation.up: index > 0 ? menuItems.itemAt(index - 1) : gear
                    KeyNavigation.down: index + 1 < menuItems.count ? menuItems.itemAt(index + 1) : null
                    onClicked: {
                        menuList.visible = false
                        bar.menuChosen(modelData.key)
                    }
                }
            }
        }
    }
}
