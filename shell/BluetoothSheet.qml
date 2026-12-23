pragma ComponentBehavior: Bound

import QtQuick

// Search under Settings, Bluetooth: looks for devices nearby for half a minute and
// lists those that tell their name. Pressing one pairs with it; then the window
// closes and a notice says so.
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

    function close() {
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

    Flickable {
        id: scroller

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
