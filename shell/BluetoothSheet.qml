pragma ComponentBehavior: Bound

import QtQuick

// Search under Settings, Bluetooth: looks for devices nearby for half a minute and
// lists those that tell their name. Pressing one pairs with it; then the window
// closes and a notice says so. A device that shows numbers has them compared here,
// and a keyboard is given numbers to type on it.
Sheet {
    id: sheet

    objectName: "bluetoothSheet"

    signal closed()

    // The picture for a kind of device, as Bluetooth gives it.
    function picture(kind) {
        return "images/settings/" + ({ gamepad: "controls", keyboard: "keyboard", mouse: "mouse",
                                       headphones: "headphones", phone: "phone" }[kind] ?? "bluetooth")
               + ".svg"
    }

    function open() {
        visible = true
        Bluetooth.search()
        again.forceActiveFocus()
    }

    // Numbers to look at while pairing: "compare", "type" or "".
    readonly property string codeKind: Bluetooth.code.kind ?? ""
    // Spaced in two threes, to be read more easily: "123 456".
    readonly property string digits: {
        const all = Bluetooth.code.digits ?? ""
        return all.length === 6 ? all.slice(0, 3) + " " + all.slice(3) : all
    }
    onCodeKindChanged: {
        if (!visible)
            return
        if (codeKind === "compare")
            same.forceActiveFocus()
        else if (codeKind === "type")
            stopPairing.forceActiveFocus()
        else
            again.forceActiveFocus()
    }

    // A pairing goes on after the window closes, unless it waits for the person.
    function close() {
        if (codeKind !== "")
            Bluetooth.cancelPairing()
        Bluetooth.stopSearch()
        visible = false
        closed()
    }

    title: "Search for devices"
    panelWidth: 600
    panelHeight: 560
    closable: true
    closeName: "bluetoothClose"
    onDismissed: close()

    Connections {
        target: Bluetooth

        function onPairedWith(name) {
            if (!sheet.visible)
                return
            Notices.post({ source: "", picture: "images/settings/bluetooth.svg", title: "Bluetooth",
                           text: name + " is paired and can be used." })
            sheet.close()
        }
    }

    Column {
        id: top

        width: parent.width
        spacing: 10

        Text {
            visible: sheet.codeKind === ""
            width: parent.width
            wrapMode: Text.Wrap
            text: "Put the device close to the computer, and make it ready to pair. On an Xbox "
                  + "controller: turn it on, then hold the small button on its top until the Xbox "
                  + "button blinks fast."
            color: Theme.muted
            font.pixelSize: 15
        }
        Text {
            objectName: "bluetoothSearching"
            width: parent.width
            wrapMode: Text.Wrap
            visible: sheet.codeKind === ""
            text: Bluetooth.working !== "" ? "Pairing…"
                  : Bluetooth.searching ? "Looking for devices nearby…"
                  : devices.count > 0 ? "Press the one to pair with."
                  : "Nothing was found. Make the device ready to pair, then search again."
            color: Theme.text
            font.pixelSize: 17
        }
        Text {
            objectName: "bluetoothProblem"
            width: parent.width
            wrapMode: Text.Wrap
            visible: text !== ""
            textFormat: Text.PlainText
            text: Bluetooth.problem
            color: Theme.danger
            font.pixelSize: 16
        }
    }

    // The numbers, large, with what to do with them.
    Column {
        id: codeBox

        objectName: "bluetoothCode"
        anchors.top: top.bottom
        anchors.topMargin: 24
        width: parent.width
        spacing: 20
        visible: sheet.codeKind !== ""

        Text {
            objectName: "bluetoothCodeAsk"
            width: parent.width
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            textFormat: Text.PlainText
            text: sheet.codeKind === "compare"
                  ? "Does " + (Bluetooth.code.name ?? "the device") + " show the same numbers?"
                  : "Type these numbers on " + (Bluetooth.code.name ?? "the keyboard")
                    + ", then press Enter on it."
            color: Theme.text
            font.pixelSize: 18
        }
        Text {
            objectName: "bluetoothDigits"
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: sheet.digits
            color: Theme.text
            font.pixelSize: 64
            font.weight: Font.Medium
            font.letterSpacing: 6
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            text: sheet.codeKind === "compare"
                  ? "If they are not the same, another device may be trying to come in between."
                  : "Pairing goes on by itself once they are typed."
            color: Theme.muted
            font.pixelSize: 15
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12
            visible: sheet.codeKind === "compare"

            BarButton {
                id: notSame

                objectName: "bluetoothNotSame"
                text: "No"
                onClicked: Bluetooth.answer(false)
                Keys.onRightPressed: same.forceActiveFocus()
            }
            BarButton {
                id: same

                objectName: "bluetoothSame"
                primary: true
                text: "Yes, the same"
                onClicked: Bluetooth.answer(true)
                Keys.onLeftPressed: notSame.forceActiveFocus()
            }
        }
        BarButton {
            id: stopPairing

            objectName: "bluetoothStopPairing"
            anchors.horizontalCenter: parent.horizontalCenter
            visible: sheet.codeKind === "type"
            text: "Cancel"
            onClicked: Bluetooth.cancelPairing()
        }
    }

    Flickable {
        id: scroller

        visible: sheet.codeKind === ""
        anchors.top: top.bottom
        anchors.topMargin: 12
        anchors.bottom: again.top
        anchors.bottomMargin: 12
        width: parent.width
        clip: true
        contentHeight: list.height
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: list

            width: parent.width
            spacing: 8

            Repeater {
                id: devices

                model: Bluetooth.found

                delegate: BarButton {
                    id: device

                    required property var modelData
                    required property int index

                    objectName: "found-" + modelData.address
                    width: list.width
                    picture: sheet.picture(modelData.kind)
                    text: Bluetooth.working === modelData.address ? "Pairing with " + modelData.name + "…"
                                                                    : modelData.name
                    // Not greyed while one is paired, so that the keyboard stays on it;
                    // Bluetooth does one at a time.
                    onClicked: Bluetooth.pair(modelData.address)
                    onActiveFocusChanged: {
                        if (activeFocus)
                            scroller.contentY = Math.max(0, Math.min(y, scroller.contentHeight - scroller.height))
                    }
                    Keys.onUpPressed: {
                        if (index > 0)
                            devices.itemAt(index - 1).forceActiveFocus()
                    }
                    Keys.onDownPressed: {
                        if (index < devices.count - 1)
                            devices.itemAt(index + 1).forceActiveFocus()
                        else
                            again.forceActiveFocus()
                    }
                }
            }
        }
    }

    // While looking it stops; afterwards it looks again. Always there, so that the
    // keyboard has somewhere to be.
    BarButton {
        id: again

        objectName: "bluetoothAgain"
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        visible: sheet.codeKind === ""
        text: Bluetooth.searching ? "Stop" : "Search again"
        onClicked: {
            if (Bluetooth.working !== "")
                return
            if (Bluetooth.searching)
                Bluetooth.stopSearch()
            else
                Bluetooth.search()
        }
        Keys.onUpPressed: {
            if (devices.count > 0)
                devices.itemAt(devices.count - 1).forceActiveFocus()
        }
    }
}
