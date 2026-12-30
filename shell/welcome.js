.pragma library

// How many documents of each app are open (Welcome.qml): the picture greets only as
// the app is started, with its first document, not with every one opened after.
var open = ({})

// Counts one more, and tells whether it is the first.
function opened(app) {
    open[app] = (open[app] || 0) + 1
    return open[app] === 1
}

function closed(app) {
    open[app] = Math.max(0, (open[app] || 1) - 1)
}
