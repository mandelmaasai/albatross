import QtQuick
import "mail.js" as Mail

// Robin Email: each mail service as its own web page, where mail is read and
// written.
ServiceTabs {
    objectName: "robin"
    deckKind: "mail"
    title: "Robin Email"
    icon: "images/apps/robin.png"
    services: Mail.list
    addName: "addMail"
    adderTitle: "Add or remove mail"
    emptyText: "No mail yet. Add your service with + or in Settings."
}
