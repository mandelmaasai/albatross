# Signing in to mail and cloud drives

Email accounts are added in Emails, under the gear, **Add account…**: a name for the account, the service (Gmail, Outlook, iCloud Mail or Yahoo Mail), and then signing in. A profile can have five, also several with the same service. Each has a tab in Emails.

Outlook and the cloud drives in Diggy (OneDrive, Google Drive, Dropbox) are signed in to on the company's own page. Those companies only let in programs that are registered.

Albatross has apps of its own, registered with Microsoft, Google and Dropbox, and their IDs are in `shell/registered-apps.json`. Where one is filled in, the user only presses **Sign in** and signs in on the company's page. In Diggy, **Use my own app** under the button is for those who would rather register an app of their own, and the steps below are for them. An app of one's own always goes before Albatross's.

Where the ID is still empty in `registered-apps.json`, Diggy asks for an app of one's own, as the steps below describe. Outlook always uses Albatross's.

## For the developer: Albatross's own apps

Register as described below, once for each company, and put the IDs in `shell/registered-apps.json`: `microsoft` (one app for Outlook and OneDrive), `google` (`clientId` and `clientSecret`) and `dropbox`. They are compiled into the program. Google's ID and secret are not written in that file, as GitHub refuses the secret: copy the file to `shell/registered-apps.local.json`, which git does not take and which is used where it is there, and fill it in. For the builds in GitHub, add the repository secrets `GOOGLE_CLIENT_ID` and `GOOGLE_CLIENT_SECRET` (Settings, Secrets and variables, Actions). Use the same permissions as listed below. Google's review of the restricted scope `drive` has to be dealt with before others than test users can sign in without a warning, and Microsoft's publisher verification before work and school accounts can without an administrator.

Menu names on the companies' pages change now and then. The web page of each cloud drive is still available in Diggy for those who would rather not do this.

## Gmail, iCloud Mail and Yahoo Mail

These want an app password: a password only for Albatross, made on the company's page. The button in the window opens the page.

- **Gmail:** turn on 2-Step Verification for the Google account, and make the password at <https://myaccount.google.com/apppasswords>.
- **iCloud Mail:** at <https://account.apple.com>, **Sign-In and Security**, **App-Specific Passwords**.
- **Yahoo Mail:** at <https://login.yahoo.com/account/security>.

Then type the address and the password in the window.

## Outlook and OneDrive

One registration serves both.

1. Go to <https://entra.microsoft.com> and open **App registrations**. A private account may first need a directory of its own, which a free Azure account gives. Azure asks for a payment card to check who you are.
2. **New registration.** Choose the account type **Any Entra ID Tenant + Personal Microsoft accounts**.
3. Under **Authentication**, choose **Add a platform**, **Mobile and desktop applications**, and type `http://localhost`. That is where the browser goes back to Albatross; the port may be any. Set **Allow public client flows** to **Yes**.
4. Under **API permissions**, add these delegated Microsoft Graph permissions: `offline_access`, `openid`, `email`, `profile`, `Files.ReadWrite`, `Mail.ReadWrite` and `Mail.Send`.
5. Copy the **Application (client) ID** and type it in Diggy, for OneDrive. Then sign in on the page that opens in the browser.

A work or school account normally needs an administrator's approval for mail, once for the whole organisation. For the organisation where the app is registered: **Grant admin consent** under **API permissions**. IMAP and SMTP need not be turned on.

## Google Drive

1. Go to <https://console.cloud.google.com>, make a project and turn on the **Google Drive API**.
2. Set up the consent screen as **External**. While the app is in testing, Google ends the sign-in after seven days. Publishing it avoids that; Google then warns that the app is not verified.
3. Under **Credentials**, make an **OAuth client ID** of the type **Desktop app**.
4. Type the client ID and the secret in Diggy. Sign in on the page that opens in the browser.

## Dropbox

1. Go to <https://www.dropbox.com/developers/apps> and make an app with **Scoped access** to **Full Dropbox**. This cannot be changed afterwards: with **App folder**, only a folder of Albatross's own is shown.
2. Under **Permissions**, allow `files.metadata.read`, `files.content.read` and `files.content.write`, and submit.
3. Under **Settings**, **Redirect URIs**, add `http://localhost:27351`, exactly so. Let **Allow public clients (Implicit Grant & PKCE)** stay on **Allow**.
4. Copy the **App key** from the same page and type it in Diggy. The **App secret** is not used. Then sign in on the page that opens in the browser.

## WhatsApp

No registration is needed. In Squid, choose the gear, **Add account…** and WhatsApp, and follow the window. On the phone: WhatsApp, Settings, **Linked devices**, **Link a device**, and point the camera at the code.

This uses an unofficial library. Meta does not allow it and can suspend the account, so consider trying with a number you can do without.
