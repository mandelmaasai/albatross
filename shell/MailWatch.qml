import QtQuick

// Looks for new mail every few minutes, to tell about it with a notice: in Gmail
// and Outlook, when they are signed in to in Emails's own view and their notices
// are on. Each look is a short connection to the company's mail server, as when
// Emails is refreshed. The first look only notes what is there already.
Item {
    id: watch

    // How often to look, in milliseconds.
    property int every: 5 * 60 * 1000
    // How long after the start, or after a notice was turned on, to look first.
    property int first: 20 * 1000

    // Mail that was not there at the last look and is not read, the newest first,
    // as MailBox lists it: {ref, from, subject, date, unread}.
    signal arrived(string service, var mails)

    component Watcher: MailBox {
        id: box

        readonly property bool wanted: Prefs[provider] === true && Prefs[provider + "Web"] !== true
                                       && Notices.allowed(provider)
        // The mail at the last look, by ref. Null before the first.
        property var known: null

        // New mail, and that it has just been turned on.
        signal fresh(var mails)
        signal begun()

        function look() {
            if (box.wanted && box.state === "ready" && !box.busy)
                box.refresh()
        }

        onWantedChanged: {
            box.known = null
            if (box.wanted)
                box.begun()
        }
        onMessagesChanged: {
            if (!box.wanted)
                return
            const before = box.known
            const now = {}
            for (const mail of box.messages)
                now[mail.ref] = true
            box.known = now
            if (before === null)
                return
            const found = box.messages.filter(mail => mail.unread && !before[mail.ref])
            if (found.length > 0)
                box.fresh(found)
        }
    }

    Watcher {
        id: gmail

        objectName: "mailWatch-gmail"
        provider: "gmail"
        onFresh: mails => watch.arrived(provider, mails)
        onBegun: soon.restart()
    }
    Watcher {
        id: outlook

        objectName: "mailWatch-outlook"
        provider: "outlook"
        onFresh: mails => watch.arrived(provider, mails)
        onBegun: soon.restart()
    }

    function look() {
        gmail.look()
        outlook.look()
    }

    Timer {
        id: soon

        interval: watch.first
        running: true
        onTriggered: watch.look()
    }
    Timer {
        interval: watch.every
        running: gmail.wanted || outlook.wanted
        repeat: true
        onTriggered: watch.look()
    }
}
