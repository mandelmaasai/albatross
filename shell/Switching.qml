pragma Singleton

import QtQuick

// The button beside the albatross asks for the list of open apps, which Main
// shows. This is how it gets there from every app.
QtObject {
    signal asked()
}
