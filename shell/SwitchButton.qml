import QtQuick

// Beside the albatross in every app: shows the open apps, to go to one of them.
// A short press is enough, unlike the albatross, which closes the app. It is the same
// round button as the gear and the ?, with two windows on it.
ToolButton {
    implicitWidth: 52
    implicitHeight: 52
    icon: "images/switch.svg"
    Accessible.role: Accessible.Button
    Accessible.name: "Switch windows"
}
