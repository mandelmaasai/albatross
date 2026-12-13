import QtQuick
import "mail.js" as Mail

// Robin Email: Gmail and Outlook in Albatross's own view, the other services as
// their own web pages.
ServiceTabs {
    objectName: "robin"
    deckKind: "mail"
    title: "Robin Email"
    icon: "images/apps/robin.png"
    services: Mail.list
    addName: "addMail"
    adderTitle: "Add or remove mail"
    emptyText: "No mail yet. Add your service with + or in Settings."
    clientFor: key => (key === "gmail" || key === "outlook") && !Prefs[key + "Web"]
                      ? "MailClient.qml" : ""
    hasClient: key => key === "gmail" || key === "outlook"
}
