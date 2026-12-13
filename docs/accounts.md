# Signing in to mail and cloud drives

Robin Email (Gmail, Outlook) and Diggy (OneDrive, Google Drive, Dropbox) have their own views. The companies only let in programs that are registered, and no program called Albatross is registered yet. Each user therefore registers one of their own, once. Gmail is the exception.

Menu names on the companies' pages change now and then. The web page of each service is still available in Albatross for those who would rather not do this.

## Gmail

1. Turn on 2-Step Verification for the Google account.
2. Make an app password at <https://myaccount.google.com/apppasswords>.
3. In Robin Email, type the address and the 16 letters.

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
