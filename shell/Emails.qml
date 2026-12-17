import QtQuick
import "mail.js" as Mail

// Emails: Gmail and Outlook in Albatross's own view, the other services as
// their own web pages.
ServiceTabs {
    objectName: "emails"
    deckKind: "mail"
    title: "Emails"
    icon: "images/apps/email.svg"
    services: Mail.list
    addName: "addMail"
    adderTitle: "Add or remove mail"
    emptyText: "No mail yet. Add your service with + or in Settings."
    clientFor: key => (key === "gmail" || key === "outlook") && !Prefs[key + "Web"]
                      ? "MailClient.qml" : ""
    hasClient: key => key === "gmail" || key === "outlook"
}
