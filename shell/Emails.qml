import QtQuick
import "mail.js" as Mail

// Emails: a tab for each email account, in Albatross's own view. They are added and
// removed under the gear in the corner, where the signature is written too.
ServiceTabs {
    id: emails

    objectName: "emails"
    deckKind: "mail"
    title: "Emails"
    icon: "images/apps/email.png"
    services: Mails.list
    isOn: key => Mails.find(key) !== null
    welcome: "All your email in one place. Add up to five accounts from Gmail, Outlook, iCloud Mail "
             + "or Yahoo Mail, each with a tab of its own."
    bannerServices: Mail.list.map(entry => ({ key: entry.key, icon: entry.icon,
                                               color: ({ gmail: "#c5221f", outlook: "#0f6cbd",
                                                         icloudmail: "#1a73e8", yahoomail: "#6001d2" })[entry.key] }))
    // A mail comes in, and an answer goes out.
    bannerLines: [
        { key: "gmail", text: "Your parcel is on its way", mine: false },
        { key: "gmail", text: "Thanks!", mine: true },
        { key: "outlook", text: "Agenda for Monday", mine: false },
        { key: "outlook", text: "Looks good", mine: true },
        { key: "icloudmail", text: "Photos from the trip", mine: false },
        { key: "icloudmail", text: "Lovely ❤️", mine: true },
        { key: "yahoomail", text: "Dinner on Friday?", mine: false },
        { key: "yahoomail", text: "I'm in", mine: true }
    ]
    clientFor: key => "MailClient.qml"
    hasClient: key => true
    gearMenu: [{ key: "add", label: "Add account…" }, { key: "manage", label: "Manage accounts…" },
               { key: "signature", label: "Signature…" }]
    onGearChosen: key => {
        if (key === "signature")
            signatureSheet.begin(null)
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

    // From a mail being written, which stays as it was.
    onSignatureAsked: signatureSheet.begin(Window.activeFocusItem)

    SignatureSheet {
        id: signatureSheet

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
