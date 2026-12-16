import QtQuick

// The window for one thing on deck: its name, where it comes from, when it is
// due, in which section it is, how far it has come, and comments.
Sheet {
    id: sheet

    // What is shown, copied from the thing when the window is opened. Nothing
    // is changed until it is saved.
    property var item: null
    property string place: ""
    // Whether there is somewhere to go to from here.
    property bool linked: false
    // "", or the id of a section.
    property string section: ""
    property string problem: ""
    // The way to write a date.
    readonly property var dateForm: /^\d{4}-\d{2}-\d{2}$/

    // The changes to make to one thing.
    signal saved(string id, var changes)
    signal goRequested(var item)
    signal closed()

    function todayPlus(days) {
        const day = new Date()
        day.setDate(day.getDate() + days)
        return Qt.formatDate(day, "yyyy-MM-dd")
    }

    function begin(thing, where, canGo) {
        item = thing
        place = where
        linked = canGo
        nameField.text = Deck.titleOf(thing)
        dueField.text = thing.due ?? ""
        comments.text = thing.comments ?? ""
        section = thing.section ?? ""
        lever.value = Deck.progressOf(thing)
        problem = ""
        visible = true
        nameField.forceActiveFocus()
    }

    function validDate(text) {
        if (text === "")
            return true
        if (!dateForm.test(text))
            return false
        const [year, month, day] = text.split("-").map(Number)
        const made = new Date(year, month - 1, day)
        return made.getFullYear() === year && made.getMonth() === month - 1
                && made.getDate() === day
    }

    // The changes that the window has now.
    function changes() {
        return { name: nameField.text.trim(), due: dueField.text.trim(),
                 comments: comments.text, section: section, progress: lever.value }
    }

    function save() {
        if (!validDate(dueField.text.trim())) {
            problem = "Write the date as year-month-day, such as 2026-12-31."
            dueField.forceActiveFocus()
            return false
        }
        if (nameField.text.trim() === "") {
            problem = "Give it a name."
            nameField.forceActiveFocus()
            return false
        }
        visible = false
        saved(item.id, changes())
        closed()
        return true
    }

    function cancel() {
        visible = false
        closed()
    }

    // What the list says for a thing with no category.
    readonly property string noCategory: "No category"

    readonly property var sectionNow: Deck.sectionList.find(entry => entry.id === section)

    // What was said is wrong no more when the name or the date is changed.
    Connections {
        target: dueField

        function onTextChanged() {
            sheet.problem = ""
        }
    }
    Connections {
        target: nameField

        function onTextChanged() {
            sheet.problem = ""
        }
    }

    objectName: "taskSheet"
    title: "Task"
    panelWidth: 640
    panelHeight: 580
    onDismissed: cancel()

    Column {
        anchors.fill: parent
        spacing: 12

        Field {
            id: nameField

            inputName: "taskName"
            width: parent.width
            placeholder: "Name"
            KeyNavigation.down: sheet.linked ? sourceLink : dueField
            onAccepted: sheet.save()
        }
        // Where it comes from. A link, if there is somewhere to go to.
        FocusScope {
            id: sourceLink

            objectName: "taskGo"
            width: parent.width
            height: 36
            activeFocusOnTab: sheet.linked
            KeyNavigation.up: nameField
            KeyNavigation.down: dueField

            function go() {
                const thing = sheet.item
                sheet.visible = false
                sheet.saved(thing.id, sheet.changes())
                sheet.closed()
                sheet.goRequested(thing)
            }

            Keys.onPressed: event => {
                if (sheet.linked && (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                                     || event.key === Qt.Key_Space)) {
                    if (!event.isAutoRepeat)
                        sourceLink.go()
                    event.accepted = true
                }
            }

            Rectangle {
                anchors.fill: parent
                radius: 8
                color: "transparent"
                border.color: sourceLink.activeFocus ? Theme.focus : "transparent"
                border.width: sourceLink.activeFocus ? 3 : 0
            }
            Text {
                objectName: "taskPlace"
                anchors.left: parent.left
                anchors.leftMargin: 8
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: sheet.place
                color: sheet.linked ? Theme.focus : Theme.muted
                font.pixelSize: 16
                font.underline: sheet.linked
            }
            MouseArea {
                anchors.fill: parent
                enabled: sheet.linked
                cursorShape: Qt.PointingHandCursor
                onClicked: sourceLink.go()
            }
        }
        Row {
            width: parent.width
            spacing: 8

            Field {
                id: dueField

                inputName: "taskDue"
                width: 180
                placeholder: "Due: 2026-12-31"
                KeyNavigation.up: sheet.linked ? sourceLink : nameField
                KeyNavigation.right: todayButton
                KeyNavigation.down: categoryChoice.visible ? categoryChoice : lever
                onAccepted: sheet.save()
            }
            BarButton {
                id: todayButton

                objectName: "taskToday"
                anchors.verticalCenter: parent.verticalCenter
                text: "Today"
                KeyNavigation.left: dueField
                KeyNavigation.right: tomorrowButton
                KeyNavigation.down: categoryChoice.visible ? categoryChoice : lever
                onClicked: dueField.text = sheet.todayPlus(0)
            }
            BarButton {
                id: tomorrowButton

                objectName: "taskTomorrow"
                anchors.verticalCenter: parent.verticalCenter
                text: "Tomorrow"
                KeyNavigation.left: todayButton
                KeyNavigation.right: noDueButton
                KeyNavigation.down: categoryChoice.visible ? categoryChoice : lever
                onClicked: dueField.text = sheet.todayPlus(1)
            }
            BarButton {
                id: noDueButton

                objectName: "taskNoDue"
                anchors.verticalCenter: parent.verticalCenter
                text: "No date"
                KeyNavigation.left: tomorrowButton
                KeyNavigation.down: categoryChoice.visible ? categoryChoice : lever
                onClicked: dueField.text = ""
            }
        }
        // The category: one of at most eight, in a list that rolls down.
        Row {
            width: parent.width
            height: 44
            spacing: 12
            visible: Deck.sectionList.length > 0
            z: 5

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "Category"
                color: Theme.label
                font.pixelSize: 16
            }
            Choice {
                id: categoryChoice

                objectName: "taskCategory"
                width: 280
                options: [sheet.noCategory].concat(Deck.sectionList.map(entry => entry.name))
                value: sheet.sectionNow ? sheet.sectionNow.name : sheet.noCategory
                KeyNavigation.up: dueField
                KeyNavigation.down: lever
                onChosen: name => {
                    const found = Deck.sectionList.find(entry => entry.name === name)
                    sheet.section = found ? found.id : ""
                }
            }
        }
        Text {
            text: "Progress"
            color: Theme.label
            font.pixelSize: 16
            font.bold: true
        }
        DeckLever {
            id: lever

            objectName: "taskStatus"
            width: parent.width
            KeyNavigation.up: categoryChoice.visible ? categoryChoice : dueField
            KeyNavigation.down: comments
            KeyNavigation.tab: comments
        }
        Rectangle {
            width: parent.width
            height: 110
            radius: 8
            color: Theme.panel
            border.color: comments.activeFocus ? Theme.focus : Theme.edge
            border.width: comments.activeFocus ? 3 : 2

            Text {
                anchors.fill: parent
                anchors.margins: 12
                visible: comments.text === ""
                text: "Comments"
                color: Theme.muted
                font.pixelSize: 16
            }
            Flickable {
                anchors.fill: parent
                anchors.margins: 12
                clip: true
                contentHeight: comments.contentHeight
                boundsBehavior: Flickable.StopAtBounds

                TextEdit {
                    id: comments

                    objectName: "taskComments"
                    width: parent.width
                    wrapMode: TextEdit.Wrap
                    color: Theme.text
                    selectionColor: Theme.selection
                    selectByMouse: true
                    font.pixelSize: 16
                    // Tab is not a letter here: it goes on to the buttons.
                    Keys.onTabPressed: cancelButton.forceActiveFocus()
                    Keys.onBacktabPressed: lever.forceActiveFocus()
                    Keys.onEscapePressed: sheet.cancel()
                }
            }
        }
        Text {
            objectName: "taskProblem"
            width: parent.width
            visible: sheet.problem !== ""
            wrapMode: Text.Wrap
            text: sheet.problem
            color: Theme.danger
            font.pixelSize: 15
        }
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancelButton

            objectName: "taskCancel"
            text: "Cancel"
            KeyNavigation.up: comments
            KeyNavigation.right: saveButton
            onClicked: sheet.cancel()
        }
        BarButton {
            id: saveButton

            objectName: "taskSave"
            checked: true
            text: "Save"
            KeyNavigation.up: comments
            KeyNavigation.left: cancelButton
            KeyNavigation.tab: nameField
            onClicked: sheet.save()
        }
    }
}
