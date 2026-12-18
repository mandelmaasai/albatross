# Signing in to mail and cloud drives

Emails (Gmail, Outlook) and Diggy (OneDrive, Google Drive, Dropbox) have their own views. The companies only let in programs that are registered.

Albatross has apps of its own, registered with Microsoft, Google and Dropbox, and their IDs are in `shell/registered-apps.json`. Where one is filled in, the user only presses **Sign in** and signs in on the company's page. **Use my own app** under the button is for those who would rather register an app of their own, and the steps below are for them. An app of one's own always goes before Albatross's.

Where the ID is still empty in `registered-apps.json`, the view asks for an app of one's own, as the steps below describe. Gmail is the exception: it uses an app password.

## For the developer: Albatross's own apps

Register as described below, once for each company, and put the IDs in `shell/registered-apps.json`: `microsoft` (one app for Outlook and OneDrive), `google` (`clientId` and `clientSecret`) and `dropbox`. They are compiled into the program. Google's ID and secret are not written in that file, as GitHub refuses the secret: copy the file to `shell/registered-apps.local.json`, which git does not take and which is used where it is there, and fill it in. For the builds in GitHub, add the repository secrets `GOOGLE_CLIENT_ID` and `GOOGLE_CLIENT_SECRET` (Settings, Secrets and variables, Actions). Use the same permissions as listed below. Google's review of the restricted scope `drive` has to be dealt with before others than test users can sign in without a warning, and Microsoft's publisher verification before work and school accounts can without an administrator.

Menu names on the companies' pages change now and then. The web page of each service is still available in Albatross for those who would rather not do this.

## Gmail

1. Turn on 2-Step Verification for the Google account.
2. Make an app password at <https://myaccount.google.com/apppasswords>.
3. In Emails, type the address and the 16 letters.

## Outlook and OneDrive

One registration serves both.

1. Go to <https://entra.microsoft.com> and open **App registrations**. A private account may first need a directory of its own, which a free Azure account gives. Azure asks for a payment card to check who you are.
2. **New registration.** Choose the account type that includes both organisations and personal Microsoft accounts. No redirect address is needed.
3. Under **Authentication**, set **Allow public client flows** to **Yes**.
4. Under **API permissions**, add these delegated Microsoft Graph permissions: `offline_access`, `openid`, `email`, `Files.ReadWrite`, `IMAP.AccessAsUser.All` and `SMTP.Send`.
5. Copy the **Application (client) ID** and type it in Albatross. Then type the code it shows on Microsoft's page.

For Outlook, IMAP must also be turned on: in Outlook on the web, under Settings, Mail, Forwarding and IMAP.

A work or school account may need an administrator's approval.

## Google Drive

1. Go to <https://console.cloud.google.com>, make a project and turn on the **Google Drive API**.
2. Set up the consent screen as **External**. While the app is in testing, Google ends the sign-in after seven days. Publishing it avoids that; Google then warns that the app is not verified.
3. Under **Credentials**, make an **OAuth client ID** of the type **Desktop app**.
4. Type the client ID and the secret in Diggy. Sign in on the page that opens in the browser.

## Dropbox

1. Go to <https://www.dropbox.com/developers/apps> and make an app with **Scoped access** to **Full Dropbox**.
2. Under **Permissions**, allow `files.metadata.read`, `files.content.read` and `files.content.write`, and submit.
3. Type the **App key** in Diggy, sign in on the page that opens, and paste the code Dropbox shows.

## WhatsApp

No registration is needed. Turn WhatsApp on in Settings, open Squid and choose **Link WhatsApp**. On the phone: WhatsApp, Settings, **Linked devices**, **Link a device**, and point the camera at the code.

This uses an unofficial library. Meta does not allow it and can suspend the account, so consider trying with a number you can do without.
