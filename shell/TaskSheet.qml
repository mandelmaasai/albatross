import QtQuick

// The window for one thing on deck: its name in the middle of things, comments under it,
// and then when it is due, in which category it is, how far it has come and where it
// comes from, each with its label. A thing from another app can be opened from here.
Sheet {
    id: sheet

    // What is shown, copied from the thing when the window is opened. Nothing
    // is changed until it is saved.
    property var item: null
    property string place: ""
    // The picture of where it comes from: { image } or { service }.
    property var picture: ({})
    // Whether there is somewhere to go to from here.
    property bool linked: false
    // "", or the id of a section.
    property string section: ""
    property string problem: ""
    // The way to write a date.
    readonly property var dateForm: /^\d{4}-\d{2}-\d{2}$/
    // How wide the labels in front of the choices are.
    readonly property int labelWidth: 110

    // The changes to make to one thing.
    signal saved(string id, var changes)
    signal goRequested(var item)
    signal closed()

    function todayPlus(days) {
        const day = new Date()
        day.setDate(day.getDate() + days)
        return Qt.formatDate(day, "yyyy-MM-dd")
    }

    function begin(thing, where, canGo, from) {
        item = thing
        place = where
        linked = canGo
        picture = from ?? {}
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

    // Saves what has been changed and goes to the mail, file or message itself.
    function goToOriginal() {
        const thing = item
        visible = false
        saved(thing.id, changes())
        closed()
        goRequested(thing)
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
    panelWidth: 720
    panelHeight: form.implicitHeight + 64 + 24 + 20 + cancelButton.height + 24
    onDismissed: cancel()

    Column {
        id: form

        width: parent.width
        spacing: 14

        Field {
            id: nameField

            inputName: "taskName"
            width: parent.width
            placeholder: "Name"
            KeyNavigation.down: comments
            onAccepted: sheet.save()
        }
        Column {
            width: parent.width
            spacing: 6

            Text {
                text: "Comments"
                color: Theme.label
                font.pixelSize: 16
            }
            Rectangle {
                width: parent.width
                height: 90
                radius: Theme.fieldRadius
                color: Theme.panel
                border.color: comments.activeFocus ? Theme.focus : Theme.edge
                border.width: comments.activeFocus ? 3 : 2

                Flickable {
                    id: commentsView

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
                        // Tab is not a letter here: it goes on. Up on the first line and Down
                        // on the last leave too, so that a gamepad is not caught here.
                        Keys.onTabPressed: dueField.forceActiveFocus()
                        Keys.onBacktabPressed: nameField.forceActiveFocus()
                        Keys.onUpPressed: event => {
                            if (cursorRectangle.y < 1)
                                nameField.forceActiveFocus()
                            else
                                event.accepted = false
                        }
                        Keys.onDownPressed: event => {
                            if (cursorRectangle.y + cursorRectangle.height >= contentHeight - 1)
                                dueField.forceActiveFocus()
                            else
                                event.accepted = false
                        }
                        Keys.onEscapePressed: sheet.cancel()
                    }
                }
            }
        }
        Row {
            width: parent.width
            spacing: 8

            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: sheet.labelWidth
                text: "Due date"
                color: Theme.label
                font.pixelSize: 16
            }
            Field {
                id: dueField

                inputName: "taskDue"
                width: 170
                placeholder: "2026-12-31"
                KeyNavigation.up: comments
                KeyNavigation.right: todayButton
                KeyNavigation.down: categoryChoice.visible ? categoryChoice : lever
                onAccepted: sheet.save()
            }
            BarButton {
                id: todayButton

                objectName: "taskToday"
                anchors.verticalCenter: parent.verticalCenter
                text: "Today"
                KeyNavigation.up: comments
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
                KeyNavigation.up: comments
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
                KeyNavigation.up: comments
                KeyNavigation.left: tomorrowButton
                KeyNavigation.down: categoryChoice.visible ? categoryChoice : lever
                onClicked: dueField.text = ""
            }
        }
        // The category: one of at most eight, in a list that rolls down.
        Row {
            width: parent.width
            spacing: 8
            visible: Deck.sectionList.length > 0
            z: 5

            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: sheet.labelWidth
                text: "Category"
                color: Theme.label
                font.pixelSize: 16
            }
            Choice {
                id: categoryChoice

                objectName: "taskCategory"
                width: 300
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
        Row {
            width: parent.width
            spacing: 8

            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: sheet.labelWidth
                text: "Progress"
                color: Theme.label
                font.pixelSize: 16
                font.bold: true
            }
            DeckLever {
                id: lever

                objectName: "taskStatus"
                width: parent.width - sheet.labelWidth - 8
                KeyNavigation.up: categoryChoice.visible ? categoryChoice : dueField
                KeyNavigation.down: sheet.linked ? goButton : saveButton
                KeyNavigation.tab: sheet.linked ? goButton : cancelButton
            }
        }
        // Where it comes from, with its picture.
        Row {
            width: parent.width
            spacing: 8

            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: sheet.labelWidth
                text: "Source"
                color: Theme.label
                font.pixelSize: 16
            }
            Rectangle {
                width: Math.min(origin.implicitWidth + 36, parent.width - sheet.labelWidth - 8)
                height: 40
                radius: 20
                color: Theme.accentSoft

                Row {
                    id: origin

                    x: 14
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 10

                    Image {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: !!sheet.picture.image
                        source: sheet.picture.image ?? ""
                        sourceSize: Qt.size(24, 24)
                    }
                    ServiceIcon {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: !!sheet.picture.service
                        icon: sheet.picture.service ?? ""
                        size: 24
                    }
                    Text {
                        objectName: "taskPlace"
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(implicitWidth, sheet.panelWidth - 48 - sheet.labelWidth - 90)
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: sheet.place
                        color: Theme.text
                        font.pixelSize: 16
                    }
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
    // Goes to the mail, file or message itself, or the document a note was written in.
    BarButton {
        id: goButton

        objectName: "taskGo"
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        visible: sheet.linked
        activeFocusOnTab: sheet.linked
        text: "Open original"
        symbol: "images/deck/open.svg"
        KeyNavigation.up: lever
        KeyNavigation.right: cancelButton
        KeyNavigation.tab: cancelButton
        onClicked: sheet.goToOriginal()
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancelButton

            objectName: "taskCancel"
            text: "Cancel"
            KeyNavigation.up: lever
            KeyNavigation.left: sheet.linked ? goButton : null
            KeyNavigation.right: saveButton
            KeyNavigation.backtab: sheet.linked ? goButton : lever
            onClicked: sheet.cancel()
        }
        BarButton {
            id: saveButton

            objectName: "taskSave"
            checked: true
            text: "Save"
            KeyNavigation.up: lever
            KeyNavigation.left: cancelButton
            KeyNavigation.tab: nameField
            onClicked: sheet.save()
        }
    }
}
