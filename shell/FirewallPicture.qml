pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The firewall as a picture, in Security Control: the internet as a globe on the left, the
// firewall as a wall of faint red bricks in the middle and this computer as a screen on the
// right. Incoming goes across above, from the internet to
// the computer, and Outgoing below, the other way, each in two arrows, one on each side of
// the wall. By the arrows past the wall it is said what gets through. Incoming and Outgoing
// are choices, coloured as links, which add a rule for that way. While a rule is chosen in
// the table under it, dots run along its way through the wall, in or out, and the globe
// turns while one going out is chosen.
Item {
    id: picture

    // "on", "off", or "" where it is not known.
    property string firewallState: ""
    // How many rules let in, and how many let out; and whether everything is let out.
    property int letIn: 0
    property int letOut: 0
    property bool everythingOut: true
    // The way of the rule that is chosen, whose arrow runs: "in", "out" or "", and its
    // name, shown where its flow begins: by the internet for one coming in, by the
    // computer for one going out.
    property string showing: ""
    property string showingName: ""

    // An arrow was chosen: "in" or "out".
    signal chosen(string direction)

    function focusArrow(direction) {
        (direction === "out" ? outgoing : incoming).forceActiveFocus()
    }

    readonly property bool open: firewallState === "off"
    // The internet and the computer, as large as each other.
    readonly property real side: 120
    readonly property real middle: 104
    // The wall: its front, and how far its top and side reach back.
    readonly property real wallWidth: 40
    readonly property real wallHeight: 150
    readonly property real depth: 18
    readonly property real wallLeft: width / 2 - wallWidth / 2
    readonly property real wallRight: wallLeft + wallWidth + depth
    // Where the arrows begin and end, by the internet and the computer.
    readonly property real near: side + 14
    readonly property real far: width - side - 14

    implicitHeight: wallCaption.y + wallCaption.height

    // A part of an arrow from one x to another, with its word in the middle and its head at
    // the end it points to. A faded one is stopped there.
    component Part: Item {
        id: part

        property real from
        property real to
        property alias word: label.text
        property color colour: Theme.text
        property color wordColour: Theme.accent
        property bool underline: false
        property bool faded: false

        readonly property bool rightwards: to > from
        readonly property real start: Math.min(from, to)
        readonly property real length: Math.abs(to - from)

        x: start
        width: length
        height: 24
        // Over the running dots, which go behind the word.
        z: 2

        Rectangle {
            x: part.rightwards ? 0 : 8
            anchors.verticalCenter: parent.verticalCenter
            width: Math.max(0, (part.length - label.width) / 2 - 8 - (part.rightwards ? 0 : 8))
            height: 2
            color: part.colour
            opacity: part.faded ? 0.35 : 1
        }
        Rectangle {
            anchors.centerIn: label
            width: label.width + 12
            height: label.height
            color: Theme.panel
        }
        Text {
            id: label

            anchors.centerIn: parent
            color: part.wordColour
            font.pixelSize: 16
            font.weight: Font.Medium
            font.underline: part.underline
        }
        Rectangle {
            x: (part.length + label.width) / 2 + 8
            anchors.verticalCenter: parent.verticalCenter
            width: Math.max(0, part.length - x - (part.rightwards ? 8 : 0))
            height: 2
            color: part.colour
            opacity: part.faded ? 0.35 : 1
        }
        Text {
            x: part.rightwards ? part.length - width + 2 : -2
            anchors.verticalCenter: parent.verticalCenter
            text: part.rightwards ? "▶" : "◀"
            color: part.colour
            opacity: part.faded ? 0.35 : 1
            font.pixelSize: 14
        }
    }

    // One way across, which can be chosen, by pointer, touch, keyboard and gamepad. Its line is
    // at lineY; the words that say what gets through stand at stateY, by the part past the
    // wall.
    component Way: Rectangle {
        id: way

        required property string direction
        property alias word: state.text
        property alias wordColour: state.color
        property real lineY
        property real stateY
        property real stateFrom
        property real stateTo
        default property alias parts: drawn.data
        readonly property bool hovered: hover.hovered
        // Dots run from one x to the other while it is shown.
        property bool running: false
        property real runFrom
        property real runTo
        property color runColour: Theme.ok
        property real phase: 0

        x: picture.side + 4
        width: picture.width - 2 * picture.side - 8
        height: 60
        radius: 12
        color: hover.hovered ? Theme.hover : "transparent"
        border.color: Theme.focus
        border.width: activeFocus ? 3 : 0
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: direction === "in" ? "Incoming" : "Outgoing"
        Keys.onPressed: event => {
            if (event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter
                    && event.key !== Qt.Key_Space)
                return
            if (!event.isAutoRepeat)
                picture.chosen(way.direction)
            event.accepted = true
        }

        NumberAnimation on phase {
            running: way.running && way.visible && !Theme.still
            from: 0
            to: 1
            duration: 1600
            loops: Animation.Infinite
        }

        HoverHandler {
            id: hover

            cursorShape: Qt.PointingHandCursor
        }
        TapHandler {
            onTapped: {
                way.forceActiveFocus()
                picture.chosen(way.direction)
            }
        }
        // In the picture's own places, along the line.
        Item {
            id: drawn

            x: -way.x
            y: way.lineY - 12
            width: picture.width
            height: 24

            // Three, a third of the way apart, fading in and out at the ends.
            Repeater {
                model: way.running ? 3 : 0

                Rectangle {
                    required property int index
                    readonly property real along: (way.phase + index / 3) % 1

                    objectName: "firewallRunning-" + way.direction
                    z: 1
                    x: way.runFrom + (way.runTo - way.runFrom) * along - width / 2
                    y: (drawn.height - height) / 2
                    width: 12
                    height: 12
                    radius: 6
                    color: way.runColour
                    border.color: Theme.panel
                    border.width: 2
                    opacity: Math.min(1, along * 5, (1 - along) * 5)
                }
            }
        }
        Text {
            id: state

            objectName: "firewallArrow-" + way.direction
            x: way.stateFrom - way.x + (way.stateTo - way.stateFrom - width) / 2
            y: way.stateY
            textFormat: Text.PlainText
            font.pixelSize: 14
        }
    }

    // The internet, as a globe, which turns slowly while a rule going out is chosen.
    Globe {
        objectName: "firewallGlobe"
        y: picture.middle - height / 2
        width: picture.side
        height: picture.side
        turning: picture.showing === "out"
    }
    Text {
        x: picture.side / 2 - width / 2
        y: picture.middle + picture.side / 2 + 6
        text: "Internet"
        color: Theme.text
        font.pixelSize: 15
        font.weight: Font.Medium
    }
    // This computer.
    ComputerPicture {
        id: computer

        x: picture.width - width
        y: picture.middle - 50
        width: picture.side
    }
    Text {
        x: picture.width - picture.side / 2 - width / 2
        y: picture.middle + picture.side / 2 + 6
        text: "Computer"
        color: Theme.text
        font.pixelSize: 15
        font.weight: Font.Medium
    }

    Way {
        id: incoming

        objectName: "firewallIncoming"
        direction: "in"
        y: picture.middle - 64
        lineY: 42
        stateY: 4
        stateFrom: picture.wallRight
        stateTo: picture.far
        word: picture.open ? "All let in"
            : picture.firewallState === "" ? "Not known"
            : picture.letIn === 0 ? "All stopped" : "Stopped, except " + picture.letIn
        wordColour: picture.open ? Theme.danger : Theme.muted
        KeyNavigation.down: outgoing
        // A port let in: from the internet through the wall to the computer.
        running: picture.showing === "in"
        runFrom: picture.near
        runTo: picture.far
        runColour: Theme.ok

        Part {
            from: picture.near
            to: picture.wallLeft - 14
            word: "Incoming"
            underline: incoming.hovered
        }
        // Past the wall: faded when all is stopped, green when some is let in, and red
        // when the firewall is off.
        Part {
            from: picture.wallRight + 20
            to: picture.far
            word: "Incoming"
            underline: incoming.hovered
            faded: !picture.open && picture.letIn === 0
            colour: picture.open ? Theme.danger : picture.letIn > 0 ? Theme.ok : Theme.text
        }
    }
    Way {
        id: outgoing

        objectName: "firewallOutgoing"
        direction: "out"
        y: picture.middle + 4
        lineY: 18
        stateY: 34
        stateFrom: picture.near
        stateTo: picture.wallLeft
        word: picture.open || picture.everythingOut ? "All let out"
            : picture.letOut === 0 ? "All stopped" : "Stopped, except " + picture.letOut
        wordColour: Theme.muted
        KeyNavigation.up: incoming
        // A port let out: from the computer through the wall to the internet.
        running: picture.showing === "out"
        runFrom: picture.far
        runTo: picture.near
        runColour: Theme.ok

        // Past the wall: faded when all is stopped, green when some is let out.
        Part {
            readonly property bool some: !picture.open && !picture.everythingOut

            from: picture.wallLeft - 14
            to: picture.near
            word: "Outgoing"
            underline: outgoing.hovered
            faded: some && picture.letOut === 0
            colour: some && picture.letOut > 0 ? Theme.ok : Theme.text
        }
        Part {
            from: picture.far
            to: picture.wallRight + 20
            word: "Outgoing"
            underline: outgoing.hovered
        }
    }

    // The wall, in front of the arrows: its front of faint red bricks, its top and its side,
    // as a block. Dashed and pale when it is off.
    Item {
        id: wall

        readonly property color edge: "#b4574f"
        readonly property color mortar: "#dca59c"

        x: picture.wallLeft
        y: picture.middle - picture.wallHeight / 2 - picture.depth / 2
        width: picture.wallWidth + picture.depth
        height: picture.wallHeight + picture.depth
        opacity: picture.open ? 0.45 : 1

        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            // The top.
            ShapePath {
                strokeColor: wall.edge
                strokeWidth: 2
                strokeStyle: picture.open ? ShapePath.DashLine : ShapePath.SolidLine
                fillColor: "#f8e4e0"
                joinStyle: ShapePath.RoundJoin
                startX: 1; startY: picture.depth
                PathLine { x: picture.depth; y: 1 }
                PathLine { x: picture.wallWidth + picture.depth - 1; y: 1 }
                PathLine { x: picture.wallWidth; y: picture.depth }
                PathLine { x: 1; y: picture.depth }
            }
            // The side, in shade.
            ShapePath {
                strokeColor: wall.edge
                strokeWidth: 2
                strokeStyle: picture.open ? ShapePath.DashLine : ShapePath.SolidLine
                fillColor: "#e9bfb7"
                joinStyle: ShapePath.RoundJoin
                startX: picture.wallWidth; startY: picture.depth
                PathLine { x: picture.wallWidth + picture.depth - 1; y: 1 }
                PathLine { x: picture.wallWidth + picture.depth - 1; y: picture.wallHeight }
                PathLine { x: picture.wallWidth; y: picture.wallHeight + picture.depth - 1 }
                PathLine { x: picture.wallWidth; y: picture.depth }
            }
        }
        // The front, brick by brick: rows with their joints shifted by half a brick.
        Rectangle {
            id: front

            readonly property int course: 12
            readonly property int brick: 20

            x: 1
            y: picture.depth
            width: picture.wallWidth - 1
            height: picture.wallHeight - 1
            color: "#f3d3cd"
            clip: true

            Repeater {
                model: Math.ceil(front.height / front.course)

                Item {
                    id: row

                    required property int index

                    y: index * front.course
                    width: front.width
                    height: front.course

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: wall.mortar
                    }
                    Repeater {
                        model: Math.ceil(front.width / front.brick) + 1

                        Rectangle {
                            required property int index

                            x: index * front.brick - (row.index % 2 === 0 ? 0 : front.brick / 2)
                            width: 1
                            height: front.course
                            color: wall.mortar
                        }
                    }
                }
            }
        }
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            // The front's edge, over its bricks.
            ShapePath {
                strokeColor: wall.edge
                strokeWidth: 2
                strokeStyle: picture.open ? ShapePath.DashLine : ShapePath.SolidLine
                fillColor: "transparent"
                joinStyle: ShapePath.RoundJoin
                startX: 1; startY: picture.depth
                PathLine { x: picture.wallWidth; y: picture.depth }
                PathLine { x: picture.wallWidth; y: picture.wallHeight + picture.depth - 1 }
                PathLine { x: 1; y: picture.wallHeight + picture.depth - 1 }
                PathLine { x: 1; y: picture.depth }
            }
        }
    }
    // Where what comes in unasked is stopped.
    Text {
        objectName: "firewallStoppedIn"
        visible: !picture.open && picture.firewallState !== ""
        x: picture.wallRight + 2
        y: incoming.y + incoming.lineY - height / 2
        text: "✕"
        color: Theme.danger
        font.pixelSize: 18
        font.weight: Font.Bold
    }
    // Where what goes out is stopped, once Allow all outgoing traffic is removed.
    Text {
        objectName: "firewallStoppedOut"
        visible: !picture.open && picture.firewallState !== "" && !picture.everythingOut
        x: picture.wallRight + 2
        y: outgoing.y + outgoing.lineY - height / 2
        text: "✕"
        color: Theme.danger
        font.pixelSize: 18
        font.weight: Font.Bold
    }
    // The chosen rule's name, where its flow begins.
    Rectangle {
        objectName: "firewallFlowName"
        readonly property bool out: picture.showing === "out"

        visible: picture.showing !== "" && picture.showingName !== ""
        x: out ? picture.far - width : picture.near
        y: out ? outgoing.y + outgoing.lineY + 8 : incoming.y + incoming.lineY - height - 8
        width: Math.min(flowName.implicitWidth + 20, picture.wallLeft - picture.near - 24)
        height: 28
        radius: 14
        color: Theme.panel
        border.color: Theme.ok
        border.width: 2

        Text {
            id: flowName

            anchors.centerIn: parent
            width: parent.width - 20
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            textFormat: Text.PlainText
            text: picture.showingName
            color: Theme.text
            font.pixelSize: 14
            font.weight: Font.Medium
        }
    }
    Text {
        id: wallCaption

        x: picture.width / 2 - width / 2 + picture.depth / 2
        y: wall.y + wall.height + 8
        text: picture.open ? "Firewall, off" : "Firewall"
        color: picture.open ? Theme.danger : Theme.text
        font.pixelSize: 15
        font.weight: Font.Medium
    }
}
