pragma Singleton

import QtQuick
import "mail.js" as Mail

// The email accounts of the profile, which are added in Settings. Each has a tab in
// Emails, with the name the user gave it. What is needed to sign in is kept by MailBox.
QtObject {
    id: mails

    // The most accounts a profile may have.
    readonly property int most: 5
    readonly property bool full: list.length >= most

    // As {key, name, service, icon}, the oldest first. "key" is what everything else
    // calls the account.
    readonly property var list: read().map(account => ({
        key: account.id, name: account.name, service: account.service,
        icon: Mail.find(account.service).icon
    }))

    function read() {
        try {
            const found = JSON.parse(Prefs.mailAccounts)
            return Array.isArray(found) ? found.filter(account => Mail.find(account.service)) : []
        } catch (error) {
            return []
        }
    }

    // An account was signed in to again, perhaps with another address.
    signal renewed(string key)

    function find(key) {
        return list.find(account => account.key === key) ?? null
    }

    // Whether another account is called this already. The one with the key does not count.
    function taken(name, key) {
        return list.some(account => account.key !== key
                         && account.name.toLowerCase() === name.trim().toLowerCase())
    }

    function rename(key, name) {
        Prefs.mailAccounts = JSON.stringify(read().map(account => account.id !== key ? account
                : { id: account.id, name: name.trim(), service: account.service }))
    }

    // What the next account is to be kept under.
    function nextKey() {
        return "mail" + (Prefs.mailMade + 1)
    }

    function add(key, name, service) {
        if (full || find(key) || !Mail.find(service))
            return
        Prefs.mailMade += 1
        Prefs.mailAccounts = JSON.stringify(read().concat([{ id: key, name: name.trim(),
                                                             service: service }]))
    }

    function remove(key) {
        Prefs.mailAccounts = JSON.stringify(read().filter(account => account.id !== key))
        // It may have been told to be quiet.
        Notices.allow(key, true)
        // Its stars and flags are no longer seen, so they leave On Deck.
        Deck.forgetMarked(key)
    }

    // There used to be one account for each service, with the service's name.
    function takeOver() {
        for (const service of ["gmail", "outlook"]) {
            if (!Prefs[service])
                continue
            Prefs[service] = false
            add(service, Mail.find(service).name, service)
        }
    }

    Component.onCompleted: takeOver()
}
