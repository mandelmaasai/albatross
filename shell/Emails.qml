import QtQuick

// Emails: a tab for each email account, in Albatross's own view. They are added and
// removed in Settings.
ServiceTabs {
    objectName: "emails"
    deckKind: "mail"
    title: "Emails"
    icon: "images/apps/email.svg"
    services: Mails.list
    isOn: key => Mails.find(key) !== null
    cornerSettings: true
    emptyText: "No email yet. Add your account in Settings."
    clientFor: key => "MailClient.qml"
    hasClient: key => true
}
