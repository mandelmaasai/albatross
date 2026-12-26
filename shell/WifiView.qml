pragma ComponentBehavior: Bound

import QtQuick

// The wireless networks within reach. Choosing one asks for its password in a window, if it
// needs one that is not known, and then shows connecting to it on a page of its own, as a
// picture. Once connected, an owner can trust it there, so that devices on it can reach this
// computer past the firewall; the network in use can be trusted from the list too.
FocusScope {
    id: view

    objectName: "wifi"

    // The network whose password is being asked for.
    property string asking: ""
    // The network being connected to on the page, and how far: "connecting", "connected" or
    // "failed"; "" while the list is shown.
    property string joining: ""
    property string stage: ""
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
        } else if (Wifi.onlySaved && !network.known) {
            // Not allowed: said above the list.
            Wifi.connectTo(network.name)
        } else if (network.secured && !network.known) {
            asking = network.name
            passwordSheet.open()
        } else {
            view.join(network.name, "")
        }
    }

    // On the page, which shows how it goes.
    function join(name, password) {
        joining = name
        stage = "connecting"
        trustProblem = ""
        page.forceActiveFocus()
        Wifi.connectTo(name, password)
    }

    function connectWith(password) {
        if (password === "")
            return
        const name = asking
        asking = ""
        passwordSheet.visible = false
        view.join(name, password)
    }

    function stopAsking() {
        asking = ""
        passwordSheet.visible = false
        list.forceActiveFocus()
    }

    // Back to the list, on the network that was connected to.
    function leavePage() {
        list.chosen = joining
        joining = ""
        stage = ""
        list.stayPut()
        list.forceActiveFocus()
    }

    // After a failed try: the password is asked for again, if it needs one.
    function tryAgain() {
        const network = Wifi.networks.find(entry => entry.name === joining)
        leavePage()
        if (network)
            choose(network)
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
        if (stage === "connected" || stage === "failed")
            leavePage()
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
        function onJoined(name, ok) {
            if (name !== view.joining || view.stage !== "connecting")
                return
            view.stage = ok ? "connected" : "failed"
            Qt.callLater(() => (ok ? done : retry).forceActiveFocus())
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
        following: view.stage === "" ? again : view.stage === "connected" ? done
                 : view.stage === "failed" ? retry : null
        previous: view.stage === "" ? list : null
        onHomeClicked: view.homeClicked()

        BarButton {
            id: again

            objectName: "scanAgain"
            visible: view.stage === ""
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

        visible: view.stage === ""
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
        visible: view.stage === ""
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
        }
    }

    // Connecting to a network, as a picture, and what came of it. Connected, an owner can trust
    // the network here before going back with OK; failed, the password can be tried again.
    FocusScope {
        id: page

        // The network once the list knows it is in use, saved and so able to be trusted.
        readonly property bool trustable: view.stage === "connected" && view.canTrust
                                          && view.current.name === view.joining

        objectName: "wifiJoin"
        visible: view.stage !== ""
        anchors.top: topBar.bottom
        anchors.topMargin: 24
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(640, parent.width - 32)
        height: pageColumn.height

        Column {
            id: pageColumn

            width: parent.width
            spacing: 20

            Text {
                objectName: "wifiJoinState"
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                // A name is what somebody else has made up.
                textFormat: Text.PlainText
                text: view.stage === "connecting" ? "Connecting to " + view.joining + "…"
                    : view.stage === "connected" ? "Connected to " + view.joining
                    : "Could not connect to " + view.joining
                color: view.stage === "failed" ? Theme.danger : Theme.text
                font.pixelSize: 24
                font.weight: Font.Medium
            }
            WifiPicture {
                objectName: "wifiPicture"
                x: 24
                width: parent.width - 48
                name: view.joining
                stage: view.stage === "" ? "connecting" : view.stage
            }
            Text {
                objectName: "wifiJoinProblem"
                visible: view.stage === "failed" && text !== ""
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                text: Wifi.problem
                color: Theme.danger
                font.pixelSize: 17
            }
            Column {
                visible: page.trustable
                width: parent.width
                spacing: 6

                Toggle {
                    id: joinTrust

                    objectName: "joinTrust"
                    width: parent.width
                    text: "Trust this network"
                    checked: view.trusted
                    onToggled: view.toggleTrust()
                    KeyNavigation.down: done
                }
                Text {
                    objectName: "joinTrustHelp"
                    width: parent.width
                    leftPadding: 4
                    rightPadding: 4
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                    text: view.trustProblem !== "" ? view.trustProblem
                          : view.trusted ? "Printers, computers and games on " + view.joining
                                           + " can find and reach this computer."
                          : "Lets printers, computers and games on " + view.joining
                            + " find and reach this computer. Only for a network you know, such as "
                            + "your own at home."
                    color: view.trustProblem !== "" ? Theme.danger : Theme.muted
                    font.pixelSize: 15
                }
            }
            Row {
                anchors.right: parent.right
                spacing: 8

                BarButton {
                    id: back

                    objectName: "wifiJoinBack"
                    visible: view.stage === "failed"
                    text: "Back"
                    KeyNavigation.right: retry
                    onClicked: view.leavePage()
                }
                BarButton {
                    id: retry

                    objectName: "wifiTryAgain"
                    visible: view.stage === "failed"
                    primary: true
                    text: "Try again"
                    KeyNavigation.left: back
                    onClicked: view.tryAgain()
                }
                BarButton {
                    id: done

                    objectName: "wifiJoinOk"
                    visible: view.stage === "connected"
                    primary: true
                    text: "OK"
                    Keys.onUpPressed: {
                        if (page.trustable)
                            joinTrust.forceActiveFocus()
                    }
                    onClicked: view.leavePage()
                }
            }
        }
    }

    // The password of a network that needs one, in a window of its own.
    Sheet {
        id: passwordSheet

        function open() {
            password.text = ""
            visible = true
            password.forceActiveFocus()
        }

        objectName: "wifiPasswordSheet"
        title: view.asking
        panelHeight: 270
        onDismissed: view.stopAsking()

        Column {
            width: parent.width
            spacing: 12

            Text {
                width: parent.width
                wrapMode: Text.Wrap
                text: "Enter the network's password."
                color: Theme.label
                font.pixelSize: 16
            }
            Field {
                id: password

                inputName: "wifiPassword"
                width: parent.width
                height: 56
                secret: true
                showable: true
                placeholder: "Password"
                onAccepted: view.connectWith(text)
                KeyNavigation.down: connectButton
            }
        }
        Row {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: cancel

                objectName: "wifiPasswordCancel"
                text: "Cancel"
                KeyNavigation.right: connectButton
                Keys.onUpPressed: password.forceActiveFocus()
                onClicked: view.stopAsking()
            }
            BarButton {
                id: connectButton

                objectName: "wifiConnect"
                enabled: password.text !== ""
                primary: true
                text: "Connect"
                KeyNavigation.left: cancel
                Keys.onUpPressed: password.forceActiveFocus()
                onClicked: view.connectWith(password.text)
            }
        }
    }

    FirewallPasswordSheet {
        id: trustPassword

        onClosed: {
            if (view.stage === "connected")
                joinTrust.forceActiveFocus()
            else if (view.trustRow)
                view.trustRow.forceActiveFocus()
            else
                list.forceActiveFocus()
        }
    }
}
