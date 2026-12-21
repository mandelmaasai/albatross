.pragma library

// The services an email account can be with, all in Emails's own view. Outlook is
// signed in to in the browser. The others want an app password: a password of its own
// for one program, which is made on the company's page. "mark" is what the service
// calls a mail that is marked to come back to: a star or a flag.
const list = [
    { key: "gmail", icon: "gmail.png", name: "Gmail", company: "Google", mark: "star",
      page: "https://myaccount.google.com/apppasswords",
      steps: "Turn on 2-Step Verification for your Google account first. Then make an app "
             + "password on Google's page." },
    { key: "outlook", icon: "outlook.png", name: "Outlook", company: "Microsoft", mark: "flag" },
    { key: "icloudmail", icon: "icloudmail.png", name: "iCloud Mail", company: "Apple", mark: "star",
      page: "https://account.apple.com",
      steps: "On Apple's page, choose Sign-In and Security, and then App-Specific Passwords." },
    { key: "yahoomail", icon: "yahoomail.png", name: "Yahoo Mail", company: "Yahoo", mark: "star",
      page: "https://login.yahoo.com/account/security",
      steps: "On Yahoo's page, choose to make an app password." }
]

function find(key) {
    return list.find(entry => entry.key === key)
}
