# Decisions

These are the starting point and may be reconsidered if measurements or tests speak against them.

## 2026-12-12: Foundation

| Decision | Reason |
|---|---|
| Build on Debian stable, not from scratch | The work can go into interface, defaults and installation |
| 64-bit x86 only | Computers about 10 years old can run it |
| labwc (Wayland) for window management | Light and ready-made |
| Qt 6 / QML for the interface | Good for touch and animation, can be developed on macOS |
| SDL for gamepads | Qt 6 has no gamepad support of its own |
| live-build in GitHub Actions | An x86 ISO can be built without owning a Linux computer |

## 2026-12-12: Browser

| Decision | Reason |
|---|---|
| Firefox ESR with DuckDuckGo as search engine and start page, telemetry off | DuckDuckGo's own browser does not exist for Linux |
| Search suggestions off | Otherwise what you type is sent before you press Enter |

The prototype on Mac shows web pages inside its own window with Apple's web engine, with an address bar of its own. That is only for trying out the flow. On Linux, Albatross starts Firefox as a separate window instead of carrying a web engine itself. How to get home from Firefox with keyboard and gamepad is not solved yet.

## 2026-12-12: Language and Files

| Decision | Reason |
|---|---|
| Interface and repository in English | The developer's choice |
| Part of the interface is written in C++ | QML cannot create folders |
| Files only works inside the home folder | Keeps it simple and avoids damage to the system |

## 2026-12-12: Home screen, closing and Writer

| Decision | Reason |
|---|---|
| An albatross button in every app instead of Home and close buttons | One way back that looks the same everywhere |
| To close, hold Esc or the albatross button for 1.3 seconds; letting go cancels | Nothing closes by accident, and it works the same with keyboard, mouse and touch |
| The time is shown in the Clock icon, the date under the bird when Clock is highlighted | A calmer home screen |
| Web has DuckDuckGo's own icon | Shows where it goes |
| Writer saves HTML files marked as made by Albatross | Opens in any browser, and other HTML files are never rewritten |
| Pictures are stored inside the document, and pasted or opened text may not fetch anything | A document is complete in itself and causes no network traffic |
| New documents are created in Files | One place for files |

The DuckDuckGo icon (`shell/images/apps/duckduckgo.png`) is their trademark, downloaded unchanged from duckduckgo.com. Check their terms before Albatross is given to the public.

## 2026-12-12: Documents, Inky and Tick Tock

| Decision | Reason |
|---|---|
| Files and Inky only reach `~/Albatross`, the user's document area | The user never sees the rest of the disk. Replaces "inside the home folder" above |
| The word processor is called Inky and opens with an empty page | Writing should start at once |
| A new document from Inky is not written to disk until it is saved | No empty files are left behind |
| The clock is called Tick Tock | The developer's choice |

## 2026-12-12: Settings and Squid

| Decision | Reason |
|---|---|
| Settings only offers choices that work: background, clock, hold time and chats | No buttons that do nothing |
| Squid shows the chats turned on in Settings, one tab each: WhatsApp and Messenger | One place for chats |
| Chats are off until turned on | Meta collects data from users of these services |
| Messenger is opened at facebook.com/messages | messenger.com closed in April 2026 |

## 2026-12-12: Names and icons

| Decision | Reason |
|---|---|
| Files is called Diggy, Inky is called Inks, Spreadsheets is called Cells | The developer's choice. Earlier entries use the old names |
| The icons of Squid, Inks, Cells and Diggy have playful details | Character, without losing what each app is |
| Pointing out Inks on the home screen shows up to four recent documents and "New" in small icons around it | Straight to what you were writing, without opening Diggy. Other apps can get the same |
| A blue number on the Squid icon counts unread messages, read from the chat page's title. It is a setting, off by default | The chats must keep running to know of new messages, which costs memory and keeps a connection open |
| "+" in Squid adds chats: Telegram, Discord, Slack, Google Messages and Element besides WhatsApp and Messenger. All off until added | Common services that have a web page. Signal has none |
| Inks saves by itself and has no save button. A new name applies when it has been typed | Nothing to remember and nothing to lose |
| In Diggy, files and folders are marked with a circle and then renamed, moved or deleted, or dragged with the mouse | Works the same with keyboard, mouse and touch |
| Delete moves to the hidden folder `.trash` in the document area. Nothing empties it yet, and Diggy cannot show it | A mistake must not destroy anything |
| Chats and cloud drives have the services' own icons, stored in the repository and unchanged | Recognisable at a glance, and nothing is fetched while running. They are trademarks: check each company's terms before a public release |
| Cloud drives (OneDrive, Google Drive, Dropbox, Proton Drive) are shown in Diggy as the service's own web page | Works without registering with each company. Files cannot be moved between drives; real sync, for example with rclone, is not decided |
| Cells is a spreadsheet that saves CSV files, with simple formulas | Other programs read CSV. No formatting, on purpose |
| Diggy, Inks and Cells share a top bar with the app's icon; Inks and Cells show a breadcrumb in it, Diggy above the file list | One way to find one's way in every app |
| The default background is a picture of an aurora over ice. Dawn, Night and Forest remain | The developer's picture |
| App icons are round and fill their circle on the home screen, with a grey rim | The developer's choice |
| Create is above the file list in Diggy; "+" for cloud drives is in the top bar | Each button next to what it adds to |
| The hard drive and each cloud drive in Diggy are tabs in the top bar, as the chats are in Squid. A cloud drive fills the window below them | One way to switch in both apps, and more room for the drive's page |
| Diggy has a light theme; the rest of Albatross is dark | The developer's choice |
| The albatross emblem is the logo in the middle of the home screen, and the circle for holding Esc has its blue and red | One identity. Check the terms of the tool that made the logo before a public release |
| The logo sits on frosted glass: the background blurred once in C++, not with a graphics effect | Keeps the picture visible and costs nothing while idle, also without a good graphics card |
| Mail is called Robin Email. Each service (Gmail, Outlook, Proton Mail, iCloud Mail, Yahoo Mail) is a tab with its own web mail, as the chats are in Squid | Works without Albatross handling passwords or mail. A mail program of our own (IMAP) would use less memory and work offline, but is much more work; not decided |
| On Deck takes the place of Photos in the ring. It lists what is marked to be dealt with: files and folders from Diggy, mail and chats through a button in Robin Email and Squid, and notes of one's own. A blue number on its icon tells how many are left | One picture of what needs doing |
| For mail and chats, On Deck keeps the text that was selected on the page (or its title) and the page's address | The services' pages cannot be looked into in any other way. Whether the address leads to the very message depends on the service |
| Where the Outlook inbox turned up after signing in is remembered and opened the next time | Its common sign-in asked for the user name every time |
| Cells has an fx button with twenty common Excel functions. Cells are marked by tapping the first and the last | Formulas without having to type them, also with a finger |
| Squid uses WhatsApp's own web page, not an API | Meta offers no API for private accounts, and unofficial clients risk getting the account banned |

## Proposals, not decided

- **Cloud services and stores:** Chrome, Play Store, Google Drive and OneDrive (in the sketch) are not preinstalled. Users add what they want. Play Store would also need a heavy Android layer on Linux.
- **Glass effects:** a background blurred in advance instead of live blur, if measurements on old graphics hardware show it is needed.

## Open questions

- How should Squid work on Linux? The tabs on the Mac use Apple's web engine. Carrying an engine on Linux is heavy, and separate Firefox windows would not be tabs inside Squid.
- How much memory do the chats need? WhatsApp in particular may be heavy on a 2 GB computer.

- Which old computer will be used for testing?
- Is there a gamepad to test with?
