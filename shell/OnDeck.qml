pragma ComponentBehavior: Bound

import QtQuick
import "paths.js" as Paths
import "chats.js" as Chats
import "drives.js" as Drives
import "mail.js" as Mail

// On Deck: everything that has been marked to be dealt with, in one table. It
// has two tabs, Active and Complete. A thing is opened in a window of its own to
// be worked on: name, where it comes from, due date, category, how far it has
// come, and comments. The table can be sorted by each column, and can be shown
// by category or in one list with the icon of the category on each row.
FocusScope {
    id: onDeck

    objectName: "ondeck"

    // "active" or "complete".
    property string tab: "active"
    readonly property bool grouped: Prefs.deckGrouped
    readonly property string sortKey: Prefs.deckSort
    readonly property bool sortTurned: Prefs.deckTurned
    // Today, as the due dates are written.
    property string today: Qt.formatDate(new Date(), "yyyy-MM-dd")

    readonly property var shown: sorted(Deck.items.filter(item => (Deck.progressOf(item) >= 100)
                                                          === (tab === "complete")))
    readonly property int activeCount: Deck.items.filter(item => Deck.progressOf(item) < 100).length
    readonly property int completeCount: Deck.items.length - activeCount

    // What the list shows: things, and when grouped also the categories.
    readonly property var entries: {
        const tasks = item => ({ type: "task", item: item })
        if (!grouped)
            return shown.map(tasks)
        const result = []
        const known = Deck.sectionList
        for (const section of known) {
            const inside = shown.filter(item => item.section === section.id)
            // An empty category is shown among those to do, so that it can be changed.
            if (inside.length > 0 || tab === "active") {
                result.push({ type: "section", section: section, count: inside.length })
                for (const item of inside)
                    result.push(tasks(item))
            }
        }
        const rest = shown.filter(item => !known.some(section => section.id === item.section))
        if (rest.length > 0) {
            if (known.length > 0)
                result.push({ type: "section", section: null, count: rest.length })
            for (const item of rest)
                result.push(tasks(item))
        }
        return result
    }

    // How wide the columns are. The name takes what is left.
    readonly property int tickWidth: 60
    readonly property int sectionSlot: grouped ? 0 : 44
    // How far the tasks under a category stand in from its heading.
    readonly property int indent: grouped && Deck.sectionList.length > 0 ? 20 : 0
    readonly property int lead: indent + tickWidth + sectionSlot + 36 + 14
    readonly property int sourceWidth: list.width >= 760 ? 180 : 0
    readonly property int dueWidth: 150
    readonly property int statusWidth: 170
    readonly property int removeWidth: 52
    readonly property int nameWidth: list.width - lead - sourceWidth - dueWidth - statusWidth
                                     - removeWidth - 8

    signal homeClicked()
    // A file, mail or chat in the list was chosen.
    signal openRequested(var item)

    function fileName(path) {
        return path.substring(path.lastIndexOf("/") + 1)
    }

    function title(item) {
        return Deck.titleOf(item)
    }

    function service(item) {
        const list = item.kind === "mail" ? Mails.list : item.kind === "cloud" ? Drives.list : Chats.list
        return list.find(entry => entry.key === item.service)
    }

    // Where it is from.
    function place(item) {
        if (item.kind === "note")
            return item.source ? "Note from " + item.source : "On Deck"
        if (item.kind === "cloud")
            return [service(item)?.name ?? item.service]
                    .concat((item.trail ?? []).map(step => step.name)).join(" › ")
        if (item.kind !== "file")
            // An email account that is removed has no name any more.
            return service(item)?.name ?? (item.kind === "mail" ? "Emails" : item.service)
        // The folders between the document area and the file.
        const parts = item.path.split("/")
        const inside = parts.slice(parts.indexOf("Albatross") + 1, -1)
        return ["Computer"].concat(inside).join(" › ")
    }

    // Whether there is somewhere to go to: a file, mail or message, or the
    // document that a note was written in.
    function canGo(item) {
        return item.kind !== "note" || !!item.from
    }

    function goTo(item) {
        openRequested(item.kind === "note" ? { kind: "file", path: item.from, id: item.id } : item)
    }

    function sectionOf(item) {
        return Deck.sectionList.find(section => section.id === item.section)
    }

    // The date for a person: today and tomorrow in words.
    function dueText(due) {
        if (!due)
            return ""
        const tomorrow = new Date()
        tomorrow.setDate(tomorrow.getDate() + 1)
        if (due === today)
            return "Today"
        if (due === Qt.formatDate(tomorrow, "yyyy-MM-dd"))
            return "Tomorrow"
        const [year, month, day] = due.split("-").map(Number)
        const date = new Date(year, month - 1, day)
        return date.toLocaleDateString(Qt.locale("en_GB"),
                                       year === new Date().getFullYear() ? "d MMM" : "d MMM yyyy")
    }

    function overdue(item) {
        return !!item.due && item.due < today && Deck.progressOf(item) < 100
    }

    function sortValue(item, key) {
        switch (key) {
        case "name": return title(item).toLowerCase()
        case "source": return place(item).toLowerCase()
        case "due": return item.due ?? ""
        case "status": return Deck.progressOf(item)
        case "category": return (sectionOf(item)?.name ?? "").toLowerCase()
        }
        return ""
    }

    // In the order chosen. Without one, the newest are first. What has no value
    // for the column, such as no due date, comes last whichever way it goes.
    function sorted(items) {
        if (sortKey === "")
            return items
        const turn = sortTurned ? -1 : 1
        return items.slice().sort((a, b) => {
            const x = sortValue(a, sortKey)
            const y = sortValue(b, sortKey)
            if (x === "" && y === "")
                return 0
            if (x === "")
                return 1
            if (y === "")
                return -1
            return (x < y ? -1 : x > y ? 1 : 0) * turn
        })
    }

    // The first choice sorts, the second turns it round, the third goes back to
    // the newest first.
    function sortBy(key) {
        if (sortKey !== key) {
            Prefs.deckSort = key
            Prefs.deckTurned = false
        } else if (!sortTurned) {
            Prefs.deckTurned = true
        } else {
            Prefs.deckSort = ""
            Prefs.deckTurned = false
        }
    }

    // Changes the list and keeps the highlight where it was.
    function change(action) {
        const at = list.currentIndex
        action()
        list.currentIndex = Math.min(Math.max(0, at), list.count - 1)
    }

    function showTab(name) {
        tab = name
        list.currentIndex = 0
    }

    // The section that the highlighted row is in, for a new thing.
    function currentSection() {
        const entry = entries[list.currentIndex]
        if (!grouped || !entry)
            return ""
        return entry.type === "section" ? (entry.section?.id ?? "") : (entry.item.section ?? "")
    }

    // The picture of where a task is from: the icon of the service, of the file, or a
    // page for a task written here.
    function sourcePicture(item) {
        if (["mail", "chat", "cloud"].includes(item.kind))
            return { service: service(item)?.icon ?? "" }
        if (item.kind === "file")
            return { image: item.folder ? "images/apps/files.svg" : Paths.fileIcon(title(item)) }
        return { image: "images/deck/note.svg" }
    }

    function openTask(item) {
        taskSheet.begin(item, place(item), canGo(item), sourcePicture(item))
    }

    function editSection(section) {
        sectionSheet.editing = section.id
        sectionSheet.taken = Deck.sectionList.filter(other => other.id !== section.id)
                .map(other => other.name)
        sectionSheet.begin("edit", section.name, section.glyph, section.tint)
    }

    // What the highlighted row does when it is chosen.
    function choose(entry) {
        if (entry.type === "section") {
            if (entry.section)
                editSection(entry.section)
        } else {
            openTask(entry.item)
        }
    }

    Component.onCompleted: {
        today = Qt.formatDate(new Date(), "yyyy-MM-dd")
        list.forceActiveFocus()
        welcome.showIfDue()
    }

    Keys.onEscapePressed: event => {
        if (!event.isAutoRepeat)
            topBar.homeButton.startClosing()
    }

    // Warm, light paper, with a forest of hills and spruces along the bottom.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: "#fbfaf7" }
            GradientStop { position: 1; color: "#f2f0e9" }
        }

        Image {
            objectName: "deckForest"
            anchors.bottom: parent.bottom
            width: parent.width
            height: width * 280 / 1600
            source: "images/deck/forest.svg"
            sourceSize: Qt.size(width, height)
            asynchronous: true
        }
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    AppBar {
        id: topBar

        width: parent.width
        title: "On Deck"
        icon: "images/apps/ondeck.png"
        homeObjectName: "homeButton"
        following: newButton
        previous: list
        help: title
        tour: true
        about: true
        helpPrevious: clearButton.visible ? clearButton : newButton
        helpNext: activeTab
        onHomeClicked: onDeck.homeClicked()
        onHelpChosen: key => {
            if (key === "tour")
                tour.begin(topBar.helpButton)
            else if (key === "about")
                aboutSheet.begin(topBar.helpButton)
        }

        BarButton {
            id: newButton

            objectName: "deckNew"
            anchors.verticalCenter: parent.verticalCenter
            text: "+ New"
            checked: true
            KeyNavigation.tab: clearButton.visible ? clearButton : topBar.helpButton
            KeyNavigation.backtab: topBar.switchButton
            KeyNavigation.down: activeTab
            onClicked: newSheet.ask()
        }
        BarButton {
            id: clearButton

            objectName: "deckClear"
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            visible: onDeck.tab === "complete" && onDeck.completeCount > 0
            text: "Clear complete"
            KeyNavigation.tab: topBar.helpButton
            KeyNavigation.backtab: newButton
            onClicked: {
                onDeck.change(() => Deck.clearDone())
                list.forceActiveFocus()
            }
        }
    }

    // The tabs, and whether to show the sections.
    Item {
        id: controls

        anchors.top: topBar.bottom
        anchors.topMargin: 10
        anchors.horizontalCenter: parent.horizontalCenter
        width: list.width
        height: 44

        Row {
            id: tabs

            spacing: 8

            BarButton {
                id: activeTab

                objectName: "deckTabActive"
                text: "Active (" + onDeck.activeCount + ")"
                checked: onDeck.tab === "active"
                KeyNavigation.right: completeTab
                KeyNavigation.up: newButton
                KeyNavigation.down: headerName
                KeyNavigation.tab: completeTab
                KeyNavigation.backtab: topBar.helpButton
                onClicked: {
                    forceActiveFocus()
                    onDeck.showTab("active")
                }
            }
            BarButton {
                id: completeTab

                objectName: "deckTabComplete"
                text: "Complete (" + onDeck.completeCount + ")"
                checked: onDeck.tab === "complete"
                KeyNavigation.left: activeTab
                KeyNavigation.right: groupBox
                KeyNavigation.up: newButton
                KeyNavigation.down: headerName
                KeyNavigation.tab: groupBox
                KeyNavigation.backtab: activeTab
                onClicked: {
                    forceActiveFocus()
                    onDeck.showTab("complete")
                }
            }
        }
        // A box to tick: one table with the categories as headings, or one list.
        FocusScope {
            id: groupBox

            objectName: "deckGroup"
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: label.implicitWidth + 62
            height: 44
            activeFocusOnTab: true
            KeyNavigation.left: completeTab
            KeyNavigation.up: newButton
            KeyNavigation.down: headerName
            KeyNavigation.tab: headerCategory.visible ? headerCategory : headerName
            KeyNavigation.backtab: completeTab

            function flip() {
                Prefs.deckGrouped = !Prefs.deckGrouped
            }

            Keys.onPressed: event => {
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                    || event.key === Qt.Key_Space) {
                    if (!event.isAutoRepeat)
                        flip()
                    event.accepted = true
                }
            }

            Rectangle {
                anchors.fill: parent
                radius: 10
                color: "transparent"
                border.color: groupBox.activeFocus ? Theme.focus : "transparent"
                border.width: groupBox.activeFocus ? 3 : 0
            }
            Rectangle {
                id: box

                x: 10
                anchors.verticalCenter: parent.verticalCenter
                width: 26
                height: 26
                radius: 6
                color: onDeck.grouped ? Theme.accent : Theme.panel
                border.color: onDeck.grouped ? Theme.accent : Theme.button
                border.width: 2

                Text {
                    anchors.centerIn: parent
                    visible: onDeck.grouped
                    text: "✓"
                    color: Theme.onDark
                    font.pixelSize: 18
                    font.bold: true
                }
            }
            Text {
                id: label

                anchors.left: box.right
                anchors.leftMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                text: "Group by category"
                color: Theme.text
                font.pixelSize: 16
            }
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    groupBox.forceActiveFocus()
                    groupBox.flip()
                }
            }
        }
    }

    // What the columns are called. Choosing one sorts by it.
    Item {
        id: headers

        anchors.top: controls.bottom
        anchors.topMargin: 4
        anchors.horizontalCenter: parent.horizontalCenter
        width: list.width
        height: 34

        SortHeader {
            id: headerCategory

            objectName: "sort-category"
            x: onDeck.tickWidth
            width: 90
            visible: !onDeck.grouped
            text: "Category"
            key: "category"
            sortedBy: onDeck.sortKey
            turned: onDeck.sortTurned
            KeyNavigation.right: headerName
            KeyNavigation.up: groupBox
            KeyNavigation.down: list
            KeyNavigation.tab: headerName
            KeyNavigation.backtab: groupBox
            onChosen: onDeck.sortBy("category")
        }
        SortHeader {
            id: headerName

            objectName: "sort-name"
            x: onDeck.lead
            width: onDeck.nameWidth
            text: "Name"
            key: "name"
            sortedBy: onDeck.sortKey
            turned: onDeck.sortTurned
            KeyNavigation.left: headerCategory
            KeyNavigation.right: onDeck.sourceWidth > 0 ? headerSource : headerDue
            KeyNavigation.up: activeTab
            KeyNavigation.down: list
            KeyNavigation.tab: onDeck.sourceWidth > 0 ? headerSource : headerDue
            KeyNavigation.backtab: headerCategory.visible ? headerCategory : groupBox
            onChosen: onDeck.sortBy("name")
        }
        SortHeader {
            id: headerSource

            objectName: "sort-source"
            x: onDeck.lead + onDeck.nameWidth
            width: onDeck.sourceWidth
            visible: onDeck.sourceWidth > 0
            text: "Source"
            key: "source"
            sortedBy: onDeck.sortKey
            turned: onDeck.sortTurned
            KeyNavigation.left: headerName
            KeyNavigation.right: headerDue
            KeyNavigation.up: activeTab
            KeyNavigation.down: list
            KeyNavigation.tab: headerDue
            KeyNavigation.backtab: headerName
            onChosen: onDeck.sortBy("source")
        }
        SortHeader {
            id: headerDue

            objectName: "sort-due"
            x: onDeck.lead + onDeck.nameWidth + onDeck.sourceWidth
            width: onDeck.dueWidth
            text: "Due date"
            key: "due"
            sortedBy: onDeck.sortKey
            turned: onDeck.sortTurned
            KeyNavigation.left: onDeck.sourceWidth > 0 ? headerSource : headerName
            KeyNavigation.right: headerStatus
            KeyNavigation.up: activeTab
            KeyNavigation.down: list
            KeyNavigation.tab: headerStatus
            KeyNavigation.backtab: onDeck.sourceWidth > 0 ? headerSource : headerName
            onChosen: onDeck.sortBy("due")
        }
        SortHeader {
            id: headerStatus

            objectName: "sort-status"
            x: onDeck.lead + onDeck.nameWidth + onDeck.sourceWidth + onDeck.dueWidth
            width: onDeck.statusWidth
            text: "Status"
            key: "status"
            sortedBy: onDeck.sortKey
            turned: onDeck.sortTurned
            KeyNavigation.left: headerDue
            KeyNavigation.up: activeTab
            KeyNavigation.down: list
            KeyNavigation.tab: list
            KeyNavigation.backtab: headerDue
            onChosen: onDeck.sortBy("status")
        }
    }

    ListView {
        id: list

        objectName: "deckList"
        anchors.top: headers.bottom
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.margins: 16
        anchors.topMargin: 4
        width: Math.min(1100, parent.width - 32)
        clip: true
        spacing: 8
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true
        KeyNavigation.tab: topBar.homeButton
        KeyNavigation.backtab: headerStatus
        model: onDeck.entries

        Keys.onPressed: event => {
            const entry = onDeck.entries[currentIndex]
            if (event.key === Qt.Key_Up && currentIndex <= 0) {
                headerName.forceActiveFocus()
                event.accepted = true
                return
            }
            if (!entry)
                return
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                if (!event.isAutoRepeat)
                    onDeck.choose(entry)
            } else if (event.key === Qt.Key_Space && entry.type === "task") {
                if (!event.isAutoRepeat) {
                    const done = Deck.progressOf(entry.item) >= 100
                    onDeck.change(() => Deck.setDone(entry.item.id, !done))
                }
            } else if ((event.key === Qt.Key_Delete || event.key === Qt.Key_Backspace)
                       && entry.type === "task") {
                if (!event.isAutoRepeat)
                    onDeck.change(() => Deck.remove(entry.item.id))
            } else {
                return
            }
            event.accepted = true
        }

        delegate: Rectangle {
            id: row

            required property var modelData
            required property int index
            readonly property bool isSection: modelData.type === "section"
            readonly property var item: modelData.item
            readonly property var section: modelData.section
            readonly property string name: isSection ? (section ? section.name : "No category")
                                                      : onDeck.title(item)
            readonly property int progress: isSection ? 0 : Deck.progressOf(item)
            readonly property bool complete: progress >= 100
            // The section of a thing, for its icon when they are not grouped.
            readonly property var own: isSection ? section : onDeck.sectionOf(item)

            readonly property bool current: ListView.isCurrentItem

            objectName: isSection ? "heading-" + name : "deck-" + name
            width: ListView.view.width
            height: isSection ? 56 : 68
            color: "transparent"

            // A category is a band in its own colour, faint; a task is a white card,
            // a little darker under the pointer, that stands in a little from the heading.
            Rectangle {
                objectName: row.isSection ? "" : "card-" + row.name
                x: row.isSection ? 0 : onDeck.indent
                width: parent.width - x
                height: parent.height
                radius: 14
                color: row.current ? Theme.accentSoft
                       : row.isSection ? Qt.alpha(row.section ? row.section.tint : Theme.edge, 0.16)
                       : rowMouse.containsMouse ? "#f7f6f2" : Theme.panel
                border.color: row.current && list.activeFocus ? Theme.focus
                              : row.isSection ? "transparent" : "#e8e6e0"
                border.width: row.current && list.activeFocus ? 3 : row.isSection ? 0 : 1

                // A faint shadow just under a card.
                Rectangle {
                    y: 2
                    z: -1
                    width: parent.width
                    height: parent.height
                    radius: parent.radius
                    visible: !row.isSection
                    color: "#0d000000"
                }
            }
            MouseArea {
                id: rowMouse

                anchors.fill: parent
                hoverEnabled: true
                // A task opens and a category is changed: the hand says so.
                cursorShape: row.isSection && !row.section ? Qt.ArrowCursor : Qt.PointingHandCursor
                onClicked: {
                    list.currentIndex = row.index
                    list.forceActiveFocus()
                    onDeck.choose(row.modelData)
                }
            }

            // A heading of a category.
            Item {
                anchors.fill: parent
                visible: row.isSection

                Rectangle {
                    id: sectionIcon

                    x: 14
                    anchors.verticalCenter: parent.verticalCenter
                    width: 36
                    height: 36
                    radius: 18
                    color: row.section ? row.section.tint : Theme.fir

                    Image {
                        anchors.centerIn: parent
                        source: row.section ? "images/glyphs/" + row.section.glyph + ".svg"
                                            : "images/glyphs/folder.svg"
                        sourceSize: Qt.size(22, 22)
                    }
                }
                Text {
                    anchors.left: sectionIcon.right
                    anchors.leftMargin: 12
                    anchors.right: editSectionArea.left
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: row.name + "  ·  " + (row.isSection ? row.modelData.count : 0)
                    color: Theme.text
                    font.pixelSize: 18
                    font.bold: true
                }
                Item {
                    id: editSectionArea

                    objectName: "editCategory-" + row.name
                    anchors.right: parent.right
                    width: 56
                    height: parent.height
                    visible: row.section !== null && row.section !== undefined

                    Image {
                        anchors.centerIn: parent
                        source: "images/deck/pencil.svg"
                        sourceSize: Qt.size(22, 22)
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            list.currentIndex = row.index
                            onDeck.editSection(row.section)
                        }
                    }
                }
            }

            // A thing to do. Its columns are placed as in the whole list, so that they
            // stand under the headings also when the card stands in.
            Item {
                anchors.fill: parent
                visible: !row.isSection

                // Ticks it off at once, or takes the tick back.
                Item {
                    id: tick

                    objectName: row.isSection ? "" : "done-" + row.name
                    x: onDeck.indent
                    width: onDeck.tickWidth
                    height: parent.height

                    Rectangle {
                        anchors.centerIn: parent
                        width: 30
                        height: width
                        radius: width / 2
                        color: row.complete ? Theme.accent : "transparent"
                        border.color: row.complete ? Theme.accent : Theme.button
                        border.width: 2

                        Text {
                            anchors.centerIn: parent
                            visible: row.complete
                            text: "✓"
                            color: Theme.onDark
                            font.pixelSize: 19
                            font.bold: true
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: onDeck.change(() => Deck.setDone(row.item.id, !row.complete))
                    }
                }

                // The icon of its section, when the sections are not headings.
                Rectangle {
                    id: categoryIcon

                    objectName: row.isSection ? "" : "category-" + row.name
                    x: onDeck.tickWidth
                    anchors.verticalCenter: parent.verticalCenter
                    width: 30
                    height: 30
                    radius: 15
                    visible: !onDeck.grouped && row.own !== undefined && row.own !== null
                    color: row.own ? row.own.tint : "transparent"
                    opacity: row.complete ? 0.5 : 1

                    Image {
                        anchors.centerIn: parent
                        source: row.own ? "images/glyphs/" + row.own.glyph + ".svg" : ""
                        sourceSize: Qt.size(20, 20)
                    }
                }
                Item {
                    id: picture

                    x: onDeck.indent + onDeck.tickWidth + onDeck.sectionSlot
                    anchors.verticalCenter: parent.verticalCenter
                    width: 36
                    height: 36
                    opacity: row.complete ? 0.5 : 1

                    Image {
                        anchors.centerIn: parent
                        visible: !row.isSection && (row.item.kind === "file" || row.item.kind === "note")
                        source: row.isSection || row.item.kind !== "file" ? "images/apps/ondeck.png"
                                : row.item.folder ? "images/apps/files.svg"
                                : Paths.fileIcon(row.name)
                        sourceSize: Qt.size(34, 34)
                    }
                    ServiceIcon {
                        anchors.centerIn: parent
                        visible: !row.isSection && ["mail", "chat", "cloud"].includes(row.item.kind)
                        icon: visible ? onDeck.service(row.item)?.icon ?? "" : ""
                        size: 34
                    }
                    // A mail that is starred or flagged at the service: a small circle up
                    // to the right, with the star or the flag.
                    Rectangle {
                        objectName: row.isSection ? "" : "mark-" + row.name
                        x: 22
                        y: -6
                        width: 22
                        height: 22
                        radius: 11
                        visible: !row.isSection && row.item.kind === "mail" && row.item.marked === true
                        color: "white"
                        border.color: Theme.line
                        border.width: 1

                        Image {
                            anchors.centerIn: parent
                            source: parent.visible
                                    ? "images/badges/" + (Mail.find(Mails.find(row.item.service)?.service
                                                                    ?? "")?.mark ?? "star") + ".svg"
                                    : ""
                            sourceSize: Qt.size(15, 15)
                        }
                    }
                }

                Text {
                    x: onDeck.lead
                    width: onDeck.nameWidth - 8
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: row.name
                    color: row.complete ? Theme.muted : Theme.text
                    // Smaller than the heading of its category, which stands above it.
                    font.pixelSize: 16
                    font.strikeout: row.complete
                }
                // Where it comes from, a link if there is somewhere to go to.
                Text {
                    id: source

                    readonly property bool linked: !row.isSection && onDeck.canGo(row.item)

                    objectName: row.isSection ? "" : "source-" + row.name
                    x: onDeck.lead + onDeck.nameWidth
                    width: Math.min(implicitWidth, onDeck.sourceWidth - 8)
                    visible: onDeck.sourceWidth > 0
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: row.isSection ? "" : onDeck.place(row.item)
                    color: linked ? Theme.action : Theme.muted
                    font.pixelSize: 15
                    font.weight: linked ? Font.Medium : Font.Normal
                    font.underline: linked && sourceMouse.containsMouse

                    MouseArea {
                        id: sourceMouse

                        anchors.fill: parent
                        enabled: source.linked
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: onDeck.goTo(row.item)
                    }
                }
                // When it is due, beside a calendar; a dash when it has no date.
                Image {
                    id: calendar

                    x: onDeck.lead + onDeck.nameWidth + onDeck.sourceWidth
                    anchors.verticalCenter: parent.verticalCenter
                    source: "images/deck/calendar.svg"
                    sourceSize: Qt.size(22, 22)
                    opacity: row.complete ? 0.5 : 1
                }
                Text {
                    objectName: row.isSection ? "" : "due-" + row.name
                    anchors.left: calendar.right
                    anchors.leftMargin: 8
                    width: onDeck.dueWidth - 38
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    text: row.isSection ? "" : onDeck.dueText(row.item.due)
                    color: !row.isSection && onDeck.overdue(row.item) ? Theme.danger : Theme.label
                    font.pixelSize: 15
                    font.bold: !row.isSection && onDeck.overdue(row.item)
                }
                Text {
                    anchors.left: calendar.right
                    anchors.leftMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !row.isSection && !row.item.due
                    text: "–"
                    color: Theme.muted
                    font.pixelSize: 15
                }
                // How far it has come.
                Item {
                    x: onDeck.lead + onDeck.nameWidth + onDeck.sourceWidth + onDeck.dueWidth
                    width: onDeck.statusWidth
                    height: parent.height

                    Rectangle {
                        id: bar

                        anchors.verticalCenter: parent.verticalCenter
                        width: 110
                        height: 6
                        radius: 3
                        color: Theme.line

                        Rectangle {
                            width: parent.width * row.progress / 100
                            height: parent.height
                            radius: 3
                            color: Theme.accent
                        }
                    }
                    Text {
                        objectName: row.isSection ? "" : "progress-" + row.name
                        anchors.left: bar.right
                        anchors.leftMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        text: row.progress + "%"
                        color: Theme.label
                        font.pixelSize: 14
                    }
                }

                // Takes it off the list. The file, mail or chat itself is left alone.
                Item {
                    id: removeArea

                    objectName: row.isSection ? "" : "remove-" + row.name
                    anchors.right: parent.right
                    width: onDeck.removeWidth
                    height: parent.height

                    Text {
                        anchors.centerIn: parent
                        text: "✕"
                        color: removeMouse.containsMouse ? Theme.danger : Theme.muted
                        font.pixelSize: 18
                    }
                    MouseArea {
                        id: removeMouse

                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: onDeck.change(() => Deck.remove(row.item.id))
                    }
                }
            }
        }
    }

    Text {
        anchors.centerIn: list
        width: Math.min(implicitWidth, list.width)
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        visible: list.count === 0
        text: onDeck.tab === "complete" ? "Nothing is complete yet."
              : "Nothing on deck.\nAdd files from Files and folders, messages with + On Deck, or star or flag a mail."
        color: Theme.muted
        font.pixelSize: 18
    }

    // What to make: a thing to do, or a category.
    Sheet {
        id: newSheet

        function ask() {
            visible = true
            newTask.forceActiveFocus()
        }

        objectName: "newSheet"
        title: "New"
        panelWidth: 460
        panelHeight: 210
        onDismissed: {
            visible = false
            list.forceActiveFocus()
        }

        Row {
            spacing: 12

            BarButton {
                id: newTask

                objectName: "deckNewTask"
                checked: true
                text: "Task"
                KeyNavigation.right: newCategory
                onClicked: {
                    newSheet.visible = false
                    sheet.ask("")
                }
            }
            BarButton {
                id: newCategory

                objectName: "deckNewCategory"
                enabled: Deck.sectionList.length < Deck.mostCategories
                text: "Category"
                KeyNavigation.left: newTask
                onClicked: {
                    newSheet.visible = false
                    sectionSheet.editing = ""
                    sectionSheet.taken = Deck.sectionList.map(other => other.name)
                    sectionSheet.begin("new", "", "", "")
                }
            }
        }
        Text {
            y: 70
            width: parent.width
            wrapMode: Text.Wrap
            text: "A task is something to do. A category is a name, a colour and a picture that tasks can be put under. There can be at most 8."
            color: Theme.muted
            font.pixelSize: 15
        }
    }

    // A name for a new task. It is worked on by clicking it.
    DeckSheet {
        id: sheet

        title: "New on deck"
        onAccepted: text => {
            Deck.add({ kind: "note", title: text, section: onDeck.currentSection() })
            list.currentIndex = 0
            list.forceActiveFocus()
        }
        onCancelled: list.forceActiveFocus()
    }

    GroupSheet {
        id: sectionSheet

        property string editing: ""

        prefix: "category"
        removeName: "deleteCategory"
        newTitle: "New category"
        editTitle: "Change the category"
        removeText: "Remove"
        placeholder: "Name of the category"
        onChosen: (name, glyph, tint) => {
            if (editing !== "")
                Deck.updateSection(editing, { name: name, glyph: glyph, tint: tint })
            else
                Deck.addSection({ name: name, glyph: glyph, tint: tint })
        }
        onUngrouped: Deck.removeSection(editing)
        onVisibleChanged: {
            if (!visible)
                list.forceActiveFocus()
        }
    }

    // Take a tour, under the ?: what On Deck is, how tasks and categories are made, and
    // what comes here from the other apps by itself or with a press.
    Tour {
        id: tour

        objectName: "deckTour"
        steps: [
            { target: null, title: "On Deck", pictures: ["images/apps/ondeck.png"],
              text: "Everything you want to deal with, in one list: tasks you write yourself, "
                    + "and files, messages and email from your other apps." },
            { target: newButton, title: "New tasks and categories",
              text: "Write a task here, or make a category: a name, a colour and a picture to "
                    + "group tasks under. You can have up to eight categories." },
            { target: headers, title: "Your tasks", sample: sampleTask,
              text: "Each row shows a task's category, name, where it comes from, due date and "
                    + "progress. Open a task to change these or add comments; the circle ticks it off." },
            { target: groupBox, title: "Group by category",
              text: "Ticked, tasks are listed under their categories. Unticked, they are one list: "
                    + "press a column name to sort by it." },
            { target: tabs, title: "Active and Complete",
              text: "Ticked-off tasks move to Complete. Clear complete takes them off the list." },
            { target: null, title: "From your other apps",
              pictures: ["images/apps/folders.png", "images/apps/inks.png", "images/apps/squid.png",
                         "images/keyboard.svg"],
              text: "Press On Deck in Files and folders, Inks or Squid to add a file, a passage or a "
                    + "message. Text you choose with the screen keyboard can be added the same way." },
            { target: null, title: "Starred and flagged email",
              pictures: ["images/apps/email.png", "images/badges/star.svg", "images/badges/flag.svg"],
              text: "Star or flag an email, in Emails, on your phone or on the web, and it appears "
                    + "here. Tick it off here and the star or flag goes away there too." },
            { target: topBar.helpButton, title: "Help",
              text: "Take this tour again from here whenever you like." }
        ]
    }

    // About On Deck, from the ?: the picture wider than in the other apps, with the
    // albatross on the rail.
    AboutSheet {
        id: aboutSheet

        app: "On Deck"
        picture: "images/welcome/ondeck-about.jpg"
        drawn: Qt.size(1332, 560)
        panelWidth: 760
        text: "Everything you want to deal with, in one list: tasks you write yourself, files "
              + "and messages from your other apps, and starred or flagged email."
    }

    // As On Deck is started, until it is turned off.
    Welcome {
        id: welcome

        objectName: "deckWelcome"
        picture: "images/welcome/ondeck.jpg"
        app: "ondeck"
        tourPlace: Qt.rect(646, 652, 380, 90)
        neverPlace: Qt.rect(666, 814, 336, 60)
        onTourWanted: tour.begin(list)
        onDismissed: list.forceActiveFocus()
    }

    // A made-up task in the tour, as a row in the list looks.
    Component {
        id: sampleTask

        Rectangle {
            height: 60
            radius: 14
            color: Theme.panel
            border.color: "#e8e6e0"
            border.width: 1

            Row {
                x: 14
                anchors.verticalCenter: parent.verticalCenter
                spacing: 12

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 26
                    height: 26
                    radius: 13
                    color: "transparent"
                    border.color: Theme.button
                    border.width: 2
                }
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 28
                    height: 28
                    radius: 14
                    color: Theme.action

                    Image {
                        anchors.centerIn: parent
                        source: "images/glyphs/home.svg"
                        sourceSize: Qt.size(18, 18)
                    }
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Pay the electricity bill"
                    color: Theme.text
                    font.pixelSize: 16
                }
                Image {
                    anchors.verticalCenter: parent.verticalCenter
                    source: "images/deck/calendar.svg"
                    sourceSize: Qt.size(20, 20)
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Friday"
                    color: Theme.label
                    font.pixelSize: 14
                }
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 60
                    height: 6
                    radius: 3
                    color: Theme.line

                    Rectangle {
                        width: parent.width * 0.4
                        height: parent.height
                        radius: 3
                        color: Theme.accent
                    }
                }
            }
        }
    }

    TaskSheet {
        id: taskSheet

        onSaved: (id, changes) => {
            const found = Deck.items.find(item => item.id === id)
            // A name that is what it would be anyway is not kept.
            if (found && changes.name === Deck.titleOf(Object.assign({}, found, { name: "" })))
                changes.name = ""
            onDeck.change(() => Deck.update(id, changes))
        }
        onGoRequested: item => onDeck.goTo(item)
        onClosed: list.forceActiveFocus()
    }
}
