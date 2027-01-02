pragma ComponentBehavior: Bound

import QtQuick
import "ports.js" as Ports
import "chats.js" as Chats
import "drives.js" as Drives
import "mail.js" as Mail
import "collectors.js" as Collectors
import "assistants.js" as AssistantList

// Security Control, the last topic of Settings, only for an owner. First what can be made
// safer, as a list of what to do, each row with how it is and the way to it; then the
// firewall, run from here with a picture of it and the rules added to it; and last, what is
// turned on that a company collects data through, gathered from where each was set up.
Column {
    id: center

    required property Profiles profiles

    // Profiles was chosen: to give profiles new passwords, encrypt them or turn on codes.
    signal profilesRequested()
    // Updates or Automatic updates was chosen: Updates in About, or the switch for
    // Automatic updates there.
    signal updatesRequested(string link)
    // Encrypt storage was chosen.
    signal diskRequested()
    // The screen lock was chosen, to set when the screen turns off and locks.
    signal screenRequested()
    // An arrow of the firewall was chosen, to add a rule for that way: "in" or "out".
    signal ruleRequested(string direction)
    // The firewall's switch was turned off, which asks first.
    signal firewallOffRequested()
    // Firewall was chosen in the overview, to go to the firewall's block.
    signal firewallRequested()
    // Change was chosen on a rule, at its place among the firewall's rules.
    signal changeRequested(int index, var rule)
    // Allow all outgoing traffic was chosen, to put Allow all outgoing traffic back.
    signal everythingRequested()

    // Back on the arrow, after its window.
    function focusArrow(direction) {
        firewallPicture.focusArrow(direction)
    }
    // Back on a row of what to do, after its window.
    function focusAction(key) {
        const row = actionRows.itemAt(actions.findIndex(entry => entry.key === key))
        if (row)
            row.forceActiveFocus()
    }
    // On the firewall's switch, after turning it off or on.
    function focusFirewall() {
        firewallSwitch.forceActiveFocus()
    }
    // The switch beside the firewall's heading: off asks first, on needs no password.
    function toggleFirewall() {
        if (!Firewall.available || Firewall.busy)
            return
        firewallProblem = ""
        if (firewall === "on") {
            firewallOffRequested()
        } else {
            turningOn = true
            Firewall.turn(true)
        }
    }
    // Back on a rule's row after its window, or on its arrow when the rule is gone.
    function focusRule(index, direction) {
        for (let i = 0; i < ruleRows.count; ++i) {
            const row = ruleRows.itemAt(i)
            if (row && row.entry.index === index) {
                row.forceActiveFocus()
                return
            }
        }
        focusArrow(direction)
    }

    // "good", "caution", "bad" or "unknown", and the colour of each.
    function shade(level) {
        return level === "good" ? Theme.ok : level === "caution" ? Theme.caution
             : level === "bad" ? Theme.danger : Theme.muted
    }

    // How many of the profiles are so: "1 of 3 profiles is encrypted", "All 3 profiles are
    // encrypted", "No profile is encrypted", or of one alone "The profile is encrypted".
    function share(count, total, noun, what) {
        if (total === 1)
            return "The " + noun + " is " + (count === 1 ? "" : "not ") + what
        if (count === total)
            return "All " + total + " " + noun + "s are " + what
        if (count === 0)
            return "No " + noun + " is " + what
        return count + " of " + total + " " + noun + "s " + (count === 1 ? "is " : "are ") + what
    }

    // Asked again each time the page is shown.
    readonly property string firewall: Firewall.state
    onVisibleChanged: {
        if (visible)
            Firewall.refresh()
    }
    Component.onCompleted: {
        if (visible)
            Firewall.refresh()
    }
    // How the rules are sorted: "" as they were added, or by a column, "name", "way",
    // "protocol", "port" or "from", up or down.
    property string sortBy: ""
    property bool sortUp: true
    // The place of the rule whose row is chosen, which its arrow in the picture shows, or -1.
    property int chosenRule: -1
    readonly property var chosen: chosenRule >= 0 ? Firewall.rules[chosenRule] ?? null : null

    // The columns of the rules, each with its share of the width.
    readonly property var columns: [
        { key: "name", label: "Name", share: 0.28 },
        { key: "way", label: "Direction", share: 0.17 },
        { key: "protocol", label: "Protocol", share: 0.16 },
        { key: "port", label: "Port", share: 0.12 },
        { key: "from", label: "From", share: 0.15 }
    ]
    // What a rule has in a column, in words.
    function cell(rule, key) {
        switch (key) {
        case "name": return rule.name
        case "way": return rule.direction === "in" ? "Incoming" : "Outgoing"
        case "protocol": return rule.protocol === "both" ? "TCP and UDP"
                              : rule.protocol === "all" ? "All" : rule.protocol.toUpperCase()
        case "port": return rule.port === "all" ? "All" : rule.port
        case "from": return rule.direction === "out" ? "–"
                          : rule.from === "local" ? "Home network" : "Anywhere"
        }
        return ""
    }
    // The rules in the order shown, each as {rule, index}, index being its place among the
    // firewall's rules. Ports are sorted as numbers; what is alike keeps the order it was
    // added in.
    readonly property var shownRules: {
        const list = Firewall.rules.map((rule, index) => ({ rule: rule, index: index }))
        if (sortBy === "")
            return list
        const number = rule => rule.port === "all" ? [0] : rule.port.split("-").map(Number)
        list.sort((a, b) => {
            let order = 0
            if (sortBy === "port") {
                const [a1, a2] = number(a.rule), [b1, b2] = number(b.rule)
                order = a1 - b1 || (a2 ?? a1) - (b2 ?? b1)
            } else {
                order = cell(a.rule, sortBy).localeCompare(cell(b.rule, sortBy))
            }
            return (sortUp ? order : -order) || a.index - b.index
        })
        return list
    }
    // A column's heading was chosen: sorted up by it, then down, then as added.
    function sortOn(key) {
        if (sortBy !== key) {
            sortBy = key
            sortUp = true
        } else if (sortUp) {
            sortUp = false
        } else {
            sortBy = ""
        }
    }

    // Why the firewall could not be turned on, until the next change. What needs the password
    // is told in its window.
    property string firewallProblem: ""
    property bool turningOn: false
    Connections {
        target: Firewall
        enabled: center.turningOn

        function onFailed(problem) {
            center.firewallProblem = problem
            center.turningOn = false
        }
        function onDone() {
            center.turningOn = false
        }
    }

    // The list of what to do, each as {key, title, state, level, link (the words of the way
    // to it), counted (false for what cannot be done yet)}.
    readonly property var actions: {
        const list = profiles.list
        const total = list.length
        const encrypted = list.filter(profile => profile.encryption === "on").length
        const strong = list.filter(profile => profile.quality === "strong").length
        const coded = list.filter(profile => profile.code).length
        const rows = [
            { key: "encryption", title: "Profile encryption", link: "Profiles",
              state: share(encrypted, total, "profile", "encrypted")
                     + (list.some(profile => profile.encryption === "pending")
                        ? ", more at the next sign-in" : ""),
              level: encrypted === total ? "good" : encrypted > 0 ? "caution" : "bad" },
            { key: "passwords", title: "Strong passwords", link: "Profiles",
              state: share(strong, total, "password", "strong"),
              level: strong === total ? "good" : "caution" },
            { key: "code", title: "Code from the phone", link: "Profiles",
              state: share(coded, total, "profile", "protected by one"),
              level: coded === total ? "good" : "caution" },
            { key: "firewall", title: "Firewall", link: "Firewall",
              state: firewall === "on" ? (Firewall.everythingOut
                                          ? "On: what comes in unasked is stopped"
                                          : "On: only what is let in or out gets through")
                   : firewall === "off" ? "Off: everything that comes in is let in"
                   : "Only for the installed Albatross",
              level: firewall === "on" ? "good" : firewall === "off" ? "bad" : "unknown" }
        ]
        const automatic = Updater.automatic.system === true && Updater.automatic.firefox === true
        if (!Updater.available)
            rows.push({ key: "updates", title: "Updates", link: "Automatic updates",
                        state: "Only for the installed Albatross", level: "unknown" })
        else if (Updater.state === "found")
            rows.push({ key: "updates", title: "Updates", link: "Updates",
                        state: "Updates are waiting", level: "bad" })
        else if (Updater.state === "installed" && Updater.restart)
            rows.push({ key: "updates", title: "Updates", link: "Updates",
                        state: "Restart to finish", level: "caution" })
        else if (automatic)
            rows.push({ key: "updates", title: "Updates", link: "Automatic updates",
                        state: "Installed by themselves every day", level: "good" })
        else
            rows.push({ key: "updates", title: "Updates", link: "Automatic updates",
                        state: "Recommended: turn on automatic updates", level: "caution" })
        const minutes = Prefs.screenSleep
        if (!screenProbe.available)
            rows.push({ key: "screen", title: "Screen lock", link: "Screen",
                        state: "Only for the installed Albatross", level: "unknown" })
        else if (minutes === 0)
            rows.push({ key: "screen", title: "Screen lock", link: "Screen",
                        state: "Never locks by itself", level: "caution" })
        else
            rows.push({ key: "screen", title: "Screen lock", link: "Screen",
                        state: "Locks when not used for " + minutes
                               + (minutes === 1 ? " minute" : " minutes"),
                        level: minutes <= 10 ? "good" : "caution" })
        if (Storage.encrypted)
            rows.push({ key: "disk", title: "Storage encryption", state: "The whole disk is encrypted",
                        level: "good" })
        else if (!Machine.fromStick)
            rows.push({ key: "disk", title: "Encrypt storage", link: "About it", counted: false,
                        state: "Not yet: it comes with the installation. Each profile can be "
                               + "encrypted meanwhile.", level: "unknown" })
        return rows
    }

    // What could be safer: the rows that are not good, of what can be done now.
    readonly property int toLookAt: actions.filter(row => row.counted !== false
            && (row.level === "bad" || row.level === "caution")).length

    // What is turned on for this profile that a company collects data through, each as
    // {key, name, who, what, icon (images/services) or picture (and tint)}: the chats, email
    // accounts, cloud drives, app stores, Steam, Cloud games, the AI assistants whose app is
    // installed, and the search suggestions.
    readonly property var privacy: {
        const shown = []
        for (const chat of Chats.list) {
            if (Prefs[chat.key])
                shown.push({ key: chat.key, name: chat.name, icon: chat.icon, who: chat.company,
                             what: chat.collects })
        }
        const services = []
        for (const account of Mails.list) {
            if (!services.includes(account.service))
                services.push(account.service)
        }
        for (const service of services) {
            const found = Mail.find(service)
            shown.push({ key: service, name: found.name, icon: found.icon, who: found.company,
                         what: Collectors.mail(service) })
        }
        for (const drive of Drives.list) {
            if (Prefs[drive.key])
                shown.push({ key: drive.key, name: drive.name, icon: drive.icon,
                             who: Collectors.drives[drive.key].who,
                             what: Collectors.drives[drive.key].what })
        }
        const stores = [
            { key: "flathub", name: "Flathub", on: Prefs.flathub, picture: "images/settings/flathub.svg" },
            { key: "debian", name: "Debian packages", on: Prefs.debian, picture: "images/settings/debian.svg" },
            { key: "steam", name: "Steam", picture: "images/glyphs/game.svg", tint: Theme.night,
              on: Flathub.installed.some(app => app.id === "com.valvesoftware.Steam") },
            { key: "xcloud", name: "Cloud games", on: Prefs.xcloud, picture: "images/apps/cloud-gaming.svg" },
            { key: "android", name: "Google Play", on: Prefs.android && Android.ready && Android.runs,
              picture: "images/settings/google-play.svg" }
        ]
        for (const store of stores) {
            if (store.on)
                shown.push({ key: store.key, name: store.name, picture: store.picture,
                             tint: store.tint ?? "transparent", who: Collectors.stores[store.key].who,
                             what: Collectors.stores[store.key].what })
        }
        // Claude and ChatGPT, where their app is on the computer, however it came there.
        for (const one of AssistantList.list) {
            if (Packages.installed.some(app => app.id === one.package))
                shown.push({ key: one.key, name: one.name, picture: one.picture, tint: "transparent",
                             who: Collectors.assistants[one.key].who,
                             what: Collectors.assistants[one.key].what })
        }
        if (Prefs.webSearch) {
            const search = Collectors.search(Prefs.searchEngine)
            shown.push({ key: "search", name: "Search suggestions", picture: "images/settings/search.svg",
                         who: search.who, what: search.what })
        }
        return shown
    }

    spacing: 16

    // Only to know whether the screen can turn off and lock here.
    ScreenSleep {
        id: screenProbe
    }

    // A row of what to do, which can be chosen by pointer, touch, keyboard and gamepad: a mark
    // in the colour of how it is, what it is and how, and the way to it.
    component ActionRow: Rectangle {
        id: row

        required property var modelData

        function choose() {
            switch (modelData.key) {
            case "encryption":
            case "passwords":
            case "code":
                center.profilesRequested()
                break
            case "firewall":
                center.firewallRequested()
                break
            case "updates":
                center.updatesRequested(modelData.link)
                break
            case "screen":
                center.screenRequested()
                break
            case "disk":
                if (!Storage.encrypted)
                    center.diskRequested()
                break
            }
        }

        objectName: "action-" + modelData.key
        width: parent.width
        height: 72
        radius: 12
        color: hover.hovered ? Theme.hover : Theme.panel
        border.color: activeFocus ? Theme.focus : Theme.line
        border.width: activeFocus ? 4 : 1
        activeFocusOnTab: true
        Keys.onPressed: event => {
            if (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter
                    && event.key !== Qt.Key_Space)
                return
            if (!event.isAutoRepeat)
                row.choose()
            event.accepted = true
        }

        HoverHandler {
            id: hover

            cursorShape: Qt.PointingHandCursor
        }
        TapHandler {
            onTapped: {
                row.forceActiveFocus()
                row.choose()
            }
        }
        Rectangle {
            x: 16
            anchors.verticalCenter: parent.verticalCenter
            width: 32
            height: 32
            radius: 16
            color: center.shade(row.modelData.level)

            Text {
                anchors.centerIn: parent
                text: ({ good: "✓", caution: "!", bad: "✕" })[row.modelData.level] ?? "–"
                color: Theme.onDark
                font.pixelSize: 17
                font.bold: true
            }
        }
        Column {
            x: 64
            width: parent.width - x - end.width - 32
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2

            Text {
                width: parent.width
                elide: Text.ElideRight
                text: row.modelData.title
                color: Theme.text
                font.pixelSize: 17
                font.weight: Font.Medium
            }
            Text {
                objectName: "actionState-" + row.modelData.key
                width: parent.width
                elide: Text.ElideRight
                text: row.modelData.state
                color: row.modelData.level === "good" || row.modelData.level === "unknown"
                       ? Theme.label : center.shade(row.modelData.level)
                font.pixelSize: 15
            }
        }
        // The way to it.
        Text {
            id: end

            anchors.right: parent.right
            anchors.rightMargin: 18
            anchors.verticalCenter: parent.verticalCenter
            visible: text !== ""
            text: row.modelData.link ? row.modelData.link + "  ›" : ""
            color: Theme.accent
            font.pixelSize: 16
            font.weight: Font.Medium
        }
    }

    SettingsBlock {
        title: "Security overview"
        icon: "images/settings/security-control.svg"
        width: parent.width

        Text {
            objectName: "securitySummary"
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: center.toLookAt === 0 ? "Nothing to do right now."
                : center.toLookAt === 1 ? "1 thing could be safer."
                : center.toLookAt + " things could be safer."
            color: Theme.text
            font.pixelSize: 18
        }
        Column {
            width: parent.width
            spacing: 8

            Repeater {
                id: actionRows

                model: center.actions

                ActionRow {}
            }
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Only owners see this page. Passwords are judged by Debian's rules when they are "
                  + "set; one set before is not known. Each profile turns on its own code from the "
                  + "phone, under Profile."
            color: Theme.muted
            font.pixelSize: 15
        }
    }

    SettingsBlock {
        title: "Firewall"
        icon: "images/settings/firewall.svg"
        width: parent.width
        // On or off. Off greys out the picture and the rules, which do nothing then.
        beside: OnOffSwitch {
            id: firewallSwitch

            objectName: "firewallToggle"
            anchors.verticalCenter: parent?.verticalCenter
            name: "Firewall"
            enabled: Firewall.available
            checked: center.firewall === "on"
            onToggled: center.toggleFirewall()
        }

        Text {
            objectName: "firewallProblem"
            visible: text !== ""
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: center.firewallProblem
            color: Theme.danger
            font.pixelSize: 15
        }
        FirewallPicture {
            id: firewallPicture

            objectName: "firewallPicture"
            enabled: center.firewall === "on"
            opacity: enabled ? 1 : 0.35
            width: parent.width
            firewallState: center.firewall
            letIn: Firewall.rules.filter(rule => rule.direction === "in").length
            letOut: Firewall.rules.filter(rule => rule.direction === "out").length
            everythingOut: Firewall.everythingOut
            showing: center.chosen?.direction ?? ""
            showingName: center.chosen?.name ?? ""
            onChosen: direction => {
                center.firewallProblem = ""
                center.ruleRequested(direction)
            }
        }
        Text {
            objectName: "firewallNoRules"
            visible: Firewall.rules.every(rule => rule.protocol === "all") && center.firewall === "on"
            width: parent.width
            wrapMode: Text.Wrap
            text: "Choose Incoming to let a port in, or Outgoing to let one out."
            color: Theme.muted
            font.pixelSize: 15
        }
        // Said until the rules are next changed.
        Text {
            objectName: "firewallDropped"
            visible: Firewall.dropped.length > 0
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: "Rules now only let through, so the rules that stopped ports going out are "
                  + "gone: " + Firewall.dropped.join(", ") + ". To choose what may go out, "
                  + "remove Allow all outgoing traffic."
            color: Theme.caution
            font.pixelSize: 15
        }
        // Puts Allow all outgoing traffic back, where it was removed.
        BarButton {
            objectName: "firewallLetEverythingOut"
            visible: Firewall.available && !Firewall.everythingOut
            enabled: center.firewall === "on"
            text: "Allow all outgoing traffic"
            onClicked: {
                center.firewallProblem = ""
                center.everythingRequested()
            }
        }
        // The rules as a table, sorted by the column whose heading was chosen. A row can be
        // chosen, which sets its arrow in the picture going; Change, or Enter on the row,
        // opens it, to change or remove.
        Column {
            id: ruleTable

            readonly property real changeWidth: 100
            readonly property real rest: width - changeWidth - 24

            width: parent.width
            visible: Firewall.rules.length > 0
            enabled: center.firewall === "on"
            opacity: enabled ? 1 : 0.35

            // The headings, each a choice that sorts by it.
            Row {
                x: 12
                height: 44

                Repeater {
                    model: center.columns

                    Rectangle {
                        id: heading

                        required property var modelData
                        readonly property bool sorted: center.sortBy === modelData.key
                        readonly property string text: modelData.label
                                                       + (sorted ? (center.sortUp ? "  ▲" : "  ▼") : "")

                        objectName: "firewallSort-" + modelData.key
                        width: ruleTable.rest * modelData.share / 0.88
                        height: 44
                        radius: 8
                        color: headingHover.hovered ? Theme.hover : "transparent"
                        border.color: Theme.focus
                        border.width: activeFocus ? 3 : 0
                        activeFocusOnTab: true
                        Accessible.role: Accessible.ColumnHeader
                        Accessible.name: "Sort by " + modelData.label
                        Keys.onPressed: event => {
                            if (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter
                                    && event.key !== Qt.Key_Space)
                                return
                            if (!event.isAutoRepeat)
                                center.sortOn(heading.modelData.key)
                            event.accepted = true
                        }

                        Text {
                            x: 8
                            width: parent.width - 16
                            anchors.verticalCenter: parent.verticalCenter
                            elide: Text.ElideRight
                            text: heading.text
                            color: heading.sorted ? Theme.accent : Theme.muted
                            font.pixelSize: 15
                            font.bold: true
                        }
                        HoverHandler {
                            id: headingHover

                            cursorShape: Qt.PointingHandCursor
                        }
                        TapHandler {
                            onTapped: {
                                heading.forceActiveFocus()
                                center.sortOn(heading.modelData.key)
                            }
                        }
                    }
                }
            }

            Repeater {
                id: ruleRows

                model: center.shownRules

                Rectangle {
                    id: row

                    required property var modelData
                    readonly property var entry: modelData
                    readonly property var rule: modelData.rule

                    function open() {
                        center.firewallProblem = ""
                        center.changeRequested(row.entry.index, row.rule)
                    }

                    objectName: "firewallRow-" + entry.index
                    width: parent.width
                    height: 56
                    radius: 8
                    color: rowHover.hovered ? Theme.hover : "transparent"
                    border.color: Theme.focus
                    border.width: activeFocus ? 3 : 0
                    activeFocusOnTab: true
                    onActiveFocusChanged: {
                        if (activeFocus)
                            center.chosenRule = entry.index
                        else if (center.chosenRule === entry.index)
                            center.chosenRule = -1
                    }
                    Keys.onPressed: event => {
                        if (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter
                                && event.key !== Qt.Key_Space)
                            return
                        if (!event.isAutoRepeat)
                            row.open()
                        event.accepted = true
                    }

                    Rectangle {
                        x: 8
                        width: parent.width - 16
                        height: 1
                        color: Theme.line
                    }
                    HoverHandler {
                        id: rowHover
                    }
                    TapHandler {
                        onTapped: row.forceActiveFocus()
                    }
                    Row {
                        x: 12
                        anchors.verticalCenter: parent.verticalCenter

                        Repeater {
                            model: center.columns

                            Item {
                                id: column

                                required property var modelData

                                width: ruleTable.rest * modelData.share / 0.88
                                height: 40

                                // Incoming and Outgoing have the arrow's head, in its colour.
                                Text {
                                    objectName: (column.modelData.key === "name" ? "firewallRule-"
                                                 : "firewallRule-" + column.modelData.key + "-")
                                                + row.entry.index
                                    x: 8
                                    width: parent.width - 16
                                    anchors.verticalCenter: parent.verticalCenter
                                    elide: Text.ElideRight
                                    textFormat: Text.PlainText
                                    text: center.cell(row.rule, column.modelData.key)
                                    color: column.modelData.key === "name" ? Theme.text : Theme.label
                                    font.pixelSize: 16
                                    font.weight: column.modelData.key === "name" ? Font.Medium
                                                                                  : Font.Normal
                                    leftPadding: column.modelData.key === "way" ? 22 : 0

                                    Text {
                                        visible: column.modelData.key === "way"
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: row.rule.direction === "in" ? "▶" : "◀"
                                        color: Theme.ok
                                        font.pixelSize: 14
                                    }
                                }
                            }
                        }
                    }
                    // Looks like a link; the row itself is what the keyboard is on.
                    Text {
                        objectName: "firewallRuleChange-" + row.entry.index
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        width: ruleTable.changeWidth - 12
                        horizontalAlignment: Text.AlignRight
                        text: "Change"
                        color: Theme.accent
                        font.pixelSize: 17
                        font.weight: Font.Medium
                        font.underline: changeArea.containsMouse

                        MouseArea {
                            id: changeArea

                            anchors.fill: parent
                            anchors.margins: -8
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                row.forceActiveFocus()
                                row.open()
                            }
                        }
                    }
                }
            }
        }
        Text {
            objectName: "firewallAbout"
            width: parent.width
            wrapMode: Text.Wrap
            text: (center.firewall === "off"
                   ? "The firewall is off. Other computers can reach anything on this computer that "
                     + "waits for them. "
                   : "Other computers cannot reach this one unless it asked first, except on the "
                     + "ports let in above. "
                     + (Firewall.everythingOut ? ""
                        : "Programs on this computer reach others only on the ports let out above. "))
                  + "A program that waits for others, such as Steam streaming games to this "
                  + "computer or KDE Connect, needs its port let in."
                  + (Firewall.available ? "" : " This works in the installed Albatross.")
            color: Theme.muted
            font.pixelSize: 15
        }
    }

    SettingsBlock {
        title: "Privacy summary"
        icon: "images/settings/privacy.svg"
        width: parent.width

        Text {
            objectName: "privacySummary"
            width: parent.width
            wrapMode: Text.Wrap
            text: center.privacy.length === 0
                  ? "Albatross collects nothing about you, and nothing you have turned on sends "
                    + "anything about you to a company."
                  : "Albatross collects nothing about you. You have turned on what is below, and "
                    + "the companies behind it collect the following."
            color: Theme.text
            font.pixelSize: 17
        }
        // In two columns where there is room, so that the page is not long.
        Grid {
            id: privacyGrid

            width: parent.width
            columns: width >= 640 ? 2 : 1
            columnSpacing: 32

            Repeater {
                model: center.privacy

                Item {
                    id: entry

                    required property var modelData

                    objectName: "privacyEntry-" + modelData.key
                    width: (privacyGrid.width - (privacyGrid.columns - 1) * privacyGrid.columnSpacing)
                           / privacyGrid.columns
                    height: about.implicitHeight + 20

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: Theme.line
                    }
                    ServiceIcon {
                        x: 4
                        y: 14
                        visible: entry.modelData.icon !== undefined
                        icon: entry.modelData.icon ?? ""
                        size: 32
                    }
                    Rectangle {
                        x: 4
                        y: 14
                        visible: entry.modelData.picture !== undefined
                        width: 32
                        height: 32
                        radius: 8
                        color: entry.modelData.tint ?? "transparent"

                        Image {
                            anchors.centerIn: parent
                            width: entry.modelData.tint && entry.modelData.tint !== "transparent" ? 22 : 32
                            height: width
                            source: entry.modelData.picture ?? ""
                            sourceSize: Qt.size(64, 64)
                        }
                    }
                    Column {
                        id: about

                        x: 52
                        y: 12
                        width: parent.width - x
                        spacing: 2

                        Text {
                            width: parent.width
                            wrapMode: Text.Wrap
                            textFormat: Text.PlainText
                            text: entry.modelData.name
                            color: Theme.text
                            font.pixelSize: 17
                            font.weight: Font.Medium
                        }
                        Text {
                            objectName: "privacyWho-" + entry.modelData.key
                            width: parent.width
                            wrapMode: Text.Wrap
                            textFormat: Text.PlainText
                            text: entry.modelData.who + " collects the following:"
                            color: Theme.label
                            font.pixelSize: 15
                        }
                        Repeater {
                            model: entry.modelData.what

                            Text {
                                required property string modelData

                                width: about.width
                                wrapMode: Text.Wrap
                                textFormat: Text.PlainText
                                text: "•  " + modelData
                                color: Theme.muted
                                font.pixelSize: 15
                            }
                        }
                    }
                }
            }
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "This is for your profile. Each is turned off where it was turned on: chats under "
                  + "Squid, email under Emails, cloud drives under Files and folders, app stores "
                  + "under Apps, AI assistants under AI assistants, and the suggestions under Search."
            color: Theme.muted
            font.pixelSize: 15
        }
    }
}
