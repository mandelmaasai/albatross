pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// A tour of an app, from Take a tour under the ?: one thing at a time is lit and the
// rest dimmed, with a card beside it that says what it is. Nothing in the app is
// changed, and nothing has to be set up. Next is chosen from the start, so Enter (or A
// on the controller) walks through it; Left and Right go between End tour, Back and
// Next. Esc ends it. A step with nothing to light, such as what is done in another app,
// has its card in the middle, with pictures. A step may light several things side by
// side as one, and may have a link that ends the tour and goes somewhere, such as to
// Settings; Up goes to it from the buttons.
FocusScope {
    id: tour

    // {target: Item, [Item] or null, title, text, pictures: [url], sample: Component,
    //  link: text, follow: function}
    property var steps: []
    property int at: 0
    readonly property var step: steps[at] ?? ({})
    readonly property bool last: at === steps.length - 1
    // Where the keys go back to when it ends: the ?.
    property Item back: null
    // The lit place, a little larger than the thing itself, or an empty rect for none.
    // Found again when the window changes size or the step changes.
    readonly property rect hole: {
        void (width + height + at)
        const targets = [].concat(step.target ?? []).filter(target => target && target.visible)
        if (!visible || targets.length === 0)
            return Qt.rect(0, 0, 0, 0)
        let left = width
        let top = height
        let right = 0
        let bottom = 0
        for (const target of targets) {
            const corner = target.mapToItem(tour, 0, 0)
            left = Math.min(left, corner.x)
            top = Math.min(top, corner.y)
            right = Math.max(right, corner.x + target.width)
            bottom = Math.max(bottom, corner.y + target.height)
        }
        // Kept inside the window, by a little.
        left = Math.max(4, left - 8)
        top = Math.max(4, top - 8)
        right = Math.min(width - 4, right + 8)
        bottom = Math.min(height - 4, bottom + 8)
        return Qt.rect(left, top, right - left, bottom - top)
    }
    readonly property bool lit: hole.width > 0

    signal ended()

    function begin(from) {
        back = from
        at = 0
        visible = true
        next.forceActiveFocus()
    }

    function end() {
        if (!visible)
            return
        visible = false
        back?.forceActiveFocus()
        ended()
    }

    function go(step) {
        at = Math.max(0, Math.min(steps.length - 1, at + step))
        next.forceActiveFocus()
    }

    anchors.fill: parent
    visible: false
    z: 40
    clip: true

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape && !event.isAutoRepeat)
            tour.end()
        event.accepted = true
    }

    // Nothing beneath is pressed or pointed at while it goes on.
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
    }

    Rectangle {
        anchors.fill: parent
        visible: !tour.lit
        color: Theme.scrim
    }
    // The dark around the lit place: the whole window with a rounded hole in it. It
    // moves softly from one thing to the next.
    Shape {
        id: around

        property real holeX: tour.hole.x
        property real holeY: tour.hole.y
        property real holeWidth: tour.hole.width
        property real holeHeight: tour.hole.height

        objectName: "tourHole"
        anchors.fill: parent
        visible: tour.lit

        Behavior on holeX { NumberAnimation { duration: Theme.ms(220); easing.type: Easing.InOutCubic } }
        Behavior on holeY { NumberAnimation { duration: Theme.ms(220); easing.type: Easing.InOutCubic } }
        Behavior on holeWidth { NumberAnimation { duration: Theme.ms(220); easing.type: Easing.InOutCubic } }
        Behavior on holeHeight { NumberAnimation { duration: Theme.ms(220); easing.type: Easing.InOutCubic } }

        ShapePath {
            fillColor: Theme.scrim
            strokeWidth: -1
            fillRule: ShapePath.OddEvenFill

            PathRectangle {
                width: around.width
                height: around.height
            }
            PathRectangle {
                x: around.holeX
                y: around.holeY
                width: around.holeWidth
                height: around.holeHeight
                radius: 14
            }
        }
    }

    Rectangle {
        id: card

        // Below the lit place, or above it, or at the bottom of the window when it is
        // too tall for either; in the middle with nothing lit.
        readonly property real below: tour.hole.y + tour.hole.height + 16

        objectName: "tourCard"
        width: Math.min(480, tour.width - 32)
        height: content.implicitHeight + 48
        x: !tour.lit ? (tour.width - width) / 2
                     : Math.max(16, Math.min(tour.width - width - 16,
                                             tour.hole.x + tour.hole.width / 2 - width / 2))
        y: !tour.lit ? (tour.height - height) / 2
           : below + height <= tour.height - 16 ? below
           : tour.hole.y - 16 - height >= 16 ? tour.hole.y - 16 - height
           : tour.height - height - 24
        radius: Theme.cardRadius
        color: Theme.panel
        border.color: Theme.line
        border.width: 2

        Behavior on x { NumberAnimation { duration: Theme.ms(220); easing.type: Easing.InOutCubic } }
        Behavior on y { NumberAnimation { duration: Theme.ms(220); easing.type: Easing.InOutCubic } }

        Shadow {}

        Column {
            id: content

            x: 24
            y: 24
            width: parent.width - 48
            spacing: 10

            Text {
                objectName: "tourCount"
                text: (tour.at + 1) + " of " + tour.steps.length
                color: Theme.muted
                font.pixelSize: 14
            }
            Text {
                objectName: "tourTitle"
                width: parent.width
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                text: tour.step.title ?? ""
                color: Theme.text
                font.pixelSize: 21
                font.bold: true
            }
            Text {
                objectName: "tourText"
                width: parent.width
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                text: tour.step.text ?? ""
                color: Theme.label
                font.pixelSize: 17
                lineHeight: 1.1
            }
            Row {
                objectName: "tourPictures"
                visible: (tour.step.pictures ?? []).length > 0
                topPadding: 4
                spacing: 14

                Repeater {
                    model: tour.step.pictures ?? []

                    delegate: Image {
                        required property url modelData

                        source: modelData
                        sourceSize: Qt.size(44, 44)
                    }
                }
            }
            Loader {
                objectName: "tourSample"
                width: parent.width
                active: tour.step.sample !== undefined
                visible: active
                sourceComponent: tour.step.sample ?? null
            }
            LinkButton {
                id: link

                objectName: "tourLink"
                x: -12
                visible: (tour.step.link ?? "") !== ""
                text: tour.step.link ?? ""
                KeyNavigation.down: next
                onClicked: {
                    const follow = tour.step.follow
                    tour.end()
                    follow?.()
                }
            }
            Item {
                width: parent.width
                height: next.height + 8

                BarButton {
                    id: endButton

                    objectName: "tourEnd"
                    anchors.bottom: parent.bottom
                    visible: !tour.last
                    text: "End tour"
                    KeyNavigation.right: backButton.visible ? backButton : next
                    KeyNavigation.up: link.visible ? link : null
                    onClicked: tour.end()
                }
                Row {
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    spacing: 8

                    BarButton {
                        id: backButton

                        objectName: "tourBack"
                        visible: tour.at > 0
                        text: "Back"
                        KeyNavigation.left: endButton.visible ? endButton : null
                        KeyNavigation.right: next
                        KeyNavigation.up: link.visible ? link : null
                        onClicked: {
                            tour.go(-1)
                            // Stays on Back, to go back again.
                            if (tour.at > 0)
                                forceActiveFocus()
                        }
                    }
                    BarButton {
                        id: next

                        objectName: "tourNext"
                        primary: true
                        text: tour.last ? "Done" : "Next"
                        KeyNavigation.left: backButton.visible ? backButton
                                            : endButton.visible ? endButton : null
                        KeyNavigation.up: link.visible ? link : null
                        onClicked: tour.last ? tour.end() : tour.go(1)
                    }
                }
            }
        }
    }
}
