# Privacy

## The promise

Albatross sends no telemetry, usage statistics or anything like it.

## Network connections

Everything the system itself connects to is listed here, with its purpose and how to turn it off. Programs that the user starts and uses, such as web pages in the browser, are not included.

No system has been built yet, so the list shows what is expected.

| Connection | Purpose | Can be turned off |
|---|---|---|
| Debian package servers | Updates | not decided |
| Time server (NTP) | Correct clock | not decided |
| Firefox background connections | Among other things protection from harmful sites and certificate checks | not investigated |

Firefox's start page is DuckDuckGo, so the browser connects there when opened.

Turning off telemetry in Firefox does not stop all background connections. Which ones remain must be measured.

The chats in Squid are off until turned on. An opened chat connects to the company behind it, which can collect data about its users. Albatross does not control that.

| Chat | Connects to |
|---|---|
| WhatsApp | web.whatsapp.com (Meta) |
| Messenger | facebook.com (Meta) |
| Telegram | web.telegram.org |
| Discord | discord.com |
| Slack | slack.com |
| Google Messages | messages.google.com |
| Element | app.element.io, and the Matrix server of the account |

Mail in Robin Email is off until added, and connects only when opened:

| Mail | Connects to |
|---|---|
| Gmail | accounts.google.com, mail.google.com |
| Outlook | outlook.office.com, login.microsoftonline.com, outlook.live.com (Microsoft) |
| Proton Mail | account.proton.me, mail.proton.me |
| iCloud Mail | www.icloud.com (Apple) |
| Yahoo Mail | mail.yahoo.com, login.yahoo.com |

Cloud drives in Diggy are also off until added, and connect only when opened:

| Drive | Connects to |
|---|---|
| OneDrive | onedrive.live.com (Microsoft) |
| Google Drive | drive.google.com |
| Dropbox | www.dropbox.com |
| Proton Drive | account.proton.me |

The pages themselves load further things from their companies and their suppliers. With "Show new messages on the home screen" turned on (off by default), the chats that are on connect when Albatross starts and stay connected.

## Kept on the computer

On Deck keeps its list in `~/.config/albatross/ondeck.ini`, as plain text: the names and places of marked files, and for mail and chats the text you chose when adding, which may be a piece of a message, and the address of the page. Nothing of it is sent anywhere.

## Verification

Before every release we listen to the network traffic of a freshly installed, untouched machine and compare it with this list. Preinstalled programs are included.
