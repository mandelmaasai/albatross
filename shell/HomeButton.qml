import QtQuick
import QtQuick.Shapes

// The albatross in the corner of every app. Hold it down, or hold Esc, until the
// circle around it is closed. Letting go earlier keeps the app open. On the home
// screen Esc is held the same way, with the circle around the bird, to bring up
// Lock, Sign out, Restart and Shut down.
Item {
    id: button

    signal clicked()
    // Let go before the circle closed.
    signal cancelled()

    property url picture: "images/bird.svg"
    property size pictureSize: Qt.size(30, 30)
    // Only the picture, with no disc behind it: whoever puts something else
    // there also shows the highlight. The circle then appears only when held.
    property bool bare: false
    property bool escapeHolds: true
    // Not on the home screen, where Space opens the search.
    property bool spaceHolds: true
    // Only a circle for a key held elsewhere: a press goes through to what is under it.
    property bool takesPointer: true
    readonly property alias pointedAt: area.containsMouse

    property real progress: 0
    readonly property bool closing: countdown.running
    // How much of the circle is drawn, in degrees. Pointing at the button shows all of it.
    readonly property real sweep: closing ? 360 * progress : pointedAt && !bare ? 360 : 0
    property Item returnTo: null

    function start() {
        countdown.restart()
    }

    function stop() {
        countdown.stop()
        progress = 0
    }

    // For Esc held somewhere else in the app: takes the keyboard, so that the
    // release of the key arrives here.
    function startClosing() {
        returnTo = Window.activeFocusItem
        forceActiveFocus()
        start()
    }

    // Stops and gives the keyboard back.
    function cancel() {
        stop()
        if (returnTo)
            returnTo.forceActiveFocus()
        cancelled()
    }

    function holds(key) {
        return (escapeHolds && key === Qt.Key_Escape) || key === Qt.Key_Return
                || key === Qt.Key_Enter || (spaceHolds && key === Qt.Key_Space)
    }

    implicitWidth: 52
    implicitHeight: 52
    activeFocusOnTab: true

    onActiveFocusChanged: {
        if (!activeFocus)
            stop()
    }

    Keys.onPressed: event => {
        if (!holds(event.key))
            return
        // A held key repeats, and must not start over.
        if (!event.isAutoRepeat && !closing) {
            returnTo = button
            start()
        }
        event.accepted = true
    }

    Keys.onReleased: event => {
        if (!holds(event.key) || event.isAutoRepeat)
            return
        if (closing)
            cancel()
        event.accepted = true
    }

    NumberAnimation {
        id: countdown

        target: button
        property: "progress"
        from: 0
        to: 1
        duration: Theme.hold
        onFinished: {
            button.stop()
            ++Theme.holdsDone
            button.clicked()
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: 4
        radius: width / 2
        color: button.bare ? "transparent" : button.pointedAt ? Theme.fir : Theme.night
        border.color: Theme.focusOnDark
        border.width: button.activeFocus && !button.closing && !button.bare ? 3 : 0

        Image {
            anchors.centerIn: parent
            source: button.picture
            sourceSize: button.pictureSize
        }
    }

    // The circle in the colours of Albatross: Winter Night shows where it goes,
    // and the green of the buttons closes it. The white underneath makes both show on dark
    // and light bars alike.
    component Circle: ShapePath {
        id: circle

        property real degrees: 360
        // The button it goes around, which is as wide as it is high.
        property real size: 52

        fillColor: "transparent"
        capStyle: ShapePath.RoundCap

        PathAngleArc {
            centerX: circle.size / 2
            centerY: circle.size / 2
            radiusX: circle.size / 2 - 4
            radiusY: circle.size / 2 - 4
            startAngle: -90
            sweepAngle: circle.degrees
        }
    }

    Shape {
        anchors.fill: parent
        visible: button.closing || button.pointedAt && !button.bare

        Circle {
            size: button.width
            strokeColor: "white"
            strokeWidth: 8
        }
        Circle {
            size: button.width
            strokeColor: Theme.night
            strokeWidth: 5
        }
        Circle {
            size: button.width
            strokeColor: button.closing ? Theme.action : "transparent"
            strokeWidth: 5
            degrees: button.sweep
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        enabled: button.takesPointer
        hoverEnabled: true
        onPressed: button.start()
        onReleased: button.stop()
        onCanceled: button.stop()
        // Sliding off the button also lets go.
        onContainsMouseChanged: {
            if (!containsMouse && pressed)
                button.stop()
        }
    }
}
