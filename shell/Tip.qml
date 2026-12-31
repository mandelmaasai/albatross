import QtQuick

// A short word on what a button does, below it (above it at the bottom of the window): shown a moment after the pointer
// comes to rest on the button, and at once when the keyboard or gamepad is on it.
Rectangle {
    id: tip

    property string text
    // The button it belongs to.
    property Item owner: parent
    property bool hovered: false
    readonly property bool wanted: text !== "" && owner && owner.enabled
                                   && (owner.activeFocus || waited)
    property bool waited: false

    objectName: owner && owner.objectName !== "" ? owner.objectName + "Tip" : ""
    visible: wanted
    width: label.implicitWidth + 20
    height: label.implicitHeight + 12
    radius: 8
    color: Theme.text
    // Below the button, but not past the right edge of the window.
    x: {
        const centred = (owner.width - width) / 2
        if (!visible || !owner.Window.window)
            return centred
        const left = owner.mapToItem(null, 0, 0).x
        return Math.min(centred, owner.Window.width - 8 - left - width)
    }
    y: {
        const below = owner.height + 6
        if (!visible || !owner.Window.window)
            return below
        const top = owner.mapToItem(null, 0, 0).y
        return top + below + height + 8 > owner.Window.height ? -height - 6 : below
    }
    z: 100

    onHoveredChanged: {
        if (hovered) {
            later.restart()
        } else {
            later.stop()
            waited = false
        }
    }

    Timer {
        id: later

        interval: 500
        onTriggered: tip.waited = true
    }

    Text {
        id: label

        anchors.centerIn: parent
        text: tip.text
        color: Theme.onDark
        font.pixelSize: 14
    }
}
