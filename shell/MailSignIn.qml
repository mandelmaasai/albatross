import QtQuick
import "mail.js" as Mail

// Signing in to an email account, the way its service wants it: when it is added in
// Settings, and in Emails if the service no longer accepts the old sign-in.
SignIn {
    id: form

    required property MailBox mailBox
    readonly property var service: Mail.find(mailBox.provider)
    // Signed in to on the company's page, with nothing to type here.
    readonly property bool inBrowser: !service?.page

    plain: true
    heading: "Sign in to " + (service?.name ?? "")
    registeredExplanation: "You sign in on " + (service?.company ?? "") + "'s own page, in the "
                           + "browser. Albatross never sees the password."
    explanation: (service?.company ?? "") + " asks for an app password: a password only for this "
                 + "computer. " + (service?.steps ?? "")
                 + " It is kept on this computer, not encrypted."
    helpPage: service?.page ?? ""
    helpText: inBrowser ? "" : "Open " + service.company + "'s page"
    fields: inBrowser ? [] : [{ key: "address", label: "Email address", value: mailBox.address },
                              { key: "password", label: "App password", secret: true }]
    waiting: mailBox.state === "waiting"
    signInPage: mailBox.signInPage
    notice: mailBox.notice
    onSubmitted: values => inBrowser ? mailBox.signIn()
                                     : mailBox.signInWithPassword(values.address, values.password)
    onCancelled: mailBox.cancelSignIn()
}
