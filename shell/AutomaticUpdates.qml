import QtQuick

// What is updated by itself, in the window Automatic updates, opened from Settings
// by the switch under Updates in About: System, which is Albatross and Debian together,
// and Firefox, which are the same for the whole computer and only an owner changes
// (update automatic-set, installed once a day by albatross-automatic.timer); and the
// profile's own apps, which Albatross updates while it runs.
Column {
    id: block

    required property Profiles profiles
    readonly property bool owner: profiles.owner
    readonly property var chosen: Updater.automatic
    property string problem: ""

    // The first box that can be changed, when the window opens.
    function focusFirst() {
        (systemBox.enabled ? systemBox : appsBox).forceActiveFocus()
    }

    // Up and Down among the boxes that can be changed.
    Keys.onPressed: event => {
        if (event.key !== Qt.Key_Up && event.key !== Qt.Key_Down)
            return
        const boxes = [systemBox, firefoxBox, appsBox].filter(box => box.enabled)
        const at = boxes.findIndex(box => box.activeFocus)
        const next = at + (event.key === Qt.Key_Down ? 1 : -1)
        if (at >= 0 && next >= 0 && next < boxes.length)
            boxes[next].forceActiveFocus()
        event.accepted = true
    }

    function when(seconds) {
        return new Date(seconds * 1000).toLocaleDateString(Qt.locale("en_GB"), "d MMMM")
    }

    // What was installed by itself last, said in a few words.
    function lastText() {
        const done = chosen.installed ?? []
        if (!chosen.when || done.length === 0)
            return ""
        const parts = done.map(line => {
            const [what, version] = line.split(" ")
            return what === "albatross" ? "Albatross " + version
                 : what === "firefox" ? "Firefox " + version
                 : what === "linux" ? "Linux " + version
                 : "Debian's updates"
        })
        return "Updated by itself on " + when(chosen.when) + ": " + parts.join(", ") + "."
    }

    spacing: 12

    Component.onCompleted: Updater.readAutomatic()

    Connections {
        target: Updater

        function onAutomaticFailed(problem) {
            block.problem = problem
        }
    }

    CheckBox {
        id: systemBox

        objectName: "automaticSystem"
        width: parent.width
        enabled: block.owner && Updater.available
        checked: block.chosen.system === true
        text: "System"
        about: "Albatross and Debian, with their security updates, once a day."
        onToggled: {
            block.problem = ""
            Updater.setAutomatic(!checked, block.chosen.firefox === true)
        }
    }
    CheckBox {
        id: firefoxBox

        objectName: "automaticFirefox"
        width: parent.width
        enabled: block.owner && Updater.available
        checked: block.chosen.firefox === true
        text: "Firefox"
        about: "When it is closed. It often gets holes that others could use to get in."
        onToggled: {
            block.problem = ""
            Updater.setAutomatic(block.chosen.system === true, !checked)
            // Also the question when it starts, if that was turned away before.
            if (!checked)
                Prefs.firefoxUpdates = true
        }
    }
    CheckBox {
        id: appsBox

        objectName: "automaticApps"
        width: parent.width
        checked: Prefs.appsUpdate
        text: "Apps"
        about: "Your apps from Flathub, once a day. A notice tells which were updated."
        onToggled: Prefs.appsUpdate = !Prefs.appsUpdate
    }
    Text {
        objectName: "automaticNote"
        width: parent.width
        wrapMode: Text.Wrap
        visible: text !== ""
        textFormat: Text.PlainText
        text: !Updater.available ? "This works in the installed Albatross."
              : !block.owner ? "Only an owner can change System and Firefox."
              : ""
        color: Theme.muted
        font.pixelSize: 15
    }
    Text {
        objectName: "automaticLast"
        width: parent.width
        wrapMode: Text.Wrap
        visible: text !== ""
        textFormat: Text.PlainText
        text: block.lastText()
        color: Theme.label
        font.pixelSize: 15
    }
    Text {
        objectName: "automaticProblem"
        width: parent.width
        wrapMode: Text.Wrap
        visible: block.problem !== ""
        textFormat: Text.PlainText
        text: block.problem
        color: Theme.danger
        font.pixelSize: 15
    }
}
