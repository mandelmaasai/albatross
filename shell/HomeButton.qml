import QtQuick
import QtQuick.Shapes

// The albatross in the corner of every app. Hold it down, or hold Esc, until the
// circle around it is closed. Letting go earlier keeps the app open.
Item {
    id: button

    signal clicked()

    property real progress: 0
    readonly property bool closing: countdown.running
    // How much of the circle is drawn, in degrees. Pointing at the button shows all of it.
    readonly property real sweep: closing ? 360 * progress : area.containsMouse ? 360 : 0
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
    }

    function holds(key) {
        return key === Qt.Key_Escape || key === Qt.Key_Return || key === Qt.Key_Enter
                || key === Qt.Key_Space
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
        duration: Prefs.holdSeconds * 1000
        onFinished: {
            button.stop()
            button.clicked()
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: 4
        radius: width / 2
        color: area.containsMouse ? "#3a4d7d" : "#26365c"
        border.color: "#9cc8ff"
        border.width: button.activeFocus && !button.closing ? 3 : 0

        Image {
            anchors.centerIn: parent
            source: "images/bird.svg"
            sourceSize: Qt.size(30, 22)
        }
    }

    // The circle in the logo's colours: blue shows where it goes, and red closes
    // it. The white underneath makes both show on dark and light bars alike.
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
        visible: button.closing || area.containsMouse

        Circle {
            size: button.width
            strokeColor: "white"
            strokeWidth: 8
        }
        Circle {
            size: button.width
            strokeColor: "#12409e"
            strokeWidth: 5
        }
        Circle {
            size: button.width
            strokeColor: button.closing ? "#e3557e" : "transparent"
            strokeWidth: 5
            degrees: button.sweep
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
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
