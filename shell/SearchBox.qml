pragma ComponentBehavior: Bound

import QtQuick
import "paths.js" as Paths
import "topics.js" as Topics

// The search box at the top of the home screen. It is small until it is clicked,
// touched or opened with Space. It looks for apps, for the topics of Settings,
// and for files and folders in Diggy by their names, and below those it shows
// searches on the internet that DuckDuckGo suggests. With the keyboard on the
// screen turned on (Settings, Devices, Keyboard), the open search also has a button that
// shows it, above the half circle.
FocusScope {
    id: search

    // Every app that can be opened.
    property var apps: []
    property var topics: []
    // The titles inside them, each as {name, topic}.
    property var blocks: []
    // How far the window reaches beyond the home screen, up and to the sides.
    property size edge: Qt.size(0, 0)
    property bool expanded: false
    // Whether the internet is searched too.
    property bool web: false
    // Whether a keyboard can be shown on the screen, which layout it has, where
    // its button is, and what that button blurs behind itself.
    property bool screenKeyboard: false
    // It is shown as soon as the box opens.
    property bool autoKeyboard: false
    property string layout: "us"
    property point keyboardSpot
    property Image backdrop: null
    // Whether the keyboard is shown.
    property bool typingOnScreen: false
    readonly property bool buttonShown: expanded && screenKeyboard
    // The highlighted result.
    property int current: 0
    // What is on this computer, then what the internet suggests, at most five of each.
    readonly property var here: expanded ? found(input.text) : []
    readonly property var results: here.concat(suggestions.list.map(
            text => ({ kind: "web", name: text, detail: "", picture: "images/search.svg" })))
    readonly property int most: 5

    // What is typed goes to the internet only from the open box, and only if
    // that is turned on.
    readonly property string sent: expanded && web ? input.text.trim() : ""
    onSentChanged: suggestions.ask(sent)

    signal picked(var result)
    // The keyboard is to go back to the icons.
    signal handedBack()
    // The pointer or a finger is on the box while it is small.
    signal touched()

    // The box or a row that the pointer was last seen on, and where. Qt also
    // reports a movement when something appears under a pointer at rest, which
    // must not move the highlight.
    property Item pointedItem: null
    property point pointer

    function pointerMoved(item, x, y) {
        const there = item.mapToItem(search, x, y)
        const moved = pointedItem === item
                    && (Math.abs(there.x - pointer.x) > 1 || Math.abs(there.y - pointer.y) > 1)
        pointedItem = item
        pointer = there
        return moved
    }

    // Highlights the small box.
    function enter() {
        pill.forceActiveFocus()
    }

    function open() {
        expanded = true
        current = 0
        input.forceActiveFocus()
        if (screenKeyboard && autoKeyboard)
            showKeyboard()
    }

    function close() {
        expanded = false
        typingOnScreen = false
        input.text = ""
    }

    function showKeyboard() {
        typingOnScreen = true
        board.shifted = false
    }

    function hideKeyboard() {
        typingOnScreen = false
        input.forceActiveFocus()
    }

    // Down past the last result lie the keyboard and its button.
    function downFromResults() {
        if (current < results.length - 1)
            ++current
        else if (typingOnScreen)
            board.begin()
        else if (buttonShown)
            keyboardButton.forceActiveFocus()
    }

    // What is written by the keyboard on the screen goes where the writing is.
    function write(added) {
        input.remove(input.selectionStart, input.selectionEnd)
        input.insert(input.cursorPosition, added)
    }

    function erase() {
        if (input.selectionStart !== input.selectionEnd)
            input.remove(input.selectionStart, input.selectionEnd)
        else if (input.cursorPosition > 0)
            input.remove(input.cursorPosition - 1, input.cursorPosition)
    }

    function leave() {
        close()
        handedBack()
    }

    // 0 when the name starts with what is looked for, 1 when a word in it does,
    // 2 when it is in there, and -1 when it is not.
    function rankOf(name, wanted) {
        const lower = name.toLowerCase()
        if (lower.startsWith(wanted))
            return 0
        if (!lower.includes(wanted))
            return -1
        return lower.split(/[\s\-_.()]+/).some(word => word.startsWith(wanted)) ? 1 : 2
    }

    // The best matches: the closest first, and among equals apps, then Settings,
    // then what is in Diggy.
    function found(text) {
        const wanted = text.trim().toLowerCase()
        if (wanted === "")
            return []
        const all = []
        for (const app of apps) {
            const ranks = [app.name].concat(app.also ?? []).map(name => rankOf(name, wanted))
                                    .filter(rank => rank >= 0)
            if (ranks.length > 0)
                all.push({ kind: "app", rank: Math.min(...ranks), order: 0, app: app,
                           name: app.name, detail: "App", glyph: app.glyph, tint: app.tint,
                           picture: app.picture ? app.picture
                                    : app.icon === "clock" ? "images/apps/clock.svg"
                                    : "images/apps/" + app.icon })
        }
        for (const topic of topics) {
            const rank = rankOf(topic, wanted)
            if (rank >= 0)
                all.push({ kind: "setting", rank: rank, order: 1, topic: topic, name: topic,
                           detail: "Settings", picture: Topics.icon(topic) })
        }
        for (const block of blocks) {
            const ranks = [block.name].concat(block.also ?? []).map(name => rankOf(name, wanted))
                                      .filter(rank => rank >= 0)
            const rank = ranks.length > 0 ? Math.min(...ranks) : -1
            if (rank >= 0)
                all.push({ kind: "setting", rank: rank, order: 1, topic: block.topic,
                           block: block.name, name: block.name, detail: "Settings, " + block.topic,
                           picture: Topics.icon(block.topic) })
        }
        for (const file of finder.find(wanted, most)) {
            all.push({ kind: "file", rank: file.rank, order: 2, path: file.path, name: file.name,
                       detail: (file.isFolder ? "Folder in " : "File in ") + file.folder,
                       picture: file.isFolder ? "images/folder-closed.svg"
                                              : Paths.fileIcon(file.name) })
        }
        // QML's sort does not keep the order of equals, so that is told too.
        all.forEach((entry, index) => entry.at = index)
        all.sort((a, b) => a.rank - b.rank || a.order - b.order || a.at - b.at)
        return all.slice(0, most)
    }

    function choose(index) {
        const result = results[index]
        if (!result)
            return
        close()
        picked(result)
    }

    // Nothing here lets a key through to the icons behind.
    Keys.onPressed: event => {
        if (event.key === Qt.Key_F11)
            return
        if (!search.expanded) {
            switch (event.key) {
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                if (!event.isAutoRepeat)
                    search.open()
                break
            case Qt.Key_Down:
            case Qt.Key_Left:
            case Qt.Key_Right:
            case Qt.Key_Tab:
            case Qt.Key_Backtab:
            case Qt.Key_Escape:
                search.handedBack()
                break
            }
        }
        event.accepted = true
    }

    Finder {
        id: finder
    }
    Suggestions {
        id: suggestions

        engine: Prefs.searchEngine
    }

    // While it is open, a click beside it closes it, and the pointer does not
    // move the highlight to what is behind.
    MouseArea {
        anchors.fill: parent
        anchors.margins: -Math.max(search.edge.width, search.edge.height)
        enabled: search.expanded
        visible: search.expanded
        hoverEnabled: true
        onClicked: search.leave()
    }

    Rectangle {
        id: pill

        objectName: "searchBox"
        anchors.horizontalCenter: parent.horizontalCenter
        y: 14 - search.edge.height
        width: search.expanded ? 440 : 220
        height: search.expanded ? 48 : 40
        radius: height / 2
        color: search.expanded || activeFocus ? Theme.panel : "#d9f5f5f4"
        // With results it is one of them that is highlighted.
        readonly property bool selected: activeFocus
                                         || (input.activeFocus && search.results.length === 0)
        border.color: selected ? Theme.focus : Theme.edge
        border.width: selected ? 4 : 1
        scale: activeFocus ? 1.08 : 1

        Behavior on width { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
        Behavior on scale { NumberAnimation { duration: 90 } }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            // Only when the mouse moves, as for the icons.
            onExited: search.pointedItem = null
            onPositionChanged: mouse => {
                if (search.pointerMoved(this, mouse.x, mouse.y)
                        && !search.expanded && !pill.activeFocus) {
                    search.touched()
                    search.enter()
                }
            }
            onClicked: search.open()
        }

        Image {
            id: glass

            x: 14
            anchors.verticalCenter: parent.verticalCenter
            source: "images/search.svg"
            sourceSize: Qt.size(20 * Pixels.stage, 20 * Pixels.stage)
            width: 20
            height: 20
        }
        Text {
            anchors.left: glass.right
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            visible: input.text === ""
            text: "Search"
            color: Theme.muted
            font.pixelSize: 17
        }
        TextInput {
            id: input

            // The keyboard that comes by itself is not wanted here: the search
            // has one of its own.
            property bool ownKeyboard: true

            objectName: "searchInput"
            anchors.left: glass.right
            anchors.leftMargin: 10
            anchors.right: parent.right
            anchors.rightMargin: 18
            anchors.verticalCenter: parent.verticalCenter
            visible: search.expanded
            clip: true
            color: Theme.text
            selectionColor: Theme.selection
            selectedTextColor: Theme.text
            selectByMouse: true
            font.pixelSize: 17
            onTextChanged: search.current = 0

            Keys.onPressed: event => {
                switch (event.key) {
                case Qt.Key_Down:
                case Qt.Key_Tab:
                    search.downFromResults()
                    break
                case Qt.Key_Up:
                case Qt.Key_Backtab:
                    search.current = Math.max(0, search.current - 1)
                    break
                case Qt.Key_Return:
                case Qt.Key_Enter:
                    if (!event.isAutoRepeat)
                        search.choose(search.current)
                    break
                case Qt.Key_Escape:
                    if (!event.isAutoRepeat)
                        search.leave()
                    break
                default: return
                }
                event.accepted = true
            }
        }
    }

    Rectangle {
        id: list

        objectName: "searchResults"
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: pill.bottom
        anchors.topMargin: 8
        width: 440
        // With the keyboard shown, what does not fit above it is scrolled to.
        height: Math.min(rows.height + 12,
                         search.typingOnScreen ? board.y - y - 8 : Number.MAX_VALUE)
        radius: 14
        color: Theme.panel
        border.color: Theme.edge
        visible: search.expanded && input.text.trim() !== ""

        // Between the rows, a click must not close the search.
        MouseArea {
            anchors.fill: parent
        }

        Flickable {
            id: scroller

            anchors.fill: parent
            anchors.margins: 6
            contentHeight: rows.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            // Keeps the highlighted result in sight.
            function reveal() {
                const line = entries.itemAt(search.current)
                if (!line)
                    return
                const bottom = line.y + line.height
                contentY = Math.max(0, Math.min(Math.max(contentY, bottom - height),
                                                search.current === 0 ? 0 : line.y))
            }
            onHeightChanged: reveal()

            Connections {
                target: search
                function onCurrentChanged() {
                    scroller.reveal()
                }
            }

        Column {
            id: rows

            width: scroller.width

            Text {
                objectName: "searchNothing"
                width: parent.width
                height: 48
                visible: search.results.length === 0 && !suggestions.waiting
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: "Nothing found"
                color: Theme.muted
                font.pixelSize: 17
            }

            Repeater {
                id: entries

                model: search.results

                delegate: Column {
                    id: line

                    required property int index
                    required property var modelData
                    readonly property bool online: modelData.kind === "web"

                    width: rows.width

                    Text {
                        objectName: line.online ? "searchOnline" : ""
                        visible: line.online && (line.index === 0
                                 || search.results[line.index - 1]?.kind !== "web")
                        leftPadding: 10
                        topPadding: line.index === 0 ? 4 : 8
                        bottomPadding: 4
                        text: "On the internet"
                        color: Theme.muted
                        font.pixelSize: 13
                    }
                    Rectangle {
                        id: row

                        // Not while the keyboard or its button has the highlight.
                        readonly property bool selected: line.index === search.current
                                                         && input.activeFocus
                        readonly property bool tinted: line.modelData.glyph !== undefined
                        readonly property string title: line.modelData.name
                        readonly property string detail: line.modelData.detail

                        objectName: "result-" + line.index
                        width: parent.width
                        height: line.online ? 38 : 52
                        radius: 10
                        color: selected ? Theme.accentSoft : "transparent"
                        border.color: Theme.focus
                        border.width: selected ? 3 : 0

                        Rectangle {
                            x: 10
                            anchors.verticalCenter: parent.verticalCenter
                            width: 36
                            height: 36
                            radius: 18
                            color: row.tinted ? line.modelData.tint : "transparent"

                            Image {
                                anchors.centerIn: parent
                                readonly property int size: line.online ? 18 : row.tinted ? 24 : 34
                                source: row.tinted
                                        ? "images/glyphs/" + line.modelData.glyph + ".svg"
                                        : line.modelData.picture
                                sourceSize: Qt.size(size * Pixels.stage, size * Pixels.stage)
                                width: size
                                height: size
                                fillMode: Image.PreserveAspectFit
                            }
                        }
                        Text {
                            x: 58
                            y: line.online ? (parent.height - height) / 2 : 6
                            width: parent.width - x - 12
                            elide: line.online ? Text.ElideRight : Text.ElideMiddle
                            textFormat: Text.PlainText
                            text: row.title
                            color: Theme.text
                            font.pixelSize: 17
                        }
                        Text {
                            x: 58
                            y: 30
                            width: parent.width - x - 12
                            visible: !line.online
                            elide: Text.ElideMiddle
                            textFormat: Text.PlainText
                            text: row.detail
                            color: Theme.muted
                            font.pixelSize: 13
                        }
                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            onExited: search.pointedItem = null
                            onPositionChanged: mouse => {
                                if (search.pointerMoved(this, mouse.x, mouse.y))
                                    search.current = line.index
                            }
                            onClicked: search.choose(line.index)
                        }
                    }
                }
            }
        }
        }
    }

    // The button for the keyboard on the screen, above the half circle.
    FocusScope {
        id: keyboardButton

        objectName: "keyboardButton"
        visible: search.buttonShown
        x: search.keyboardSpot.x - 29
        y: search.keyboardSpot.y - 29
        width: 58
        height: 58

        function toggle() {
            if (search.typingOnScreen) {
                search.hideKeyboard()
            } else {
                search.showKeyboard()
                board.begin()
            }
        }

        Keys.onPressed: event => {
            switch (event.key) {
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                if (!event.isAutoRepeat)
                    toggle()
                break
            case Qt.Key_Right:
            case Qt.Key_Down:
                if (search.typingOnScreen)
                    board.begin()
                break
            case Qt.Key_Up:
            case Qt.Key_Backtab:
            case Qt.Key_Escape:
                if (!event.isAutoRepeat)
                    input.forceActiveFocus()
                break
            default: return
            }
            event.accepted = true
        }

        Glass {
            picture: search.backdrop
            center: Qt.point(29, 29)
            radius: 29
            highlighted: keyboardButton.activeFocus
        }
        Image {
            anchors.centerIn: parent
            source: "images/keyboard.svg"
            sourceSize: Qt.size(31 * Pixels.stage, 31 * Pixels.stage)
            width: 31
            height: 31
        }
        // Clicked or touched, the writing keeps the focus.
        MouseArea {
            anchors.fill: parent
            onClicked: {
                if (search.typingOnScreen)
                    search.hideKeyboard()
                else
                    search.showKeyboard()
            }
        }
    }

    ScreenKeyboard {
        id: board

        objectName: "screenKeyboard"
        visible: search.typingOnScreen
        layout: search.layout
        room: search.width - 16
        width: implicitWidth
        height: implicitHeight
        // In the middle, over the half circle and its buttons, as on a telephone.
        x: (search.width - width) / 2
        y: search.height - height - 8
        onTyped: text => search.write(text)
        onErased: search.erase()
        onEntered: search.choose(search.current)
        // Copy and Paste, as in the apps. Nothing here goes on deck.
        tools: true
        deckChoice: false
        canCopy: input.selectedText !== ""
        canPaste: input.canPaste
        onCopyAsked: Typing.copy(input)
        onPasteAsked: Typing.paste(input)
        onClosed: search.hideKeyboard()
        onLeftUpwards: input.forceActiveFocus()
    }
}
