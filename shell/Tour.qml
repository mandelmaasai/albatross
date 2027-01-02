pragma ComponentBehavior: Bound

import QtQuick

// A tour of an app, from Take a tour under the ?: one thing at a time is lit and the
// rest dimmed, with a card beside it that says what it is. Nothing in the app is
// changed, and nothing has to be set up. Next is chosen from the start, so Enter (or A
// on the controller) walks through it; Left and Right go between End tour, Back and
// Next. Esc ends it. A step with nothing to light, such as what is done in another app,
// has its card in the middle, with pictures. A step may light several things side by
// side as one, and may have a link that ends the tour and goes somewhere, such as to
// Settings; Up goes to it from the buttons.
AlbatrossGuide {
    id: tour

    // {target: Item, [Item] or null, title, text, pictures: [url], sample: Component,
    //  link: text, follow: function}
    property var steps: []
    readonly property var step: steps[at] ?? ({})
    readonly property bool last: at === steps.length - 1
    // Where the keys go back to when it ends: the ?.
    property Item back: null
    // The lit place, a little larger than the thing itself, or an empty rect for none.
    // Found again when the window changes size or the step changes.
    hole: {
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
    // A step with nothing to light and nothing made up to show has a picture of nature, a
    // new one for each, with the step's own small pictures on it.
    readonly property bool scenic: !lit && step.sample === undefined
    readonly property var scenes: ["misty", "blue-mountains", "sunrise", "aurora"]

    signal ended()

    function begin(from) {
        back = from
        at = 0
        visible = true
        nextButton.forceActiveFocus()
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
        nextButton.forceActiveFocus()
    }

    z: 40
    names: "tour"
    skipName: "tourEnd"
    cardWidth: 480
    count: steps.length
    title: step.title ?? ""
    text: step.text ?? ""
    layout: scenic ? "panorama" : "plain"
    picture: "images/background-" + scenes[at % scenes.length] + ".jpg"
    symbols: step.pictures ?? []
    skipText: last ? "" : "End tour"
    backText: at > 0 ? "Back" : ""
    nextText: last ? "Done" : "Next"
    above: link.visible ? link : null

    onDismissed: end()
    onSkipped: end()
    onWentOn: last ? end() : go(1)
    onWentBack: {
        go(-1)
        // Stays on Back, to go back again.
        if (at > 0)
            backButton.forceActiveFocus()
    }

    Column {
        readonly property bool pictured: !tour.scenic && (tour.step.pictures ?? []).length > 0

        width: parent.width
        // An empty column keeps the height it had.
        height: pictured || tour.step.sample !== undefined || link.visible ? implicitHeight : 0
        spacing: 10

        Row {
            objectName: "tourPictures"
            visible: parent.pictured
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
            KeyNavigation.down: tour.nextButton
            onClicked: {
                const follow = tour.step.follow
                tour.end()
                follow?.()
            }
        }
    }
}
