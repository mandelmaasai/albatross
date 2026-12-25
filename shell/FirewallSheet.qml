pragma ComponentBehavior: Bound

import QtQuick
import "ports.js" as Ports

// Adds a rule to the firewall, from Security Control: a port that is let in, or one that is
// stopped going out; or changes one, which can also be removed from here. A port that is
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

    // The window was closed, however that happened.
    signal closed()
    // Add was pressed with a port that can be: the rule, for the password to add.
    signal ready(string direction, string protocol, string port, string from, string name)
    // Save was pressed: the rule to put in the place of the one at index.
    signal changeReady(int index, string direction, string protocol, string port, string from,
                       string name)
    // Remove was pressed on the rule at index.
    signal removeAsked(int index)

    function begin(which) {
        index = -1
        was = ""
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
        close()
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
    title: index >= 0 ? "Change " + was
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
                width: parent.width
                wrapMode: Text.Wrap
                text: sheet.direction === "in"
                      ? "Incoming: a program on this computer that waits for others, such as an "
                        + "SSH server, can then be reached on this port."
                      : "Outgoing: programs on this computer can then not reach other computers on "
                        + "this port."
                color: Theme.text
                font.pixelSize: 16
            }
            Row {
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
                visible: sheet.index >= 0
                width: parent.width
                title: "Direction"
                value: sheet.direction
                choices: [{ label: "Incoming", value: "in" }, { label: "Outgoing", value: "out" }]
                onChosen: value => sheet.direction = value
            }
            Options {
                objectName: "firewallProtocol"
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
                objectName: "firewallCancel"
                text: "Cancel"
                onClicked: sheet.close()
            }
            BarButton {
                objectName: "firewallAdd"
                primary: true
                text: sheet.index >= 0 ? "Save" : "Add"
                onClicked: sheet.add()
            }
        }
    }
}
