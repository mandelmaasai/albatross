.pragma library

// The mail services Robin Email can show. "key" is the name of the setting in
// Prefs. The addresses lead to the sign-in page, or to the mail once signed in.
const list = [
    { key: "gmail", icon: "gmail.png", name: "Gmail",
      url: "https://accounts.google.com/ServiceLogin?service=mail&continue=https%3A%2F%2Fmail.google.com%2Fmail%2F" },
    // outlook.live.com shows an advertisement to visitors who are not signed in.
    // That sign-in asks who one is every time, also for a private account whose
    // inbox is at outlook.live.com. See "landed" in ServiceTabs.qml.
    { key: "outlook", icon: "outlook.png", name: "Outlook", url: "https://outlook.office.com/mail/",
      inboxes: ["https://outlook.live.com/mail/", "https://outlook.office.com/mail/"],
      signedOut: "https://www.microsoft.com/" },
    { key: "protonmail", icon: "protonmail.png", name: "Proton Mail", url: "https://account.proton.me/mail" },
    { key: "icloudmail", icon: "icloudmail.png", name: "iCloud Mail", url: "https://www.icloud.com/mail" },
    { key: "yahoomail", icon: "yahoomail.png", name: "Yahoo Mail", url: "https://mail.yahoo.com/" }
]
