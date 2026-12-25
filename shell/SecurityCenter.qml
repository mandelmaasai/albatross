pragma ComponentBehavior: Bound

import QtQuick
import "roles.js" as Roles

// Security Center, the last topic of Settings, only for an owner: how safe the computer and its
// profiles are, in one place, and the way to what can be made safer.
Column {
    id: center

    required property Profiles profiles

    // A profile was chosen, to change its password or encryption.
    signal profileRequested(var profile)
    // Updates was chosen.
    signal updatesRequested()

    // "good", "caution", "bad" or "unknown", and the colour of each.
    function shade(level) {
        return level === "good" ? Theme.ok : level === "caution" ? Theme.caution
             : level === "bad" ? Theme.danger : Theme.muted
    }

    function passwordWord(profile) {
        return profile.quality === "strong" ? "Strong" : profile.quality === "fair" ? "Fair"
                                                                                   : "Not known"
    }
    function passwordLevel(profile) {
        return profile.quality === "strong" ? "good" : profile.quality === "fair" ? "caution"
                                                                                 : "unknown"
    }
    function encryptionWord(profile) {
        return profile.encryption === "on" ? "On"
             : profile.encryption === "pending" ? "At next sign-in" : "Off"
    }
    function encryptionLevel(profile) {
        return profile.encryption === "on" ? "good"
             : profile.encryption === "pending" ? "caution" : "bad"
    }

    // Asked again each time the page is shown.
    property string firewall: ""
    onVisibleChanged: {
        if (visible)
            firewall = Machine.firewall()
    }
    Component.onCompleted: {
        if (visible)
            firewall = Machine.firewall()
    }

    readonly property var updates: {
        if (!Updater.available)
            return { word: "Only for the installed Albatross", level: "unknown" }
        switch (Updater.state) {
        case "checking":
            return { word: "Looking for updates…", level: "unknown" }
        case "current":
            return { word: "Up to date", level: "good" }
        case "found":
            return { word: "Updates are waiting", level: "bad" }
        case "installing":
            return { word: "Installing…", level: "unknown" }
        case "installed":
            return Updater.restart ? { word: "Restart to finish", level: "caution" }
                                   : { word: "Up to date", level: "good" }
        }
        return { word: "Not looked for yet", level: "caution" }
    }

    // What could be safer: each fair password, unencrypted profile and profile without a
    // code, and updates that wait.
    readonly property int toLookAt: {
        let count = (updates.level === "bad" || updates.level === "caution" ? 1 : 0)
                    + (firewall === "off" ? 1 : 0)
        for (const profile of profiles.list) {
            if (profile.quality === "fair")
                ++count
            if (profile.encryption !== "on")
                ++count
            if (!profile.code)
                ++count
        }
        return count
    }

    spacing: 16

    // A row that can be chosen, by pointer, touch, keyboard and gamepad.
    component Choice: Rectangle {
        id: choice

        signal chosen()

        height: 56
        radius: 8
        color: hover.hovered ? Theme.hover : "transparent"
        border.color: Theme.focus
        border.width: activeFocus ? 3 : 0
        activeFocusOnTab: true
        Keys.onPressed: event => {
            if (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter
                    && event.key !== Qt.Key_Space)
                return
            choice.chosen()
            event.accepted = true
        }

        HoverHandler {
            id: hover
        }
        TapHandler {
            onTapped: {
                choice.forceActiveFocus()
                choice.chosen()
            }
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: "›"
            color: Theme.muted
            font.pixelSize: 26
        }
    }

    // A word in a cell, in the colour of how good it is.
    component Cell: Text {
        property string level

        anchors.verticalCenter: parent.verticalCenter
        elide: Text.ElideRight
        textFormat: Text.PlainText
        color: center.shade(level)
        font.pixelSize: 16
        font.weight: Font.Medium
    }

    SettingsBlock {
        title: "Security overview"
        icon: "images/settings/security-center.svg"
        width: parent.width

        Text {
            objectName: "securitySummary"
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: center.toLookAt === 0 ? "Nothing to look at right now."
                : center.toLookAt === 1 ? "1 thing could be safer."
                : center.toLookAt + " things could be safer."
            color: Theme.text
            font.pixelSize: 18
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Only owners see this page."
            color: Theme.muted
            font.pixelSize: 15
        }
    }

    SettingsBlock {
        title: "Profiles"
        icon: "images/settings/profiles.svg"
        width: parent.width

        Column {
            id: table

            // The widths of the name and of the columns after it, with room for the arrow.
            readonly property real first: 120
            readonly property real column: Math.max(110, (width - first - 36) / 3)

            width: parent.width

            Row {
                height: 36

                Repeater {
                    model: ["Profile", "Password", "Encryption", "Code from the phone"]

                    Text {
                        required property string modelData
                        required property int index

                        width: index === 0 ? table.first : table.column
                        leftPadding: index === 0 ? 12 : 0
                        anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideRight
                        text: modelData
                        color: Theme.muted
                        font.pixelSize: 14
                    }
                }
            }
            Repeater {
                model: center.profiles.list

                Choice {
                    id: line

                    required property var modelData

                    objectName: "securityProfile-" + modelData.name
                    width: table.width
                    onChosen: center.profileRequested(modelData)

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: Theme.line
                    }
                    Row {
                        anchors.fill: parent

                        Column {
                            width: table.first
                            leftPadding: 12
                            anchors.verticalCenter: parent.verticalCenter

                            Text {
                                width: table.first - 16
                                elide: Text.ElideRight
                                textFormat: Text.PlainText
                                text: line.modelData.name
                                color: Theme.text
                                font.pixelSize: 17
                            }
                            Text {
                                text: Roles.name(line.modelData.role)
                                color: Theme.muted
                                font.pixelSize: 13
                            }
                        }
                        Cell {
                            objectName: "securityPassword-" + line.modelData.name
                            width: table.column
                            level: center.passwordLevel(line.modelData)
                            text: center.passwordWord(line.modelData)
                        }
                        Cell {
                            objectName: "securityEncryption-" + line.modelData.name
                            width: table.column
                            level: center.encryptionLevel(line.modelData)
                            text: center.encryptionWord(line.modelData)
                        }
                        Cell {
                            objectName: "securityCode-" + line.modelData.name
                            width: table.column
                            level: line.modelData.code ? "good" : "caution"
                            text: line.modelData.code ? "On" : "Off"
                        }
                    }
                }
            }
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Choose a profile to give it a new password or encrypt it. A password is judged "
                  + "by Debian's rules when it is set; \"Not known\" means it was set before. "
                  + "Each profile turns on its own code from the phone, under Profile."
            color: Theme.muted
            font.pixelSize: 15
        }
    }

    SettingsBlock {
        title: "Updates"
        icon: "images/settings/updates.svg"
        width: parent.width

        Choice {
            objectName: "securityUpdates"
            width: parent.width
            onChosen: center.updatesRequested()

            Text {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                text: "Albatross, Debian and Firefox"
                color: Theme.text
                font.pixelSize: 17
            }
            Cell {
                objectName: "securityUpdatesState"
                anchors.right: parent.right
                anchors.rightMargin: 40
                level: center.updates.level
                text: center.updates.word
            }
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Updates close holes that others could use to get in."
            color: Theme.muted
            font.pixelSize: 15
        }
    }

    SettingsBlock {
        title: "Firewall"
        icon: "images/settings/firewall.svg"
        width: parent.width

        Item {
            width: parent.width
            height: 56

            Text {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                text: "Connections from other computers"
                color: Theme.text
                font.pixelSize: 17
            }
            Cell {
                objectName: "securityFirewall"
                anchors.right: parent.right
                anchors.rightMargin: 12
                level: center.firewall === "on" ? "good" : center.firewall === "off" ? "bad" : "unknown"
                text: center.firewall === "on" ? "Refused"
                    : center.firewall === "off" ? "Let in" : "Only for the installed Albatross"
            }
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Other computers on the same network cannot reach this one unless it asked "
                  + "first. That also stops some things at home, such as streaming games to this "
                  + "computer with Steam, and KDE Connect."
            color: Theme.muted
            font.pixelSize: 15
        }
    }
}
