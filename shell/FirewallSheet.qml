pragma ComponentBehavior: Bound

import QtQuick
import "ports.js" as Ports

// Adds a rule to the firewall, from Security Control: a port that is let in, or one that is
// let out; or changes one, which can also be removed from here. Allow all outgoing traffic is
// only removed, after it is said what that means, with the web let out in its place unless
// the owner chooses otherwise. A port that is
// often used gets its name and protocol suggested. Up and Down go between the choices, Left
// and Right too outside the boxes; Esc or Cancel closes it. Add, Save and Remove lead on to
// the password (FirewallPasswordSheet.qml), which makes the change.
Sheet {
    id: sheet

    // "in" or "out".
    property string direction: "in"
    property string protocol: "tcp"
    property string from: "local"
    // The name that was suggested, which a new port may replace; not one that was written.
    property string suggested: ""
    // The place of the rule that is changed, or -1 for a new one; and its name as it was.
    property int index: -1
    property string was: ""
    // The rule is Allow all outgoing traffic, which is only removed.
    property bool everything: false
    // Let the web out when Allow all outgoing traffic is removed: "web" or "none".
    property string then: "web"

    // The window was closed, however that happened.
    signal closed()
    // Add was pressed with a port that can be: the rule, for the password to add.
    signal ready(string direction, string protocol, string port, string from, string name)
    // Save was pressed: the rule to put in the place of the one at index.
    signal changeReady(int index, string direction, string protocol, string port, string from,
                       string name)
    // Remove was pressed on the rule at index.
    signal removeAsked(int index)
    // Remove was pressed on Allow all outgoing traffic, at index; with web, the web is let out.
    signal everythingRemoveAsked(int index, bool web)

    function begin(which) {
        index = -1
        was = ""
        everything = false
        direction = which
        protocol = "tcp"
        from = "local"
        suggested = ""
        port.text = ""
        name.text = ""
        problem.text = ""
        visible = true
        port.forceActiveFocus()
    }

    // The rule at index, to change or remove.
    function beginChange(at, rule) {
        if (rule.protocol === "all") {
            index = at
            was = rule.name
            direction = "out"
            everything = true
            then = "web"
            problem.text = ""
            visible = true
            cancel.forceActiveFocus()
            return
        }
        everything = false
        index = at
        was = rule.name
        direction = rule.direction
        from = rule.from === "any" ? "any" : "local"
        suggested = ""
        name.text = rule.name
        port.text = rule.port
        // After the port, which suggests a protocol of its own.
        protocol = rule.protocol
        problem.text = ""
        visible = true
        port.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    function add() {
        const written = port.text.trim()
        if (!Firewall.goodPort(written)) {
            problem.text = "Write a port from 1 to 65535, or two with a dash between, such as "
                           + "1714-1764."
            port.forceActiveFocus()
            return
        }
        close()
        if (index >= 0)
            changeReady(index, direction, protocol, written, direction === "out" ? "any" : from,
                        name.text.trim())
        else
            ready(direction, protocol, written, direction === "out" ? "any" : from, name.text.trim())
    }

    function remove() {
        const at = index
        const whole = everything
        close()
        if (whole)
            everythingRemoveAsked(at, then === "web")
        else
            removeAsked(at)
    }

    function inside(item) {
        for (let up = item; up; up = up.parent) {
            if (up === sheet)
                return true
        }
        return false
    }

    // To the next choice in the window, or the one before, round at the ends.
    function move(start, forward) {
        let next = start.nextItemInFocusChain(forward)
        while (next && next !== start && (!inside(next) || !next.visible || next === sheet))
            next = next.nextItemInFocusChain(forward)
        if (next && next !== start)
            next.forceActiveFocus()
    }

    objectName: "firewallSheet"
    panelWidth: 620
    panelHeight: Math.max(300, words.implicitHeight + 64 + 24 + 20 + 56)
    title: everything ? was
         : index >= 0 ? "Change " + was
         : direction === "in" ? "New incoming rule" : "New outgoing rule"
    onDismissed: close()

    Item {
        anchors.fill: parent

        Keys.onPressed: event => {
            const forward = event.key === Qt.Key_Down || event.key === Qt.Key_Right
            if (!forward && event.key !== Qt.Key_Up && event.key !== Qt.Key_Left)
                return
            sheet.move(sheet.Window.activeFocusItem, forward)
            event.accepted = true
        }

        Column {
            id: words

            width: parent.width
            spacing: 12

            Text {
                objectName: "firewallSheetAbout"
                width: parent.width
                wrapMode: Text.Wrap
                text: sheet.everything
                      ? "Programs on this computer can reach any other computer. Without this rule, "
                        + "only what the rules let out goes out. Looking up names, the clock and "
                        + "the address from the router still work."
                      : sheet.direction === "in"
                      ? "Incoming: a program on this computer that waits for others, such as an "
                        + "SSH server, can then be reached on this port."
                      : "Outgoing: programs on this computer can then reach other computers on "
                        + "this port." + (Firewall.everythingOut
                                          ? " All outgoing traffic is allowed until Allow all "
                                            + "outgoing traffic is removed."
                                          : "")
                color: Theme.text
                font.pixelSize: 16
            }
            // What is let out in its place.
            Options {
                objectName: "firewallThen"
                visible: sheet.everything
                width: parent.width
                title: "Then let out"
                value: sheet.then
                choices: [{ label: "The web (80 and 443)", value: "web" },
                          { label: "Nothing else", value: "none" }]
                onChosen: value => sheet.then = value
            }
            Text {
                visible: sheet.everything
                width: parent.width
                wrapMode: Text.Wrap
                text: sheet.then === "web"
                      ? "Web pages, updates and most apps work. Others need a rule of their own."
                      : "Nothing reaches the internet until a rule lets it out."
                color: Theme.muted
                font.pixelSize: 15
            }
            Row {
                visible: !sheet.everything
                width: parent.width
                spacing: 12

                Field {
                    id: port

                    inputName: "firewallPort"
                    width: 200
                    placeholder: "Port, such as 22"
                    maximumLength: 11
                    onTextChanged: {
                        const known = Ports.lookUp(text)
                        if (name.text === "" || name.text === sheet.suggested) {
                            sheet.suggested = known ? known.name : ""
                            name.text = sheet.suggested
                        }
                        if (known)
                            sheet.protocol = known.protocol
                        problem.text = ""
                    }
                    onAccepted: name.forceActiveFocus()
                }
                Field {
                    id: name

                    inputName: "firewallName"
                    width: parent.width - port.width - parent.spacing
                    placeholder: "Name, such as SSH"
                    maximumLength: 40
                    onAccepted: sheet.add()
                }
            }
            // A rule that is changed may also change its way.
            Options {
                objectName: "firewallDirection"
                visible: sheet.index >= 0 && !sheet.everything
                width: parent.width
                title: "Direction"
                value: sheet.direction
                choices: [{ label: "Incoming", value: "in" }, { label: "Outgoing", value: "out" }]
                onChosen: value => sheet.direction = value
            }
            Options {
                objectName: "firewallProtocol"
                visible: !sheet.everything
                width: parent.width
                title: "Protocol"
                value: sheet.protocol
                choices: [{ label: "TCP", value: "tcp" }, { label: "UDP", value: "udp" },
                          { label: "TCP and UDP", value: "both" }]
                onChosen: value => sheet.protocol = value
            }
            Options {
                objectName: "firewallFrom"
                visible: sheet.direction === "in"
                width: parent.width
                title: "From"
                value: sheet.from
                choices: [{ label: "The home network", value: "local" },
                          { label: "Anywhere", value: "any" }]
                onChosen: value => sheet.from = value
            }
            Text {
                visible: sheet.direction === "in"
                width: parent.width
                wrapMode: Text.Wrap
                text: sheet.from === "local"
                      ? "Only the computers on the same network as this one, such as at home."
                      : "Also the internet, if the router lets it through."
                color: Theme.muted
                font.pixelSize: 15
            }
            Text {
                id: problem

                objectName: "firewallSheetProblem"
                visible: text !== ""
                width: parent.width
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                color: Theme.danger
                font.pixelSize: 15
            }
        }

        // Takes the rule away, on the other side from Save.
        BarButton {
            objectName: "firewallRemove"
            visible: sheet.index >= 0
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            danger: true
            text: "Remove"
            onClicked: sheet.remove()
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: cancel

                objectName: "firewallCancel"
                text: "Cancel"
                onClicked: sheet.close()
            }
            BarButton {
                objectName: "firewallAdd"
                visible: !sheet.everything
                primary: true
                text: sheet.index >= 0 ? "Save" : "Add"
                onClicked: sheet.add()
            }
        }
    }
}
