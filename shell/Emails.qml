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
    startSteps: [
        { key: "add", text: "Add an account", action: true, done: Mails.list.length > 0,
          about: "Gmail, Outlook, iCloud Mail or Yahoo Mail, step by step." },
        { key: "read", text: "Read an email", done: Prefs.stepDone("emails/read"),
          about: "Choose one in the list to open it." },
        { key: "write", text: "Send an email", done: Prefs.stepDone("emails/write"),
          about: "New writes one, and Reply answers the one you are reading." },
        { key: "mark", text: "Star or flag an email", done: Prefs.stepDone("emails/mark"),
          about: "It then appears in On Deck, so that you remember it." },
        { key: "signature", text: "Write a signature", action: true, done: Prefs.signature.trim() !== "",
          about: "Your sign-off, ready to add to any email." }
    ]
    onStartChosen: key => {
        if (key === "signature")
            signatureSheet.begin(null)
        else
            addMailSheet.begin()
    }

    welcomePicture: "images/background-blue-mountains.jpg"
    welcomeTitle: "Emails"
    welcomeTagline: "Read  ·  Write  ·  Reply"
    welcomeIcon: "images/welcome/email-icon.png"
    welcomeKey: "emails"
    // Take a tour: the accounts, reading, writing, and what goes to On Deck.
    tourSteps: [
        { target: null, title: "Emails", pictures: Mail.list.map(entry => "images/services/" + entry.icon),
          text: "All your email in one place, from Gmail, Outlook, iCloud Mail and Yahoo Mail." },
        { target: emails.gearButton, title: "Add an account",
          text: "Add account… under the gear adds an email account, step by step. Manage accounts… "
                + "renames one or takes it away." },
        { target: emails.added.length > 0 ? emails.tabsRow : emails.firstAccountButton,
          title: "Your accounts",
          text: "Each account gets a tab here. You can have up to " + Mails.most + "." },
        { target: null, title: "Read and write",
          text: "Your emails are listed at the left, and the one you choose opens beside them. New "
                + "writes an email, and Reply answers the one you are reading." },
        { target: null, title: "Star or flag", pictures: ["images/badges/star.svg", "images/badges/flag.svg",
                                                            "images/apps/ondeck.png"],
          text: "An email you star or flag appears in On Deck. Tick it off there, and the star or "
                + "flag goes away." },
        { target: emails.gearButton, title: "Signature",
          text: "Your sign-off, ready to add to any email. Write it under the gear." },
        { target: emails.questionButton, title: "Help",
          text: "Take this tour again from here whenever you like." }
    ]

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
