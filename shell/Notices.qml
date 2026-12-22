pragma Singleton

import QtQuick

// A few words that come for a moment in the corner: a new message in Squid, new
// mail, or an app that is ready. One at a time, and never with the highlight.
// Clicking it goes to what it is about, and it goes away by itself after a while.
// What went wrong stays until it has been seen.
Item {
    id: notices

    // The one shown, as {source, title, text, picture, icon, failure, target, stay}, or
    // null. "source" is what can be turned off under Settings, Notices: the key
    // of a mail or chat service, "flathub" or "debian"; empty for what always
    // shows. "picture" is an app's picture, "icon" one in images/services.
    // "target" is where a click goes, as {kind, service, chat, ref}; see Main.
    property var shown: null
    // Those that came while something that went wrong was shown.
    property var waiting: []
    // The home screen is seen, where what went wrong has an icon of its own.
    property bool onHome: true
    // The pointer rests on it, which keeps it.
    property bool held: false
    property int stay: 6000

    readonly property var quiet: {
        try {
            const found = JSON.parse(Prefs.quietNotices)
            return Array.isArray(found) ? found : []
        } catch (error) {
            return []
        }
    }

    // A click asks to go there.
    signal chosen(var target)

    function allowed(source) {
        return !source || !quiet.includes(source)
    }

    function allow(source, on) {
        const rest = quiet.filter(key => key !== source)
        Prefs.quietNotices = JSON.stringify(on ? rest : rest.concat([source]))
    }

    function post(notice) {
        if (!allowed(notice.source))
            return
        // What went wrong is not pushed away before it has been seen. Of the
        // others, the newest is what matters.
        if (shown && shown.failure && !notice.failure) {
            waiting = waiting.concat([notice]).slice(-3)
            return
        }
        shown = notice
        wait()
    }

    function dismiss() {
        fade.stop()
        shown = waiting.length > 0 ? waiting[0] : null
        waiting = waiting.slice(1)
        if (shown)
            wait()
    }

    function open() {
        const target = shown ? shown.target : null
        dismiss()
        if (target)
            chosen(target)
    }

    // Takes away those of a service, which is seen now.
    function seen(source) {
        waiting = waiting.filter(notice => notice.source !== source)
        if (shown && shown.source === source && !shown.failure)
            dismiss()
    }

    function wait() {
        if (held || (shown.failure && !onHome)) {
            fade.stop()
        } else {
            // A notice can ask to stay longer, in milliseconds.
            fade.interval = shown.stay ?? notices.stay
            fade.restart()
        }
    }

    onOnHomeChanged: if (shown) wait()
    onHeldChanged: if (shown) wait()

    Timer {
        id: fade

        onTriggered: notices.dismiss()
    }
}
