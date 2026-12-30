import QtQuick
import "mail.js" as Mail

// Emails: a tab for each email account, in Albatross's own view. They are added and
// removed under the gear in the corner, which also leads to the signature in Settings.
ServiceTabs {
    id: emails

    objectName: "emails"
    deckKind: "mail"
    title: "Emails"
    icon: "images/apps/email.svg"
    services: Mails.list
    isOn: key => Mails.find(key) !== null
    emptyText: "No email yet."
    clientFor: key => "MailClient.qml"
    hasClient: key => true
    gearMenu: [{ key: "add", label: "Add account…" }, { key: "manage", label: "Manage accounts…" },
               { key: "signature", label: "Signature…" }]
    onGearChosen: key => {
        if (key === "signature")
            settingsClicked("Signature")
        else if (key === "add" && !Mails.full)
            addMailSheet.begin()
        else
            accounts.begin("manage")
    }

    AccountsSheet {
        id: accounts

        entries: Mails.list.map(entry => ({ key: entry.key, name: entry.name, icon: entry.icon,
                                             detail: Mail.find(entry.service).name, tag: entry.name }))
        emptyText: "No email yet."
        note: Mails.full ? "You have " + Mails.most + " accounts, which is the most. Remove one to add another."
                         : "Each account has a tab in Emails. You can have up to " + Mails.most + "."
        // Rename, Sign in again and Remove.
        actionText: "•••"
        actionDanger: false
        onActed: key => mailAccountSheet.begin(Mails.find(key))
        onClosed: emails.focusCurrent()
    }

    AddMailSheet {
        id: addMailSheet

        onClosed: emails.focusCurrent()
    }

    MailAccountSheet {
        id: mailAccountSheet

        z: 30
        onClosed: removed => {
            if (accounts.visible)
                accounts.focusRow(0)
            else
                emails.focusCurrent()
        }
    }
}
