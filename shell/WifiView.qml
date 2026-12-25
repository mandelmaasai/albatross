pragma ComponentBehavior: Bound

import QtQuick

// The wireless networks within reach. Choosing one connects to it, and asks for
// the password if it needs one that is not known. An owner can trust the network
// in use, so that devices on it can reach this computer past the firewall.
FocusScope {
    id: view

    objectName: "wifi"

    // The network whose password is being asked for.
    property string asking: ""
    // The profile is an owner, who may change the firewall.
    property bool owner: false
    // The network in use, if it is saved, which can be trusted.
    readonly property var current: Wifi.networks.find(network => network.active && network.uuid) ?? null
    readonly property bool canTrust: owner && Firewall.available && current !== null
    readonly property bool trusted: current !== null
                                    && Firewall.trusted.some(network => network.uuid === view.current.uuid)
    // Why trusting could not be changed, until the next try.
    property string trustProblem: ""
    // The switch under the network in use, while it is there.
    property Item trustRow: null

    signal homeClicked()

    function choose(network) {
        if (Wifi.busy)
            return
        if (network.active) {
            Wifi.disconnectNow()
        } else if (!network.secured || network.known || Wifi.onlySaved) {
            asking = ""
            Wifi.connectTo(network.name)
        } else {
            asking = network.name
        }
    }

    function connectWith(password) {
        if (password === "")
            return
        const name = asking
        asking = ""
        list.forceActiveFocus()
        Wifi.connectTo(name, password)
    }

    function stopAsking() {
        asking = ""
        list.forceActiveFocus()
    }

    // Trusting needs the password, in a window of its own; not trusting does not.
    function toggleTrust() {
        if (!canTrust || Firewall.busy)
            return
        trustProblem = ""
        const network = current
        if (trusted) {
            stoppingTrust = true
            Firewall.distrust(network.uuid)
        } else {
            trustPassword.begin("Trust " + network.name + ": devices on it can reach this computer.",
                                password => Firewall.trust(network.uuid, network.name, password))
        }
    }
    property bool stoppingTrust: false
    Connections {
        target: Firewall
        enabled: view.stoppingTrust

        function onDone() {
            view.stoppingTrust = false
        }
        function onFailed(problem) {
            view.stoppingTrust = false
            view.trustProblem = problem
        }
    }

    Component.onCompleted: {
        list.forceActiveFocus()
        Wifi.scan()
        Firewall.refresh()
    }

    Keys.onEscapePressed: event => {
        if (event.isAutoRepeat)
            return
        if (asking !== "")
            stopAsking()
        else
            topBar.homeButton.startClosing()
    }

    // The list is made anew when networks have been looked for, and the
    // highlight stays on the same network.
    Connections {
        target: Wifi

        function onChanged() {
            // Once the list has taken in the new networks.
            Qt.callLater(list.stayPut)
            Status.refresh()
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.page

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    AppBar {
        id: topBar

        width: parent.width
        title: "Wi-Fi"
        icon: "images/network/wifi-3.svg"
        homeObjectName: "homeButton"
        following: again
        previous: list
        onHomeClicked: view.homeClicked()

        BarButton {
            id: again

            objectName: "scanAgain"
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: Wifi.busy ? "Looking…" : "Look again"
            onClicked: Wifi.scan()
            Keys.onDownPressed: list.forceActiveFocus()
            Keys.onLeftPressed: topBar.homeButton.forceActiveFocus()
        }
    }

    Column {
        id: notes

        anchors.top: topBar.bottom
        anchors.topMargin: 12
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(640, parent.width - 32)
        spacing: 8

        Text {
            objectName: "wifiProblem"
            width: parent.width
            wrapMode: Text.Wrap
            visible: text !== ""
            textFormat: Text.PlainText
            text: Wifi.problem
            color: Theme.danger
            font.pixelSize: 17
        }
        Text {
            objectName: "wifiNone"
            width: parent.width
            wrapMode: Text.Wrap
            visible: text !== ""
            text: !Wifi.present ? "This computer has no wireless network card, or it is turned off."
                  : list.count > 0 ? "" : Wifi.busy ? "Looking for networks…" : "No networks found."
            color: Theme.muted
            font.pixelSize: 18
        }
    }

    ListView {
        id: list

        // Not the model itself, which would forget the highlight.
        readonly property var rows: Wifi.networks
        // The name of the highlighted network.
        property string chosen: ""
        // The keys are on a row, not on the switch under the network in use, so
        // that only one thing is highlighted.
        readonly property bool onRows: activeFocus && !(view.trustRow && view.trustRow.activeFocus)

        function stayPut() {
            currentIndex = Math.max(0, rows.findIndex(row => row.name === chosen))
        }

        objectName: "networks"
        anchors.top: notes.bottom
        anchors.topMargin: 8
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: notes.width
        clip: true
        spacing: 6
        activeFocusOnTab: true
        model: rows.length
        currentIndex: 0

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Up) {
                if (currentIndex > 0)
                    decrementCurrentIndex()
                else
                    again.forceActiveFocus()
            } else if (event.key === Qt.Key_Down) {
                // The network in use is first, with its switch under it.
                if (currentIndex === 0 && view.trustRow && rows[0]?.active)
                    view.trustRow.forceActiveFocus()
                else
                    incrementCurrentIndex()
            } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                       || event.key === Qt.Key_Space) {
                if (!event.isAutoRepeat && rows[currentIndex])
                    view.choose(rows[currentIndex])
            } else {
                return
            }
            chosen = rows[currentIndex]?.name ?? ""
            event.accepted = true
        }

        delegate: Column {
            id: entry

            required property int index
            readonly property var network: list.rows[index] ?? ({})
            readonly property bool asked: view.asking === network.name

            width: list.width
            spacing: 6

            Rectangle {
                objectName: "network-" + entry.network.name
                width: parent.width
                height: 56
                radius: 12
                color: entry.network.active ? Theme.accentSoft : area.containsMouse ? Theme.hover : Theme.panel
                border.color: list.onRows && list.currentIndex === entry.index ? Theme.focus : Theme.line
                border.width: list.onRows && list.currentIndex === entry.index ? 3 : 2

                Image {
                    x: 16
                    anchors.verticalCenter: parent.verticalCenter
                    source: "images/network/wifi-" + (entry.network.strength ?? 1) + ".svg"
                    sourceSize: Qt.size(30, 30)
                }
                Text {
                    x: 60
                    width: parent.width - 260
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    // A name is what somebody else has made up.
                    textFormat: Text.PlainText
                    text: entry.network.name ?? ""
                    color: Theme.text
                    font.pixelSize: 18
                }
                Text {
                    anchors.right: lock.left
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    text: entry.network.active ? "Connected · choose to disconnect"
                          : entry.network.known ? "Saved" : ""
                    color: Theme.muted
                    font.pixelSize: 15
                }
                Image {
                    id: lock

                    anchors.right: parent.right
                    anchors.rightMargin: 16
                    anchors.verticalCenter: parent.verticalCenter
                    opacity: entry.network.secured ? 1 : 0
                    source: "images/network/lock.svg"
                    sourceSize: Qt.size(22, 22)
                }
                MouseArea {
                    id: area

                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        list.currentIndex = entry.index
                        list.chosen = entry.network.name
                        list.forceActiveFocus()
                        view.choose(entry.network)
                    }
                }
            }

            // Under the network in use: whether to trust it.
            Loader {
                width: parent.width
                active: entry.network.active === true && view.canTrust
                visible: active

                sourceComponent: Column {
                    spacing: 6
                    bottomPadding: 6

                    Toggle {
                        objectName: "trustNetwork"
                        width: list.width
                        text: "Trust this network"
                        checked: view.trusted
                        onToggled: view.toggleTrust()
                        Component.onCompleted: view.trustRow = this
                        Component.onDestruction: {
                            if (view.trustRow === this)
                                view.trustRow = null
                        }
                        Keys.onUpPressed: {
                            list.currentIndex = 0
                            list.forceActiveFocus()
                        }
                        Keys.onDownPressed: {
                            list.currentIndex = Math.min(1, list.count - 1)
                            list.chosen = list.rows[list.currentIndex]?.name ?? ""
                            list.forceActiveFocus()
                        }
                    }
                    Text {
                        objectName: "trustHelp"
                        width: list.width
                        leftPadding: 4
                        rightPadding: 4
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        text: view.trustProblem !== "" ? view.trustProblem
                              : view.trusted ? "Printers, computers and games on " + (view.current?.name ?? "")
                                               + " can find and reach this computer."
                              : "Lets printers, computers and games on " + (view.current?.name ?? "")
                                + " find and reach this computer. Only for a network you know, such as "
                                + "your own at home."
                        color: view.trustProblem !== "" ? Theme.danger : Theme.muted
                        font.pixelSize: 15
                    }
                }
            }

            Loader {
                width: parent.width
                active: entry.asked
                visible: active

                sourceComponent: Row {
                    spacing: 8

                    Component.onCompleted: password.forceActiveFocus()

                    Field {
                        id: password

                        inputName: "wifiPassword"
                        width: list.width - join.width - 8
                        secret: true
                        showable: true
                        placeholder: "Password"
                        onAccepted: view.connectWith(text)
                        // Enter must not go on to the list, which would ask again.
                        Keys.onReturnPressed: {}
                        Keys.onEnterPressed: {}
                        KeyNavigation.right: join
                        Keys.onUpPressed: view.stopAsking()
                        Keys.onDownPressed: join.forceActiveFocus()
                    }
                    BarButton {
                        id: join

                        objectName: "wifiConnect"
                        checked: true
                        text: "Connect"
                        onClicked: view.connectWith(password.text)
                        Keys.onUpPressed: password.forceActiveFocus()
                        Keys.onLeftPressed: password.forceActiveFocus()
                    }
                }
            }
        }
    }

    FirewallPasswordSheet {
        id: trustPassword

        onClosed: {
            if (view.trustRow)
                view.trustRow.forceActiveFocus()
            else
                list.forceActiveFocus()
        }
    }
}
