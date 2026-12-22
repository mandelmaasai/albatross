pragma ComponentBehavior: Bound

import QtQuick

// Sets the date and time by hand, with a button above and below each number and
// nothing to write, so that it works with a finger alone. With the keys, Left and
// Right go from number to number, and Up and Down change it.
Sheet {
    id: sheet

    property int year: 2026
    property int month: 1
    property int day: 1
    property int hour: 0
    property int minute: 0

    // The window was closed, whether the clock was set or not.
    signal closed()

    function begin() {
        const now = new Date()
        year = now.getFullYear()
        month = now.getMonth() + 1
        day = now.getDate()
        hour = now.getHours()
        minute = now.getMinutes()
        visible = true
        dayField.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    function daysIn(year, month) {
        return new Date(year, month, 0).getDate()
    }

    // Goes round, as a clock does: after 59 comes 0.
    function around(value, step, first, last) {
        const count = last - first + 1
        return ((value - first + step) % count + count) % count + first
    }

    function change(part, step) {
        if (part === "day")
            day = around(day, step, 1, daysIn(year, month))
        else if (part === "month")
            month = around(month, step, 1, 12)
        else if (part === "year")
            year = Math.max(2024, Math.min(2099, year + step))
        else if (part === "hour")
            hour = around(hour, step, 0, 23)
        else
            minute = around(minute, step, 0, 59)
        day = Math.min(day, daysIn(year, month))
    }

    function set() {
        TimeZones.setTime(year, month, day, hour, minute)
        close()
    }

    objectName: "timeSetSheet"
    title: "Set the date and time"
    panelWidth: 700
    panelHeight: 430
    closable: true
    closeName: "closeTimeSet"
    onDismissed: close()

    Row {
        id: fields

        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 10

        Stepper {
            id: dayField

            part: "day"
            name: "Day"
            shown: String(sheet.day)
            KeyNavigation.right: monthField
        }
        Stepper {
            id: monthField

            part: "month"
            name: "Month"
            shown: Qt.locale("en_GB").monthName(sheet.month - 1, Locale.ShortFormat)
            KeyNavigation.left: dayField
            KeyNavigation.right: yearField
        }
        Stepper {
            id: yearField

            part: "year"
            name: "Year"
            shown: String(sheet.year)
            KeyNavigation.left: monthField
            KeyNavigation.right: hourField
        }
        // Room between the date and the time.
        Item {
            width: 14
            height: 1
        }
        Stepper {
            id: hourField

            part: "hour"
            name: "Hour"
            shown: Prefs.clock24 ? String(sheet.hour).padStart(2, "0")
                                 : (sheet.hour % 12 || 12) + (sheet.hour < 12 ? " AM" : " PM")
            KeyNavigation.left: yearField
            KeyNavigation.right: minuteField
        }
        Stepper {
            id: minuteField

            part: "minute"
            name: "Minute"
            shown: String(sheet.minute).padStart(2, "0")
            KeyNavigation.left: hourField
            KeyNavigation.right: setButton
        }
    }

    Text {
        anchors.left: parent.left
        anchors.right: setButton.left
        anchors.rightMargin: 16
        anchors.verticalCenter: setButton.verticalCenter
        wrapMode: Text.Wrap
        visible: TimeZones.automatic
        text: "The clock then stops setting itself over the internet."
        color: Theme.muted
        font.pixelSize: 15
    }
    BarButton {
        id: setButton

        objectName: "setTime"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        primary: true
        text: "Set the clock"
        KeyNavigation.left: minuteField
        KeyNavigation.up: minuteField
        onClicked: sheet.set()
    }

    // A number with a button above that makes it larger and one below that makes
    // it smaller. Holding a button goes on.
    component Stepper: Rectangle {
        id: field

        required property string part
        required property string name
        required property string shown

        width: part === "month" || part === "hour" ? 118 : part === "year" ? 112 : 96
        height: 238
        radius: 12
        color: Theme.panel
        border.color: activeFocus ? Theme.focus : Theme.line
        border.width: activeFocus ? 4 : 2
        activeFocusOnTab: true
        objectName: "step-" + part

        Keys.onUpPressed: sheet.change(part, 1)
        Keys.onDownPressed: sheet.change(part, -1)

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 10
            text: field.name
            color: Theme.muted
            font.pixelSize: 15
        }
        Arrow {
            y: 36
            stepper: field
            step: 1
            objectName: "up-" + field.part
        }
        Text {
            objectName: "shown-" + field.part
            anchors.horizontalCenter: parent.horizontalCenter
            y: 104
            text: field.shown
            color: Theme.text
            font.pixelSize: 26
            font.weight: Font.Medium
        }
        Arrow {
            y: 156
            stepper: field
            step: -1
            objectName: "down-" + field.part
        }
    }

    // A button above or below a number.
    component Arrow: Rectangle {
        id: arrow

        required property Stepper stepper
        required property int step

        x: 10
        width: arrow.stepper.width - 20
        height: 60
        radius: 10
        color: press.pressed ? Theme.accentSoft : press.containsMouse ? Theme.hover : Theme.page

        Text {
            anchors.centerIn: parent
            text: arrow.step > 0 ? "▲" : "▼"
            color: Theme.button
            font.pixelSize: 22
        }
        MouseArea {
            id: press

            anchors.fill: parent
            hoverEnabled: true
            onPressed: {
                arrow.stepper.forceActiveFocus()
                sheet.change(arrow.stepper.part, arrow.step)
                again.interval = 450
                again.start()
            }
            onReleased: again.stop()
            onCanceled: again.stop()
        }
        Timer {
            id: again

            repeat: true
            onTriggered: {
                interval = 90
                sheet.change(arrow.stepper.part, arrow.step)
            }
        }
    }
}
