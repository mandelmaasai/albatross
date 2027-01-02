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
| live-build, for the ISO | Debian's own way to make a system that starts from a USB stick |

## 2026-12-12: Browser

| Decision | Reason |
|---|---|
| Firefox ESR with DuckDuckGo as search engine and start page, telemetry off | DuckDuckGo's own browser does not exist for Linux |
| Search suggestions off | Otherwise what you type is sent before you press Enter |

The prototype on Mac shows web pages inside its own window with Apple's web engine, with an address bar of its own. That is only for trying out the flow. On Linux, Albatross starts Firefox as a separate window instead of carrying a web engine itself. The way home from Firefox is the strip described under 2026-12-14.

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
| To close, hold Esc or the albatross button for 0.8 seconds; letting go cancels. The time cannot be set (the developer's choice, 2026-12-18: it works best) | Nothing closes by accident, and it works the same with keyboard, mouse and touch |
| The time is shown in the Clock icon, the date under the bird when Clock is highlighted | A calmer home screen |
| Web has Firefox's icon (2026-12-18; before that DuckDuckGo's). The search engine in Firefox is still DuckDuckGo | The developer's choice: it shows which program opens |
| Writer saves HTML files marked as made by Albatross | Opens in any browser, and other HTML files are never rewritten |
| Pictures are stored inside the document, and pasted or opened text may not fetch anything | A document is complete in itself and causes no network traffic |
| New documents are created in Files | One place for files |

The icons of Firefox (`shell/images/apps/firefox.png`, from Mozilla's source code), DuckDuckGo (`shell/images/apps/duckduckgo.png`, from duckduckgo.com) and Google (`shell/images/services/google.svg`, drawn after theirs) are trademarks. The first two are unchanged. Check their terms before Albatross is given to the public.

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
| A cloud drive has its folders to the left and **+ Create** (Folder, Document, Spreadsheet), as Computer. A new document is made on the computer and sent when closed. **+ Add file** is gone | The developer's choice (2026-12-19). For now no button sends a file that is on the computer to the drive. The tree only knows what is in folders that have been opened, so nothing more is fetched than before. The drive's trash is not in the tree |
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
| Mail is called Emails (first Robin Email, see 2026-12-17). Each service (Gmail, Outlook, Proton Mail, iCloud Mail, Yahoo Mail) is a tab with its own web mail, as the chats are in Squid | Gmail and Outlook have since got a view of their own, see below; the others are still web mail |
| On Deck takes the place of Photos in the ring. It lists what is marked to be dealt with: files and folders from Diggy, mail and chats through a button in Emails and Squid, and notes of one's own. A blue number on its icon tells how many are left | One picture of what needs doing |
| For mail and chats, On Deck keeps the text that was selected on the page (or its title) and the page's address | The services' pages cannot be looked into in any other way. Whether the address leads to the very message depends on the service |
| Where the Outlook inbox turned up after signing in is remembered and opened the next time | Its common sign-in asked for the user name every time |
| Cells has an fx button with twenty common Excel functions. In its window, the cells of a function are chosen by tapping the first and the last | Formulas without having to type them, also with a finger |
| WhatsApp has a simple view of its own, through the unofficial library whatsmeow in a helper program written in Go (`shell/courier`) | The developer's choice. It should use far less memory than the web page. Meta does not allow it, and the account can be suspended. The library only exists in Go |
| The helper uses an SQLite written in Go and is built without C. It is left out if Go 1.26 or newer is missing | One program without new system libraries, and the rest of Albatross still builds |
| The helper keeps the messages itself. Text, pictures and GIFs are shown; films, sound, calls and the rest are left to the phone | WhatsApp does not keep messages for a linked device. A small client was asked for |
| A GIF is played with Qt Multimedia, loaded only when one is opened | WhatsApp's GIFs are short films. On the Mac it added about 14 MB while playing; not measured on Linux |
| Emojis are chosen from a list of 128 in Squid. On Linux they need the font fonts-noto-color-emoji | Works with keyboard, pointer, finger and gamepad, without an on-screen keyboard |
| Inks saves DOCX. Cells saves XLSX, or CSV if chosen | Other people's programs read them. HTML documents from before are still opened and kept as HTML |
| DOCX and XLSX are read and written by our own code on top of zlib, instead of a library | Qt cannot do it, zlib is already loaded by Qt, and an office library would not fit the memory budget. Only what Inks and Cells can show is kept |
| A DOCX or XLSX made by another program is never written over. Changes are saved in a copy | It can hold things that would be lost, such as tables, charts or more sheets |
| Changing a spreadsheet between XLSX and CSV moves the old file to the trash. Losing formatting is asked about first | One spreadsheet stays one file, and nothing is deleted |
| Several cells are marked by dragging, with Shift, or with a dot in the corner of the marked cell | Dragging is what one knows with a mouse; the dot is for a finger, which otherwise scrolls |
| In Diggy a click on a file chooses it, and what can be done with it is shown as buttons, with Open first. Folders open at once | Nothing is opened by mistake, and everything can be reached without a small menu |
| Gmail, Outlook, OneDrive, Google Drive and Dropbox have views of their own, written in C++ and QML on Qt Network. The web page remains as a choice | They work like the rest of Albatross and need no web engine. No new dependency |
| Mail is shown as plain text, only the inbox, and a connection is made for each thing done | Simple, light, and nothing in a mail can report that it was read |
| Sign-ins use OAuth, except Gmail, which uses an app password. Users register their own app with each company | Albatross never sees those passwords. A registration of Albatross's own is needed before others than the developer can use it easily. Replaced below, 2026-12-16, for everything but Gmail |
| A file from a cloud drive is fetched to be worked on and sent back when closed. If it was changed there meanwhile, it is saved as a copy | Nothing is written over |
| "Show new messages on the home screen" is on by default | The number on Squid is expected. It costs memory, so it can be turned off |
| Folders are renamed, moved and deleted from the three dots in the tree | A click on a folder opens it, so it cannot also choose it |
| Diggy has a trash, which remembers where things were. Nothing in it is among the recent documents | A mistake can be undone, and what is thrown away stays out of sight |

## 2026-12-13: Profiles

| Decision | Reason |
|---|---|
| A profile is a name, a password and a home folder of its own, where documents, settings, accounts and chats are kept | Like any operating system. Albatross already keeps everything under the home folder |
| In the finished system the profiles are Debian's own users, and Debian is not modified | Linux already keeps users apart, checks passwords (PAM) and protects their files. A system of our own would be weaker, and a changed Debian would have to be maintained by us |
| Albatross adds its own login screen, through greetd, and a small program with the right to create users (not built yet) | greetd is in Debian and light. Only that one small program needs to run as administrator |
| Until then the prototype keeps the list of profiles itself (`src/profiles.cpp`), with salted password hashes | So that the screens can be tried on the Mac. It closes Albatross, not the files |
| The first profile takes over the home folder that Albatross already used. Only it can allow new profiles | Nothing is moved or lost. Like the first user of an installed system |
| On the Mac, every profile but the first is run through a link with a name of its own | Apple's web engine keeps logins under the program's name. So each profile gets web pages inside Albatross without sharing logins. On Linux the system's users will keep them apart |

## 2026-12-13: Home screen, second round

| Decision | Reason |
|---|---|
| The bird is in the lower left corner in a large circle, with Settings above it and the power button to the right, mirroring each other. The left and lower edge of the large circle are outside the window. The middle of the screen was tried too | The middle of the picture is left free, and the three belong together |
| The name of what is highlighted is written in an arc at the top of the circle, and rolls if it does not fit | One place to read it, also for long names of documents |
| The circles are blurred glass with no colour of their own and a thin rim; the icons are thin white lines | They stand out from the picture without hiding it |
| The faint bird in the upper left corner of the home screen is gone. The albatross buttons in the apps remain | The bird is already on the home screen |
| Settings is no longer in the ring, and neither it nor the power button can be moved. Icons cannot be moved into that corner | What concerns the computer itself is in one place, and is always found there |
| Log out, Restart and Shut down wait behind the power button, smaller and without their symbols, with only a rim of each sticking out. A press on the button (which cannot be held) brings them out, evenly on a circle around it, and each of them has to be held | The developer's choice (2026-12-19): one can see that there is a next step. The same hold as for closing an app, so that nothing is turned off by mistake |
| An app that is open has a thick ring of three parts around its icon, turning clockwise once in twenty seconds (it was eight, which the developer found too fast). One that plays sound sends out small notes. Both are drawn twenty times a second, and only while the home screen is seen | The developer's choice (2026-12-19). Twenty times a second is smooth enough for something this slow, and lighter on an old computer than sixty. Not measured on one |
| What is playing is asked of PipeWire every other second with `pw-dump`, which comes with PipeWire, and only while the home screen is seen and something is open. A program is matched to its icon by what it calls itself | Nothing new to install, and nothing runs while there is nothing to show. A program that calls itself something else than expected gets no notes. Albatross's own apps play no sound. Not tried on Linux |
| Restart and shut down use `systemctl` | It is in Debian already, and asks no administrator's password of the person at the computer |
| Icons are moved by holding and dragging, or by holding Enter and using the arrows. One put on another changes places with it. The places are kept per profile, and Settings puts the ring back | Every way of steering can do it, and no icon can hide another |
| Enter and Space open an icon when the key is let go | Holding the key has to be told apart from pressing it |
| Clicking On Deck shows the six latest things on it around the icon, and All | One click to the thing itself, like the recent documents of Inks |


- **Cloud services and stores:** Chrome, Play Store, Google Drive and OneDrive (in the sketch) are not preinstalled. Users add what they want. Play Store would also need a heavy Android layer on Linux. (Changed 2027-01-01: an owner can add Google Play, through Waydroid; see there.)
- **Glass effects:** a background blurred in advance instead of live blur, if measurements on old graphics hardware show it is needed.

## 2026-12-13: Building for Debian

| Decision | Reason |
|---|---|
| Every push is built and tested in GitHub Actions in a Debian 13 container, x86-64 | The development is on a Mac with a newer Qt. What does not work with Debian's is found at once |
| Go for the WhatsApp helper is taken from trixie-backports; nothing else is | Debian stable's own Go is too old for the library |

## 2026-12-13: Albatross as a distribution

| Decision | Reason |
|---|---|
| greetd starts the login screen in labwc instead of a text console, and each login starts labwc with Albatross for that user | As decided for profiles above. No desktop environment and no display manager of any weight |
| A profile is a Debian user in the group `albatross`; the one with the lowest number is the owner. The full name is the profile's name, and the user name is made from it | Nothing kept beside the system's own list of users |
| A small program without Qt (`shell/system/profiles.cpp`) is all that runs as administrator. sudo lets the login screen create the first profile with it (and, from 2026-12-17, a profile create the others, see below), and a profile change its own password | A profile that is logged in cannot make users, and what runs as administrator is short enough to read |
| On the Mac, and when not installed, the profiles are still the stand-in | So that the screens can be tried out there |
| The terminal is part of Albatross, on libvterm | It has the albatross button and closes like every app. A terminal program of its own could not. libvterm is small and in Debian |
| A short press on Esc goes to the terminal; only a held one closes it. Ctrl+W goes to the shell there | Programs in a terminal need both keys |
| The boot menu is hidden; Esc during the first second still shows it | Nothing to choose at start, but a way in when something is broken |
| `polkitd` is installed | Without it only the administrator can shut down and restart. Its memory use is not measured |

## 2026-12-13: Versions and updates

| Decision | Reason |
|---|---|
| Albatross is one Debian package, made with CPack from the same install rules | `apt` brings in what a new version needs, and can put the previous one back |
| A version is marked with a tag (`v0.2`). GitHub builds, tests and publishes it; a push alone publishes nothing | Half-finished work does not reach anybody |
| Check for updates installs only what is signed with a key that stays on the developer's Mac, and only for the owner of the computer | Somebody who takes over the GitHub account still cannot reach the computers. Signing is once per version, however many computers there are |
| What is signed is a small file with the version and the checksums of its packages, kept in `release/` on `main`. `ssh-keygen` signs and checks it | One signature for each version. OpenSSH is on the Mac and in Debian, and the file is fetched without GitHub's programming interface and its limits |
| There are two keys, one in reserve, and both are trusted by every installation | If one is lost, installed computers can still be updated |
| The update is done by a short shell program run as administrator (`distro/package/update`), which takes nothing from whoever starts it but the owner's password | Short enough to read, and what it installs is decided by the signature |
| The package is pointed to from greetd by an addition to its service, with settings of its own | A package may not write over another's file |
| Albatross is installed **without what Debian only recommends** (`--no-install-recommends`), by `install.sh`, by updates and later in the ISO. What of it is needed is named in the package. Downloaded apps are installed as before, without recommended packages, and get the Vulkan driver when they need it | The developer's choice (2026-12-19): as small as possible, with everything still working. Worked out from Debian's lists it saves about 300 MB. Gone are, among others, translations, extra terminal tools and what is for mobile broadband and for sharing the internet, which Albatross has no buttons for. The build measures a clean installation each time |
| The system's log is kept to 50 MB | It had grown to 380 MB in the developer's virtual machine, and the goal is 2 GB for the whole system |

## 2026-12-13: Network, battery and volume

- Four small buttons stand in an arc around the bird: Settings, the network, the battery and power. The choices of the power button unfold further out.
- The network button shows the signal, a cable, or a line across when there is no network. Pressing it opens **Wi-Fi**, a view like the other apps, with the albatross button.
- The battery button shows a plug when the cord is in, or there is no battery, and otherwise how much is left. It opens nothing.
- How things are is read from Linux's own files every five seconds. No program is started and nothing is added for it.
- Wireless networks are handled by **NetworkManager**, through `nmcli`. A password is given to it on standard input, never as an argument. A polkit rule lets the members of `albatross` who sit at the computer connect without an administrator's password.
- Sound is **PipeWire** with WirePlumber. Debian without a desktop has no sound server, and Firefox needs one.
- The volume keys are bound in the window manager, so that they also work over the browser. The bar that shows the volume is Albatross's own and is therefore not seen over another program.
- What NetworkManager and PipeWire cost in memory has **not been measured**, and it counts against the 500 MB.

## 2026-12-14: Apps to download, and other programs' windows

| Decision | Reason |
|---|---|
| Apps to download come from Flathub. Snapcraft is left out | Snapcraft does not meet the principles: its service always runs, updates by itself and tells the store which computer it is and what is installed |
| Downloaded apps do not have to work with touch or a gamepad. Albatross's own interface does | Albatross cannot decide how other programs are made |
| Above another program's window lies a strip, high enough for a thumb, with the albatross button. Holding it closes the window | A way back from Firefox and downloaded apps, held like everywhere else |
| The strip is part of Albatross itself: a second surface through the layer shell (LayerShellQt), and the windows are seen through wlroots' protocol for taskbars | No second program in memory. Both are what panels and taskbars use |
| Other programs' windows are maximized below the strip. A window that fills the screen, such as a film, covers it | The strip is always in the same place, but not in the middle of a film |
| Alt+F4 closes another program's window, never Albatross | The way from the keyboard, since the keys go to the other program |

Holding Esc does not work inside other programs. The keys go to the program in front, and Wayland gives no way to listen to them from outside. Alt+F4 and the strip close them. Neither the memory nor the strip on a real screen has been tried.

## 2026-12-14: A light interface

| Decision | Reason |
|---|---|
| Albatross has the colours and typeface of Moleant Discover: light greys, white bars and cards, and Poppins | The developer's choice. Replaces the dark theme, and Diggy's light one |
| A button is round with a dark grey outline and fills under the pointer; the chosen one is soft blue; what the keyboard or gamepad is on has a thick blue ring | Buttons are seen to be buttons, and the three states cannot be taken for each other |
| The colours are named in one place, `shell/Theme.qml` | A colour is changed once |
| The glass on the home screen is tinted light grey, and its icons and writing are dark. The wallpapers are kept | They can be read on every picture |
| Poppins is built into the program (`shell/fonts`, SIL Open Font License), not fetched | No network connection, and it looks the same everywhere. About 0.5 MB |
| Documents and spreadsheets keep their own fonts, and the terminal stays dark | What is written is not part of the interface |

## 2026-12-15: Apps from Flathub, downloads and dates

| Decision | Reason |
|---|---|
| Flathub is off until turned on under Settings, App stores. Then **Apps** is on the home screen | Nothing is fetched or shown that was not asked for |
| Apps are searched for, installed, opened and removed in Albatross's own view. They are not put in the ring | The ring stays as it is, and the view works with keyboard, mouse and touch |
| `flatpak` does the work, installed for the profile that is logged in | No administrator's password. But each profile downloads and keeps its own copy |
| An app only reaches `~/Albatross`, and neither of the message buses. Albatross sets this before every installation and start, and does neither if it cannot | Apps often ask for the whole disk, which would give them accounts and chats. `host:reset` forgets what the app asked for; denying only `host` leaves some of it |
| Firefox downloads to `~/Albatross`, and it is told to other programs as the folder for downloads and documents | What is fetched is found at the top of Diggy |
| Diggy shows when a file was made. Saving in Inks and Cells keeps the date, in an attribute of the file (`user.albatross.created`) | Saving replaces the file, which the disk sees as a new one |

Measured in the ARM virtual machine:

- One app, GNOME Text Editor, with what it needs takes **1.7 GB** of disk. Apps that share these parts take less. This weighs on an old computer with a small disk.
- After Text Editor had run and been closed, 322 MB of 1966 MB were in use. That is not the measurement of idle memory in the goals.
- Without the limit, Text Editor could list `~/.config/albatross`.

Not tried on Linux: the limit, the choosing of files inside a limited app, the icons from the catalogue, and the folders for downloads. A file that another program saves by replacing it gets a new creation date.

## 2026-12-15: One branch

| Decision | Reason |
|---|---|
| Work happens on one branch, `main`, and not on a new branch for each thing. The `apps` branch is merged into `main` when its tests pass | Several sessions share one folder, so a branch switch or a commit in one changes the files of the others. One branch is simpler for one developer |
| GitHub's build is the check that `main` builds, and a version is made only after a green build | Without branches, nothing else stops a broken commit |

## 2026-12-15: Apps from Flathub on the home screen, and fewer apps

| Decision | Reason |
|---|---|
| Each app installed from Flathub gets a round icon in the ring and opens in a window of its own, with the strip above it. The Apps view only searches, installs and removes | An app is one of the things on the home screen, and is not "inside" another app. The icon stays when Flathub is turned off |
| The icon is the one the app itself put in `~/.local/share/flatpak/exports`, or else the catalogue's. Albatross asks `flatpak list` at every start | It is asked of the computer only, and nothing is fetched. This costs one short program run at the start, which has not been measured |
| A second press within four seconds does not start the app again | An app takes a while to show |
| The Flathub logo is Flathub's own file, unchanged, in `shell/images/services/flathub.svg`. It is licensed CC BY-SA 4.0 and is named in `shell/README.md` | The logo says what the switch and the tab connect to. The licence asks for a mention of the source, and nothing else is changed in it |
| **Music** and **Video** are removed from the home screen | They were only placeholders. The ring has two icons fewer, which changes where the others lie: Terminal is the furthest to the left, and Tick Tock the lowest |

## 2026-12-15: Inks gets headings and a table of content

| Decision | Reason |
|---|---|
| Inks is for writing with pictures and tables, and for structure. Cells stays as it is for spreadsheets | The developer's choice. Tables with functions will come in Inks, using the same calculations as Cells |
| Paragraphs are Normal or Title 1 to Title 4. They are chosen in the list first in the toolbar, or with Ctrl+Alt and 0 to 4 as in Word | A few levels are enough, and the keys are the ones people know |
| A title is bold and larger than the text (1.85, 1.5, 1.25 and 1.1 times). Going back to Normal removes the size and the bold, also from what was made bold by hand | The look follows from the level and nothing else needs choosing |
| In the file a title is Word's own style, `Heading1` to `Heading4`, with the size written in each run as well. Word's headings 1 to 4 are read as titles, and shown in the table of content too. Heading 5 and above are ordinary text | Word and others see the headings. Nothing in the format is Albatross's own |
| The table of content is a list to the left of the page, "Table of content", with the title under the cursor marked. Click, or Tab and Enter, goes to it | One can see where one is, and go there, with keyboard, mouse and touch |
| The page is a white sheet, at most 900 pixels wide, on grey | A document looks like a page |

| A table is made with the table button in the toolbar, below the line of the cursor. Its cells work as in Cells (same calculations, same fx window and the same way of marking cells), and it is dragged by the handle in its buttons, or moved with the arrow keys when the handle has the keyboard (Shift for larger steps). It can get a row or a column more or less at the end, and is deleted after a yes | Cells and tables should be one thing to learn. Rows and columns in the middle, formatting of cells and moving by dragging the cells themselves are left out to keep it simple |
| A table floats over the text. Its place is kept from the left edge of the sheet and the top of the text, not tied to a paragraph. Text does not flow around it | Free movement was asked for. Wrapping text around is much more work, and a table can be put in empty space |
| In the DOCX file a table is written twice: as an ordinary Word table (named `AlbatrossTable`) with what the cells show, put before the first paragraph that lies below its top, so that Word shows it about right; and as `word/albatross-tables.json` with the exact place, size and what was typed, formulas included. Albatross reads only the second, and only from a file that Albatross made. At most 50 tables of 99 rows and 26 columns, and 4000 characters in a cell | Other programs see the numbers. A formula and a place that Word cannot keep are not lost. A file from another program is never trusted for this |
| Old HTML documents cannot hold tables. The table button is off there | HTML has no place for it, and such a document is only kept as it is |

| Chosen text becomes a task with "+ On Deck" in the toolbar (or Ctrl+Shift+D): a question first, with the text as the suggestion, then a note in On Deck that says which document it is from. The note holds the text, not a link into the document | The same dialog as in On Deck. A link into a document would break when the text changes |

| A table is sized by its Size button (rows and columns written in a window) or by dragging its lower right corner, which adds and removes rows and columns as it goes; what is in cells that go away is kept until the corner is let go. A column is made wider or narrower by dragging the edge of its letter, or with Alt and the left and right arrows. The widths are saved in the file | Dragging is quick, and the window and the keys give the same for those who cannot drag |
| The fx button is coloured when the chosen cell has a function. Pressing it then opens the window on that function, with the fields filled in, so that it can be changed. This holds in Cells too. A formula that the window could not have made is not opened there, but the list of functions | One can see where a function is, and change it without writing it again |
| A picture added in Inks floats like a table: a click chooses it, a frame with a handle for moving appears, a corner makes it larger or smaller in the same shape, Delete or the cross removes it after a yes, and the arrow keys move it. In the DOCX it is also written as a picture paragraph of its own, named `AlbatrossImage`, for other programs, and `word/albatross-images.json` has the exact place and size. Pictures already in the text of older documents stay there, and cannot be moved. In old HTML documents pictures are still put in the text | The same way as for tables, and the file is still an ordinary DOCX |

Not yet: space above a title.

## Open questions

- Passwords and names have to be written with a keyboard. An on-screen keyboard is needed for touch and gamepad, above all on the login screen.
- Should the files of a profile be encrypted? A password alone does not protect them if the computer or the disk is taken. To be weighed: the whole disk (LUKS) or each profile.
- How is a profile removed, and what becomes of its files?
- The login screen has no way to shut the computer down yet.
- If a new version does not start, there is no way back yet but the terminal.
- The signature is made of what GitHub built. It says that the developer released that version, not that the content has been looked into. Somebody inside the GitHub account at that moment could get their own content signed.
- A password may be as short as four characters. That is little if the computer is reachable over a network, for example with SSH for testing.
- On a computer where the first profile was made on the login screen, who is the administrator? The first Debian user of a virtual machine already is, but a profile made by Albatross is not.
- GIFs can be received but not sent. A .gif file has to be made into an H.264 film first: the FFmpeg part of Qt Multimedia could do that on Linux, but Qt on the Mac does not have it.
- WhatsApp turns away programs that are too old. The library then has to be updated, and Albatross built again. How does that reach an installed computer?
- Gmail still uses an app password. Signing in to it with OAuth needs Google's review of the restricted scope `https://mail.google.com/`. Is that worth it, or should the app password stay?

- How should the web pages in Squid, Emails and Diggy work on Linux? The tabs on the Mac use Apple's web engine. Carrying an engine on Linux is heavy, and separate Firefox windows would not be tabs inside Squid.
- How much memory do the chats need? WhatsApp in particular may be heavy on a 2 GB computer.

- Which old computer will be used for testing?
- Is there a gamepad to test with?

## 2026-12-16: Settings and Diggy

| Decision | Reason |
|---|---|
| In Settings, About comes right after Profile | Who and what this is, before the choices |
| Under Diggy in Settings, below the drives, there is a pie of the disk: free, Albatross (the system and its settings, which is what is used and not counted elsewhere), Diggy (the folder `~/Albatross`) and Apps (what Flatpak keeps in `~/.local/share/flatpak` and `~/.var/app`, programs and what they need). Squid, Inks, Emails and On Deck are Albatross | One can see what takes room on an old, small disk. Measured in the background when Diggy is shown, files with several names counted once. Nothing leaves the computer |
| In the folder tree of Diggy each folder has a picture: closed, or open when it is opened in the tree or when one is in it or below it. The folder one is in is blue and bold, and lines show what lies in what | One sees where one is |
| The login screen has the aurora picture as background, the wordmark "albatross" in white and a line of text at the left, and a white card at the right with "Sign in" and a button for each profile, and last "New profile". The chosen profile is a little lighter. Up and down choose, Enter (or a click) opens the password field under the profile, Esc goes back, and up or down from the field goes to another profile. A new profile is made in the same card. No menu and no button in a header | The design the developer gave: a calm picture, and one card to act in. Everything works from the keyboard. The wordmark (`shell/images/wordmark.png`) is the developer's own picture, cut, made smaller and given a clear background |

## 2026-12-16: Debian's own packages as an app store

| Decision | Reason |
|---|---|
| Under Settings, App stores, **Debian packages** is a second store, off until turned on. Then **Apps** has a Debian tab beside Flathub (each shows only if it is on), and what is installed from either is under Installed | Debian's packages share the libraries the computer has, where Flathub brings runtimes of its own, which is heavy on a small disk. They are signed by Debian, whose servers are in the privacy list already |
| Installing, removing and updating the lists is done by `/usr/libexec/albatross/packages` (`distro/package/packages`), run through sudo like `update`. Only the owner may, with their password on standard input, checked by `profiles confirm`. `sudoers` names the three commands without arguments, and the package name comes on standard input | Installing a Debian package runs its scripts as administrator, so this is the largest right Albatross gives. The same pattern as updates: a small program that checks for itself, and no administrator password for the profiles |
| The program only installs an app that is in Debian's `main` (not contrib or non-free), whose candidate comes from a source that Debian's own `Release` files name as origin Debian (not backports), whose section is not libraries, languages, documentation, fonts and the like, that is not part of the computer already, and whose installation would not remove anything. It installs without recommended packages. It removes only what it installed itself, and the dependencies it brought along if nothing else uses them, nobody asked for them and removing them takes nothing else away | An app store should not be a way to change the system, take away Albatross itself, or pull in other sources. No other repository is ever added. Without recommended packages less room is used |
| A Debian app is **not shut in** like a Flathub app: it can reach every file of the profile that runs it, and it is there for every profile. This is said where it is turned on and every time one is installed | The apps are not made for a sandbox, and Debian has none to give. The principle "an app only reaches ~/Albatross" holds for Flathub, and the owner chooses to leave it by installing from Debian |
| Searching and the list of what is installed need no password and contact nothing: `apt-cache` reads the lists on the computer. **Update lists** and every installation connect to Debian's package servers (installation also updates the lists if they are more than 12 hours old) | Nothing is fetched that was not asked for |
| An installed Debian app with a window (a `.desktop` file) gets a round icon in the ring like a Flathub app, and is started by its own command. One without a window is listed under Installed only, as "no window to open" | Debian also holds programs for the command line, and Albatross shows only what can be opened. Which packages have windows is not known before they are installed, unless AppStream's data is on the computer (see below) |
| Debian's versions are older than Flathub's | Debian stable freezes its versions. That is the price of the light and signed alternative |

## 2026-12-16: Groups on the home screen, and icons for apps without one

| Decision | Reason |
|---|---|
| An icon held with the mouse or a finger comes loose after 0.25 s (it was 0.5 s), with the keyboard after 0.35 s (it was 0.6 s). From the first moment the icon shrinks a little, and when it is loose it jumps up | One could not tell when moving was possible, and had to hold too long. The little push in, then the jump, is the sign |
| An app put on another asks "Make a group?" with a name, a colour (10) and a picture (12), and OK shows the group. Leaving the question changes nothing. An app put on a group joins it. Two icons no longer change places | The developer's design. A group is kept in `Prefs.groups`, and takes the place of the app it was put on |
| A group holds at most 7 apps. Clicking it opens them in small icons, as large as the recent documents under Inks (60 px), with a last small icon to change the group: name, colour, picture, or **Ungroup**. A group with fewer than two apps left (one was removed from the computer) is not shown, and the app that is left is by itself | Small icons are what Albatross already uses for "more in here". Seven is what fits around an icon. The edit icon is there so that a group is not a trap |
| When the small icons of a group, Inks or On Deck open, every other icon that would be nearer than 112 px to a small icon (138 px below it, where its name is written) is pushed straight away from it, also those that the user has put somewhere. They go back when the small ones close | The small icons lay over the others, mostly when the ring was arranged. This is done by the position of each icon being computed from where the small ones are, so it follows the opening and closing |
| In Apps, an installed app that has no picture of its own has a **Change icon** button: a colour and a symbol, kept in `Prefs.appIcons` by `flatpak:id` or `debian:id`. **Default** takes it away. An app with a picture cannot be changed | The generic icon made apps look the same. The pictures that apps bring are the apps' own |
| The colours and symbols are ours: `shell/images/glyphs/*.svg`, simple shapes drawn for Albatross | Nothing to credit, and a few hundred bytes each |
| A Debian app made for the command line (`Terminal=true` in its `.desktop` file, or started through `x-terminal-emulator -e`) is opened in Albatross's own terminal, which runs the command and ends with it. Others are started by their own command, and a start that fails says so in Apps | A server such as mopidy was started with no window and nothing seemed to happen |

## 2026-12-16: On Deck as a table, and the new logos

| Decision | Reason |
|---|---|
| Each thing on deck has a name, where it comes from (a blue underlined link, such as "Note from …", in the table and in its window; it opens the file, mail, message or document), a due date, comments and a status. Notes made from text in Inks remember the document, so they have a link too | A thing to do is more than a line of text |
| The status is a lever from 0 to 100 per cent in steps of ten, with the arrows (Left and Right), the mouse or a finger. 0 is Not started, 100 is Complete, and between is In progress. The tick in the list makes it complete at once, and the tick again takes it back to 0 | The developer's design. Complete is one click, and the lever is for work in between. Before this a thing only had "done", which is 100 |
| Clicking a thing opens its window (name, source link, due date with Today, Tomorrow and No date, category, progress, comments), saved with **Save** and left with Cancel or Esc. Space still ticks the highlighted row, and Delete removes it. The window used to be opened by clicking only for notes; before this a click went to the source | Everything is worked on in one place, and the source is a link in it |
| Two tabs: **Active** and **Complete**, with the number of things in each. What reaches 100 moves to Complete. **Clear complete** is there on that tab | Finished things should not be in the way |
| The columns are Category, Name, Source, Due date and Status. A click on a heading sorts by it, a second click turns the order round, a third goes back to the newest first. A thing with nothing in the column (no due date) is last whichever way it goes. The choice is kept in `Prefs` | The developer's wish: sort by due date and the rest. Every heading can be reached with the keyboard and the arrows |
| **+ New** asks for a Task or a Category (at most 8). A category has a name, a colour and a picture (the same as for groups on the home screen) and is changed or deleted from its heading (a task keeps living without a category). A task is put in a category from a drop-down list in its window, and a new task made with a category's row highlighted goes in that category | One way to tell things apart |
| **Group by category**, a box that is ticked, shows the categories as headings with their things under them, and the things with no category last. Unticked, there is one list and each row has the icon of its category | The developer's design, kept in `Prefs` |
| The circle by the bird on the home screen has the short logo (the bird alone, dark on the frosted glass), and the login screen the wordmark (white). Both are the developer's pictures, cut and made smaller. The old `shell/images/logo.svg` is no longer used | The developer gave the two logos for these two places |


## 2026-12-16: Name and kind of file in Inks and Cells, and TXT

| Decision | Reason |
|---|---|
| The top bar of Inks and Cells shows the breadcrumb, then the name of the document in bold, then a pencil (as in On Deck). The name is no longer a box to type in. The pencil opens a window with the name and the kind of file, and **Save** applies both. A long breadcrumb shows the nearest folders, and "…" in front where there are more above them | The developer's design. A box that looked like the other fields invited changes by accident, and the kind of file had a place of its own that was easy to miss |
| What a change of kind would lose is written in the window, under the choice and before Save: formatting for CSV, and pictures, tables and all formatting for TXT. The old file is moved to the trash, as before | One should know before, not after. Nothing is deleted for good except what the new kind cannot hold |
| Inks keeps a document as **DOCX** (the default) or **TXT**. A TXT file is plain text in UTF-8 (a file that is not UTF-8 is read as Latin-1), with no formatting, tables, pictures or table of content, and the buttons for them are not shown. Any `.txt` file in the document area opens in Inks. Old HTML documents can be changed to DOCX or TXT but not back | Many want a file that every program reads. A TXT file cannot hold more, so the interface does not offer more |
| A document that is renamed or changes kind is followed by On Deck (`Deck.moved`) | A thing on deck that points to a file should survive the file being renamed |

## 2026-12-16: Pictures for Debian apps in the search, and the bird as a window

| Decision | Reason |
|---|---|
| The package `appstream` is installed with Albatross (a dependency of the package, and in the ISO). It makes `apt` fetch AppStream's data with its lists. The program for Debian packages reads it with `gzip` and `awk`, and gives each search result the picture of the package (128 pixels, otherwise 64) if there is one. Many packages have none, and those show the usual picture. **Change icon** stays for installed apps without a picture of their own | The developer asked for pictures in the search. Reading the files ourselves needs no new program and no daemon. The data is about 20 MB of lists and icons on the disk, which is measured when it is used |
| The bird in the circle of the home screen is a window: where the bird is, the background picture shows through, sharp (the `mask` of `Frost`, with the short logo as the mask), and the circle round it is the frosted glass as before. No graphics effects are used | The developer's wish: the white of the logo is transparent, and the bird is seen through the picture. Done by painting once when the picture changes, as the frost is |

## 2026-12-16: Albatross signs in with its own registered apps

| Decision | Reason |
|---|---|
| Albatross has its own registered app with Microsoft (one, for Outlook and OneDrive), Google (Drive) and Dropbox. The user only presses **Sign in** and then signs in on the company's own page | The family and the public cannot be asked to open Azure, which wants a payment card, or Google Cloud Console. Signing in must be one press |
| The apps' IDs are in `shell/registered-apps.json`, compiled into the program. An ID of a public client is not a secret, and Google's "secret" for a desktop app is not one either. **GitHub still refuses Google's in the code**: the developer has it in `shell/registered-apps.local.json`, which git does not take, and the build in GitHub takes it from the repository's secrets `GOOGLE_CLIENT_ID` and `GOOGLE_CLIENT_SECRET` | Nothing has to be fetched or configured on the computer, and no new dependency. An empty ID means that no app is registered yet |
| While no ID is filled in, the view asks for the user's own app as before (`docs/accounts.md`) | The developer can use it before the registrations are done |
| **Use my own app** under the button lets a user type the ID of an app of their own. The own ID always goes before the built-in one, and a computer that has signed in with one keeps asking for it | A company can stop or limit Albatross's app, and a work account may need a registration of its own |
| The account file remembers which ID the sign-in used, and that it was Albatross's own. A refresh token only works with the ID it was given to, so a later release with another ID does not sign anybody out. The built-in ID is not offered as the user's own, and is not kept after signing out | The ID can be changed in a new release without the user noticing |
| Gmail keeps the app password for now | Signing in to Gmail with OAuth needs Google's review of the scope `https://mail.google.com/`, which is not decided. See the open questions |
| No new network connection | The same companies' servers as in `docs/privacy.md` |

## 2026-12-16: Pages and numbered titles in Inks, a picture for each profile, and a background of one's own

| Decision | Reason |
|---|---|
| In Inks a DOCX (and an old HTML document) is shown in pages: A4 sheets, 794 pixels wide as 21 cm is at 96 dpi, with a margin of 2 cm as the file has, and a small space between them. TXT stays one long sheet | Where a page ends is clear. The size of the text is the size of the DOCX, so a page here holds what it holds in Word |
| The layout itself keeps a line from crossing the end of a page (`QTextDocument::setPageSize` with a height, and the margins of the text as the margins of the page). The space between the sheets is drawn over the margins, where there is no text | No line is cut. Nothing is inserted in the document, so nothing changes in the file |
| In a window narrower than a page the page is narrower, and the margins with it | The page counted here is then only near what Word would count. At full width it should be the same, which has not been measured against Word |
| The number of the page is at the bottom right of every sheet and cannot be changed. The DOCX file has a footer with the number of the page in the same place (a `PAGE` field), which other programs show | The same wherever the document is opened, and nothing for the user to design |
| The table of content has its name as a small label with a line below, and the titles under it, each with the page that it is on at the right. The status line below says the number of pages after the words and characters | The name must not look like a title, and a title says where it is |
| A box **Numbering** at the end of the list of styles numbers the titles 1, 1.1, 1.1.1 and so on, in the table of content and in the margin beside each title. The numbers are not text in the document | Titles that move or change level are renumbered at once, and the text stays as written |
| DOCX keeps the numbering as Word does: a list for the titles in `numbering.xml` that the styles Heading 1 to 4 point at. A file from Word with numbered titles in its styles is read as numbered. A title is then never a list item in the editor | Word numbers the same way, and the file is the same wherever it is opened. Old HTML documents cannot keep it, so they do not have the box |
| The settings of the profile have **Change password**, which opens a window with the three fields, and **Change picture** | The page is shorter, and a password is typed when it is wanted |
| A profile has a picture: a colour and a picture from the choice that groups have (IconChooser), or a file, which is made a round PNG of 160 pixels, the middle of it. It is shown at login and in Settings. Without one it is the first letter of the name | The login screen is the one place where profiles are seen. A small, round picture is light to keep and to show |
| On a computer with the system's users the pictures are in `/var/lib/albatross/avatars`, written by the program that runs as administrator (`profiles avatar`) for the one who ran sudo, and read by the login screen, which is nobody. Only PNG of at most 256 KB, and a picture and a colour that are checked, are accepted | The login screen cannot read a profile's own folder. Nobody can set the picture of somebody else |
| A picture of one's own as the background is chosen from Diggy under Settings, Appearance. It is copied to `~/.config/albatross/wallpaper.jpg`, at most 1920×1080, and **My picture** is then a choice beside the others. If the file is gone the background is Aurora again | It works when the original is moved, and a photograph of many megapixels does not fill the memory of an old computer. Each profile has its own, as it has its own settings |

## 2026-12-17: Simple words, and Diggy's buttons

| Decision | Reason |
|---|---|
| The interface always uses simple, non-technical language (a rule in `CLAUDE.md`). "Delete" is **Remove**, "Restore" is **Put back**, "Delete forever" is **Remove forever**, "Empty trash" is **Empty**, and "Hard drive" is **Computer**, in Diggy, On Deck, Inks and the messages | The developer's family and the public should not have to know what the words mean |
| A button that takes something away is reddish (`danger` in `BarButton`): Remove, Remove forever, Empty, and the same for a table or a picture in Inks and for a file on a cloud drive | It is not pressed by mistake, and it is the same everywhere |
| The **Select** button in Diggy is gone. With Ctrl held, a click marks more files, which can then be moved or removed together. Esc leaves nothing marked | The button was not understood, and a mouse user knows Ctrl and a click. A touch or gamepad user cannot mark several files for now |
| **+ On Deck** is **On Deck**, with the icon of On Deck, in Diggy, on cloud drives, in mail, in chats and in the picture viewer | The button looks like the app that it sends things to |


## 2026-12-17: A film at login

| Decision | Reason |
|---|---|
| The login screen opens with a film of an albatross flying, `shell/images/intro.mp4`: 9 seconds, 1280×720, 24 pictures a second, H.264 at about 2.5 Mbit/s and **no sound track**. It is played once over the aurora picture, goes dark during its last second, and the picture fades in under it. The card is there all the time, and the writing at the left comes as the film gives way | The developer's film, cut to its first 9 seconds. Without sound, the login screen needs no sound system. Nobody has to wait for it, since a profile can be chosen and a password written at once |
| The film is built into the program, and played by `VideoClip.qml` (Qt Multimedia, as GIFs are), which is only loaded by the login screen. When the film is over it is unloaded | 2.8 MB is small enough to build in, and it then works the same in `./run.sh` and installed. The login screen is a program of its own that ends at login, so nothing of the film is left in the running system. Not measured on Linux or on an old computer |
| If the film cannot be played, or its first picture has not come after 4 seconds, it is left out, and the picture is shown at once | Logging in must never wait for, or be stopped by, a film |

## 2026-12-17: The three apps used last stay open

| Decision | Reason |
|---|---|
| Albatross keeps the **three** apps that were used last open, so that one can go from one to another, for example from the browser to the terminal. The windows of other programs (Firefox, apps from Flathub or Debian) count as apps together with Albatross's own. When a fourth is opened, the one left alone the longest is closed, in the same way as when its albatross is held: Diggy writes an open document first, a terminal ends. The user is not asked. Changed 2026-12-25: it then sleeps in the list of open apps (see there) | The developer's choice. Closing is always the same, and the user need not think about it. Inks and Cells save by themselves, and other programs are the user's own to save |
| **Only the number of apps is limited**, not what they use. Firefox takes the memory it needs, with as many tabs as the computer can hold. There is no check of free memory. Since 2026-12-25 earlyoom ends a program when the memory is nearly gone (see there) | The developer's choice: a computer that can hold more should be allowed to |
| The albatross still closes the app on screen when it is held. Going away without closing is done with the button beside it (**switch between apps**), which is in every app, and in the strip over other programs. It shows a row of cards: **Home**, then each open app with its icon and name and a small picture of how it was left, the one used last first. The keyboard is on the one used before this one | The list must be understood at a glance: the same as in Windows and on a tablet. A card is chosen with the keyboard, the mouse, a touch or the gamepad, and Esc, **Close** or a touch beside the cards leaves it |
| A window of another program has no picture on its card: only its icon and title. Albatross's own apps have a picture of 320 pixels wide, taken when the list is asked for (a few hundred kilobytes for all) and thrown away when the app is closed | Wayland does not let a program see another's window. It needs a protocol for screen capture, which costs more memory and has not been added |
| Diggy, Inks and Cells are one app in the list, since Inks and Cells live in Diggy (changed 2026-12-25: each document is an app of its own, see there). A terminal that is to run something else than the one that is open starts again, so there is one terminal. Opening an app that is open already goes to it, and its state is as it was | One program and one view of each keeps the memory small, and nothing is lost by opening it again |
| An app that is not on screen does not take the keys, and a document is saved by Ctrl+S only in the one on screen | Several apps in one window must not answer to each other's keys |
| Other programs' windows are asked to close through the window manager (`close`) and brought forward with `activate`, which the protocol of the taskbars has. A window that does not close (Firefox may ask) is asked once | It is the way a taskbar does it, and needs no new program |
| Closing the list while a window of another program was in front brings that window back | The list is a visit, and Esc must put things as they were |

Memory, **estimated and not measured**: Firefox takes about 400–600 MB with a simple page and more than 1 GB with a heavy one; an app from Flathub 150–250 MB, much of it shared; one of Albatross's own views 20–60 MB. With the browser, the terminal and Diggy open, a computer with 2 GB should be at about 1 GB. A heavy page, an app from Flathub and Inks may reach 1.5–1.7 GB and be at the limit. The number of tabs is not limited, so the browser alone can use it all. The idle goal (under 500 MB with no program open) is not changed, since nothing is kept then. Hidden views are not drawn but keep their memory, and the memory that an own view gave back when it closed may stay with the process. Both are to be measured. **The goal "three apps open" is in `docs/goals.md`.**

Not tried on Linux: `activate` and `close` of other windows through labwc (only compiled against the protocol's header on the Mac), the strip's button, and how the labwc window in front is chosen when a window closes. Not done: a key to open the list (labwc takes Alt+Tab), a mark on the home screen for the apps that are open, a link to the list from the home screen, and a low `oom_score_adj` for Albatross, so that Linux ends a browser before the interface (done in another way 2026-12-25: earlyoom).

## 2026-12-17: Emails, and sharper pictures

| Decision | Reason |
|---|---|
| The mail app is called **Emails**, no longer Robin Email. What was saved under the old name (groups, the chosen picture and where an icon was moved to) is moved to the new one when Albatross starts | The developer's choice: a plain name that says what it is. Nobody should lose their groups or places |
| The icon of Emails is a large envelope with a postmark that has a flying bird in it, and the icon of Diggy a folder with papers sticking up and the shape of a mole on it (before: an albatross with an envelope, and a mole looking over a folder) | The developer's choice (2026-12-19): simpler, and seen at once to be mail and files |
| The home screen is drawn on 1280×720 and stretched to the window. What is on it is now made as fine as it is shown: the icons (`Pixels.stage`, in steps of a half), the circle round the bird, the frosted glass (`Frost` makes its picture as fine as the screen, including the bird, through which the background is seen) and the drawn backgrounds | They were drawn at 1280×720 and then enlarged two times or more on a large screen, which made them soft |
| **Not done:** the photograph of the aurora is 1360×768 pixels and is blurred on a large screen. It needs a larger picture, 1920×1080 or more. A 2560×1440 picture takes about 15 MB when it is open, against 4 MB for this one, so the size must be weighed against the memory goal | A small picture cannot be made sharp |

## 2026-12-17: Profiles in Settings, soft opening, and icons on On Deck

| Decision | Reason |
|---|---|
| The login screen no longer has a button for a new profile. The first profile is still made there, when there is nobody. The others are added by the **owner** (the first profile) in **Settings, Profile**, in a block under the owner's own: the profiles on this computer, how many of 5, and a form with a name, the password twice and the owner's own password | The developer's choice: the login screen is for logging in, and who may add is the owner's business. The owner's password is still needed, as before |
| **At most 5 profiles.** It is checked in `Profiles::create` and in the program that runs as administrator (`shell/system/profiles.cpp`), and the form says so when there is no room | The developer's choice, to keep down what the profiles take on a small disk. Each has a home folder |
| `sudoers` lets the group `albatross` run `profiles create`, not only the login screen. The program lets only the owner through, with the owner's password, so a profile that does not know it can make nothing | The block in Settings is run by a profile that is logged in. The check that matters is in the program, as with updates and packages |
| The login screen shows the background at once. The film comes over it when its first picture is ready, in a short fade, and the writing at the left is there before that. A profile opens its password room softly (it grows, the others move with it, the field fades in), and logging in goes dark softly before Albatross starts | The picture used to be hidden by a light curtain until the film began, and the writing was hidden as well. Short movements (about a quarter of a second) feel calmer than a jump |
| Apps and windows come softly: a fade of 150 ms and a growing from 98.5 per cent to full size of 190 ms (`Appearing.qml`, in each app's loader), and the same for every window of `Sheet`, the list of apps and the dialog in Diggy. Nothing waits for it, and keys and clicks go through at once. It runs only when a window is shown | The developer wanted softer, but not slower. Opacity and a small scale are cheap, and nothing else is drawn again. Not measured on an old computer |
| The small icons of On Deck on the home screen tell things apart: a mail or chat has the icon of its service (Gmail, Outlook, WhatsApp and so on), a picture is shown as itself, a folder, a document, a spreadsheet, a piece of music and a film each have their own icon, and a note has an amber circle with a book. The button for all of On Deck is dark with the word "All" | They had the same icon for each kind, so the one wanted was hard to find among the others, and the button for all had the icon of the notes |

## 2026-12-18: Search on the home screen

| Decision | Reason |
|---|---|
| A small search box lies at the top of the home screen. A click, a touch or **Space** opens it; arrow up from the top icons reaches it too. It shows **at most five** results, and choosing one goes straight there | The developer's wish: find a thing without knowing where it lies. Few results are quick to read |
| It looks in the names of the apps (with Settings and Wi-Fi), in the names of the topics of Settings, and in the names of files and folders in Diggy on the computer. A name that starts with what is typed comes first. It does not look inside files or on cloud drives | Names are quick to search on an old computer, nothing has to be indexed or kept in memory, and nothing is sent over the network |
| **Space no longer opens the highlighted icon**, Enter does | Space is what opens the search |
| Icons that are moved are kept clear of the box | An icon under it could not be reached |
| A file, or **New**, chosen while another document is open in Inks or Cells takes its place; the open one is written first. Only choosing the app goes back to the open one | Before, the old document stayed on the screen |

**Not done:** typing needs a keyboard. With only touch or a gamepad the box can be opened, but nothing can be written until there is an on-screen keyboard. The gamepad is not yet connected at all (it is since 2026-12-23: see "Game controllers").

## 2026-12-18: What a profile may do

| Decision | Reason |
|---|---|
| Three levels. **Owner** can do everything. **User** can do everything but handle other profiles and open the terminal. **Restricted user** has only the apps that come with Albatross: no app stores, no apps fetched from them, no updates and no terminal. New profiles are users | The developer's choice |
| They follow Debian's own users and groups: an owner is a member of `sudo`, a restricted one of `albatross-restricted`, and a user is in neither. Profiles are made with `adduser` and removed with `deluser` | The developer's choice: the standard way in Debian, so that other tools see the same thing |
| This replaces "the one with the lowest number is the owner" and "only the owner" installs and updates. Profiles made before are moved: if nobody is in `sudo`, the first one is added when the new version is installed | Nobody should lose their rights in an update |
| An owner is now an administrator of the whole computer: with their password `sudo` does anything in the terminal | That is what `sudo` means in Debian |
| An owner changes and removes **other** profiles, never their own, with their password | So that there is always an owner left |
| Removing a profile removes its home folder. It is asked twice, and says that nothing can be put back | A profile left behind would still be on the disk |
| Adding a profile has a window of its own, opened by a button | The developer's choice: the page is calmer |

**What is not a lock:** which apps are shown is decided by Albatross. A user or restricted user is not in `sudo`, so they cannot change the system, but with their password they can log in at a text console (Ctrl+Alt+F2), and a user can fetch another terminal program from an app store. The rights in the program that runs as administrator are checked there. Flathub installs into one's own folder, so keeping a restricted profile from it is done only by not showing it.

## 2026-12-18: Search on the internet

| Decision | Reason |
|---|---|
| Below what is on the computer, the search box shows at most five searches that **DuckDuckGo suggests**. Choosing one opens it in the browser. On from the start, off under **Settings, Search** | The developer's wish |
| Suggestions, not the pages found: DuckDuckGo answers a program that asks for its result pages with a test for robots. Albatross does not try to get round it | The suggestion service is the one browsers use for their search boxes |
| Asked only when two letters or more are typed and one has stopped for 0.4 seconds, without cookies | Less is sent, and less is asked |

What is typed in the box is then sent to DuckDuckGo, also the name of one's own file. It is listed in `docs/privacy.md`.

## 2026-12-18: Google in the search, the Profile page and the film

| Decision | Reason |
|---|---|
| Under **Settings, Search** one can choose **DuckDuckGo** or **Google** for the suggestions, and a chosen one opens in the browser with the same. DuckDuckGo from the start. The page says that Google can collect data | The developer's wish. Nothing goes to Google unless it is chosen |
| The **Log out** button is gone from **Settings, Profile**. One logs out with the power button on the home screen | The developer's choice: one place is enough |
| The Profile page has two blocks, **Your profile** (since 2026-12-22 **Signed in as <name>**, see below) and **Profiles on this computer**, each on a card with a picture and a heading (`SettingsBlock.qml`) | As the system card in Moleant Discover: what is one's own and what is about everybody is told apart |
| The picture of the one who is logged in stands for **Profile** in the list to the left | One sees at once whose settings these are |
| Without a graphics card the film at login is not loaded, and the background is there at once. Where it is played, the white behind it comes only with its first picture | Qt's software drawing, used in virtual machines, shows no video: the screen was white for as long as the film lasted |

**Not done:** for the same reason a GIF in Squid is probably not seen without a graphics card. This has not been tried.

## 2026-12-18: Blocks in Settings, and which way the wheel scrolls

| Decision | Reason |
|---|---|
| Every page of Settings is made of the same blocks as Profile: a card with a picture and a heading for each thing | The developer liked the Profile page. It looks the same everywhere, and what belongs together is seen |
| The arrows move among the choices on every page: Down and Right forward, Up back, and Left to the topics | Before, only some choices could be reached without Tab |
| **Settings, Controls, Mouse** has **Scroll the other way**. Off from the start, which is Debian's way | The wheel moved the page the wrong way for the developer |
| It is set in the window manager (libinput's natural scrolling), so it goes for every program, also Firefox, and for a touchpad. `distro/package/session` copies `rc.xml` to `~/.config/albatross/labwc` at each login, and Albatross writes the choice there and asks labwc to read it again (`src/scrolling.cpp`) | Turning it in Albatross only would leave the browser as it was. The system's `rc.xml` is for all, and each profile has its own choice |
| The login screen is not turned, and neither is a run that does not go through `session` (the Mac, `labwc -s` in `distro/vm`) | There is no copy to write in |

**Not tried on Linux:** that labwc turns the wheel after `--reconfigure`, with a mouse, a touchpad and in a virtual machine.

## 2026-12-18: Space is only the search

| Decision | Reason |
|---|---|
| On the home screen **Space** opens the search, wherever the highlight is: an icon, a group that is open, an icon being moved, or Settings, the network, the battery and power by the bird. **Enter** presses them. An icon being moved goes back to where it was | The developer's choice: one key, one thing |

## 2026-12-18: The corner of the home screen

| Decision | Reason |
|---|---|
| The frosted circle with the bird in the lower left corner is now a **black half circle** standing on the lower edge, with **albatross** written out in white at the bottom, and the name of what is highlighted and the date in white above it. Settings, the network, the battery and power lie in an arc over it | The developer was not pleased with the large circle. The whole arc has room, and white on black is easy to read on every background |
| The black half circle stands in the **middle** of the lower edge. The ring of icons is higher up and flatter, to make room, and the keyboard on the screen lies over the half circle | The developer's choice (2026-12-19): symmetrical, with the search box at the top. The arrows go the same ways as before |


## 2026-12-18: Open and Save for programs from Flathub

| Decision | Reason |
|---|---|
| When a program from Flathub asks to open or save a file, the window is Albatross's (`shell/PortalDialog.qml`), not GTK's. It is done as a backend of `xdg-desktop-portal` for the one interface `org.freedesktop.impl.portal.FileChooser`: the shell takes the name `org.freedesktop.impl.portal.desktop.albatross` on the session bus (`shell/src/filechooser.cpp`, Qt D-Bus), and `albatross-portals.conf` says that Albatross answers it and GTK's backend answers the rest (printing and so on) | The developer saw GTK's own window in draw.io, which does not look like Albatross and cannot be used with touch or a gamepad. The portal was already running, with GTK's backend (about 43 MB of memory) |
| The window shows only the document area, `~/Albatross`, even if the program asks for another folder, and hands out nothing outside it | It is all the program may see (`flatpak override`), and the only other way to a file is this window. The portal passes on what is chosen |
| The window is part of the shell, on its main surface. When the program's window is in front, Albatross is brought to the front for it, and the program's window is brought back when the window is answered or closed. Several requests are shown one by one. Esc says no | It uses what exists (the switching between windows) and is tested on the Mac. A window over the program's own, seen through, would need the layer shell and more testing in the virtual machine, and can come later |
| Open: a list of the folder with a type filter (if the program gives some, also by file kind), one file or several (✓), or a folder. Save: a name, with a warning and a button **Write over it** (reddish) if the file is there already. Plain words as in the rest of the interface | The same rules as for the rest of the interface. A program that is asked to save over something must not do it by mistake |
| `xdg-desktop-portal` and `xdg-desktop-portal-gtk` are named in the package and in the ISO lists, and Qt D-Bus (`Qt6::DBus`) is a new library for the shell | The portal was installed by Flatpak's dependencies only. GTK's backend stays for the other portals until it has been tried to remove it, which would give back its memory |
| Not done yet: programs from Debian that are not shut in (GTK ones can be sent to the portal with `GTK_USE_PORTAL=1`, which depends on each program), a new folder in the window, and the other portals (links, appearance, printing) | Step by step |

## 2026-12-18: A code from the phone at sign-in

| Decision | Reason |
|---|---|
| Those who want it give a six-digit code from an authenticator app after their password (TOTP, RFC 6238, with `libpam-google-authenticator`). It is off until it is turned on under **Settings, Profile**, and installing or updating changes nothing for anybody | The developer's choice over Duo: an open standard, no account or key anywhere, no connection, and it works with Google Authenticator and Microsoft Authenticator among others |
| Turning it on is a guide inside Albatross: the password, a QR picture for the phone's camera (made by `shell/src/qrcode.h`, so there is no new library), the first code, and five codes to write down that each work once | Anything that needs setting up is set up and explained in Albatross (the developer's choice) |
| Taking it away asks for the password and a code | The developer's choice |
| The secret lies in `/var/lib/albatross/totp/<user>`, which only root can read, and only the program that runs as administrator writes there (`profiles code-start`, `code-on`, `code-off`) | So that a program running as the user can neither read it nor remove it |
| PAM asks for it at the login screen and on the text consoles, not at `sudo`. The package adds the line to `/etc/pam.d/login`, which Debian 13's `greetd` file takes in whole; it goes into `greetd` itself only where that is not so | Signing in is what it protects. Should the module be missing, the password alone lets everybody in rather than nobody |
| Not covered: SSH, if somebody installs it, and somebody who takes the disk or is an administrator | Albatross installs no SSH server. The files are not encrypted |
| Signing in is two steps: the password, which gets a green mark when it is right, and then the code in a field with an arrow of its own | The developer's choice (2026-12-18): one field at a time is clearer. PAM asks for the code only after a right password, so the mark tells nothing to somebody without it |
| Spaces in a code are taken away before PAM gets it | Authenticator apps and Albatross's own reserve codes show them in groups, and `libpam-google-authenticator` takes only digits |
| Both clocks have to be right, within about half a minute | On an old computer without a network the clock can be wrong; then the codes on paper are the way in |

## 2026-12-18: A keyboard on the screen, and the language of the keyboard

| Decision | Reason |
|---|---|
| **Settings, Controls, Keyboards** turns on a keyboard on the screen (off from the start). While searching, a button for it stands straight above the black half circle and the other buttons move aside | The developer's design. Searching is where it starts; other places to write come later |
| The keyboard is Albatross's own, in QML: letters, numbers, Shift, Enter, Space, erase and close. It is also walked with arrows and Enter | No new program, and reachable with touch, mouse, keyboard and gamepad |
| The language chosen there goes for every keyboard and program: it is written to the profile's `labwc/environment` as `XKB_DEFAULT_LAYOUT`, and labwc reads it again | One choice, as people expect |
| The login screen keeps the keyboard that the computer was set up with | It belongs to nobody. A password with letters such as å is typed as on the computer's own keyboard there |
| The setting for how long to hold to close is gone; it is always 0.8 seconds | The developer's choice |

## 2026-12-19: Diggy on cards, a preview, and Open with

| Decision | Reason |
|---|---|
| Diggy lies on cards, as the blocks in Settings (`shell/Pane.qml`): the folders, the files and, to the right, **Preview**. Cloud drives have the first two. Only Preview and the trash have a heading; **Computer** (or the name of the drive) is the top of the folders | The developer's choice (2026-12-19): the same look as Settings, and no words that say what one already sees |
| **Rename** is a pencil after the name on the Preview card, and **Move…** and **Remove** are at the bottom of it. Above the list are only **Open**, **Open with…**, **On Deck** and **+ Create**. Right from the list goes to them | The developer's choice (2026-12-19): what is done with a file is where the file is shown, and fewer buttons above the list |
| The pictures of apps from Flathub and Debian are made round (`shell/src/roundicons.cpp`): one that fills the circle is cut to it, and one of another shape is made smaller and put on a light grey disc | A square picture stuck out of the circle it was shown in. Done once, so that it goes everywhere the picture is shown |
| The preview shows a picture, and of every file its name, kind, size and dates (`shell/FilePreview.qml`). Only the start of a file is read, and only of pictures; a picture is drawn at most 640 pixels large and not kept in memory afterwards. In the trash it shows what is chosen there | One sees what a file is before opening it, without the memory that a large photograph would take in full size. Not measured |
| The preview is there also in a narrow window, where the list gets less room | Rename, Move and Remove are on it |
| A file that Inks and Cells cannot open, pictures too, has **Open with…**. It lists the browser and the apps installed from Flathub or Debian that have a window. The choice is kept in `settings.ini` for the ending, such as `.drawio`, and the next such file has **Open** | The developer's choice. A restricted profile gets only the browser, as it has no installed apps |
| An app from Flathub gets the file as an argument of `flatpak run`; it already reaches `~/Albatross`. An app from Debian gets it where its `.desktop` file has `%f` or `%U`. Only the user's own files are handed over | No new program, and the limits on apps stay as they are |
| Files on cloud drives have no preview and no **Open with…** | They would have to be fetched first. **Copy to this computer** gives both |

Not tried on Linux: opening a file in a real app. Pictures that Qt cannot read, such as HEIC and, without `qt6-image-formats-plugins`, WebP, are shown with their details only.

## 2026-12-19: Steam

| Decision | Reason |
|---|---|
| Under Settings, App stores, **Steam** is a switch of its own, off from the start. Turning it on opens a window that says how large it is and what it means, and nothing is downloaded before **OK** | The developer's idea. Steam is large and closed, and goes against the principles if it comes unasked |
| Steam comes from Flathub (`com.valvesoftware.Steam`), not Debian's `steam-installer` | Debian's is in `contrib`, which the Debian store does not allow, and needs 32-bit packages added to the whole system. Flathub brings them in a runtime of its own, and Steam is shut in as other apps from there. The package is not made by Valve |
| The switch shows only on x86 | Steam is not made for ARM, so it cannot be tried in the virtual machine on the Mac |
| The sizes in the window (about 1 GB to download, 3 GB of room) are written in, not asked of Flathub | Asking would contact Flathub before the user has said yes, and Flathub only knows the first part: Steam fetches the rest itself. **Estimated, not measured.** Flathub says the package and its runtime are about 320 MB to download and 780 MB on the disk, before 32-bit libraries, drivers and Steam's own program |
| Turning it off removes Steam and keeps the downloaded games | Games are large to fetch again, and nothing the user has is deleted without being asked. But the room they take is not freed |

Not tried with the real Steam, which needs an x86 computer. To try there: that it is added and starts with the limits on apps; that the sizes hold; a controller in Big Picture; that the albatross strip can be reached over a game that fills the screen; that closing really ends Steam, which tends to go on in the background when its window is closed; a Windows game through Proton; and memory use.


## 2026-12-19: Seeing that something is happening

| Decision | Why |
|---|---|
| An app that is being added has a faint icon in the ring at once, with an empty circle that fills. By the bird it says "Adding X · 45%" | The developer's idea. Steam started, but nothing told that something was going on. The words by the bird are read with touch, keyboard and gamepad too, not only with the mouse |
| A circle that fills means that it is known how far it has come; a part of one that goes round, that it is not. An app that is started has the latter until a window shows | A number that is made up is worse than none. What Steam fetches when first started is not told to anybody |
| A short notice says when something is ready. It never takes the highlight. What went wrong has a red circle until it is tried again or removed | Only one thing is highlighted at a time |
| Updating Albatross is a bar under Settings, About, and a circle around the Settings button | It concerns the whole computer, and is not one app's |
| Log out, Restart and Shut down ask first while something is added, removed or updated | It would be cut off |
| Albatross draws the notices itself, without a notification service | Nothing more to run |
| How far Flathub has come is told by a small program of Albatross's own with Flatpak's library (`albatross-flatpak`). If it cannot begin, the `flatpak` program does the work, without a number | `flatpak` does not write it in a way that can be read. The library is on the computer with Flatpak already; only building needs `libflatpak-dev` |
| Debian's apps and updates take the number from apt (`APT::Status-Fd`), passed on by the scripts | It is what apt has for this |

## 2026-12-20: Less disk, and optimised builds

| Decision | Why |
|---|---|
| Built as `Release` unless something else is asked for | Without a type nothing was optimised, which costs an old computer speed and the disk room |
| dpkg leaves out manual pages, documentation and translations. Licences and English stay. `man` in the terminal therefore has no pages for what is installed afterwards | Albatross is in English, and no program may need its documentation to work |
| apt keeps no package it has installed, and keeps its lists packed | The first only grew. The second makes the lists a few times smaller, at the price of unpacking them when the Debian store searches. Measured on the test computer from the USB stick, 2026-12-29 (later.md 18): packed **71 MB**, unpacked **169 MB**; `apt-cache search editor` 0.60 s packed and 0.59 s unpacked, the second time each. No slower to speak of, and 98 MB saved, which from the stick is memory |
| The files are in `distro/config/includes.chroot_before_packages`, which the package installs too | The ISO has to have them before anything is unpacked. On a computer where Albatross is added, they count only for what is installed after |

## 2026-12-20: A look from Nordic nature

| Decision | Why |
|---|---|
| Albatross has a look of its own, in `design/brand/`: a new logo (a circle cut by a wave, ending in a wing tip, with "albatross" in Poppins) and six colours: Nordic Pine, Aurora Green, Granite Blue, Winter Night, Snow Light and Spruce Forest | The developer's sketches and colours. They come from Nordic nature, and one look ties the logo, the interface and the icons together |
| The greys, Poppins and the reddish colour for taking away stay | They work, and the developer wants to keep them |
| What is chosen is Spruce Forest, and the ring around what the keyboard or gamepad is on is Aurora Green. The six colours are named in `shell/Theme.qml` | The ring is the one thing that must stand out, and Aurora Green is the brightest colour that is still easy to see on light grey (4.5 to 1) |
| The logo files, also those in `shell/images`, are drawn by `design/brand/make.py`, with the letters as shapes | They can be made again, and look the same without the font |
| The logo says "albatross", without "linux" | The developer's choice |
| The albatross button has the new mark in Nordic Pine on a Winter Night disc, and its circle closes in Aurora Green. The login screen has the whole logo, and the foot of the circle on the home screen "albatross" alone. `short_logo.png` and `wordmark.png` are gone | One logo everywhere |
| The icons drawn for Albatross have one colour behind and one in front, with at most one small part in a third, and no faces except Squid's squid and Diggy's mole. Apps are round, topics in Settings square | The developer asked for icons that follow the look and stay simple. The yellow details, the faces and the postmark on Emails were taken away |
| The ring around an open app is Nordic Pine with a Winter Night edge | Warm, so that it is not taken for the green ring around what is highlighted |
| The ten colours for groups, categories and profile pictures are from Nordic nature. What was chosen before is kept | They fit the rest, and nobody loses a choice |
| Flat colours only in the interface. The wood and stone surfaces of the sketch are for printed and large pictures | A flat colour costs nothing to draw on an old computer |

## 2026-12-20: A keyboard on the screen at sign-in

| Decision | Reason |
|---|---|
| While a password or a code is asked for on the login screen, a button for the keyboard on the screen is in the lower left corner. Left from the start of the field goes to it | The developer's choice. Without it, a computer with only a touch screen or a gamepad cannot be signed in to |
| It is there whatever **Settings, Controls** says | Nobody has signed in, so no profile's settings are known |
| It has the computer's keyboard layout | As the rest of the login screen |
| The window where the first profile is made has no such button | Not asked for. It is met once, when the computer is set up |

## 2026-12-20: A simpler Firefox, and Esc over other programs

| Decision | Why |
|---|---|
| Firefox stays as it is, Debian's Firefox ESR, and is made simpler only through `policies.json`: Back, Reload, Home, the address bar, the tabs and the favourites, Firefox's touch size, a shorter menu, and no tips, suggestions or AI from Mozilla | The developer's wish. The policies are Firefox's supported way, and stay with every update. Nothing in the program, its sandbox or its updates is changed |
| Back stays, though not asked for | It is the button used most |
| The toolbar is set anew at each start of Firefox (`"Status": "user"`): Back, Forward, Reload, Home, zoom (−, the size, +), the address bar and Downloads; the tabs with +; the favourites always; the menu. The buttons taken away are marked as seen, and the layout has the version of Debian's Firefox ESR 153 (24) | Set only as what Firefox starts with, it was not used in the virtual machine: Forward, Firefox View and the list of tabs stayed. The developer then chose the buttons, with zoom for the pages |
| Firefox's touch size was not enough: it makes a button 2 pixels larger (padding 9 instead of 8) and keeps the icons at 16 | Measured in Firefox 153's own style sheets after the developer saw no difference |
| A short `userChrome.css` (`shell/firefox/userChrome.css`) gives icons of 24 pixels, higher tabs and favourites, and hides Firefox View, the list of tabs, the extensions button, the account and the buttons that close or shrink the window. It uses only Firefox's size variables and the ids of its buttons. The menu is left as it is | The developer's wish: larger buttons and no more than is needed. Esc held, or the strip, closes the window. At worst a new ESR makes Firefox look as it does without the file |
| Albatross writes it into the `chrome` folder of each Firefox profile (`src/firefoxlook.cpp`) when it starts and when a Firefox window appears, in `~/.mozilla/firefox` and in `~/.config/mozilla/firefox`, where Firefox puts new profiles when the first does not exist. One that somebody wrote themselves, without its first line, is left alone. `policies.json` turns such files on, locked | Firefox reads it only from the profile, and only at its start. A brand new Firefox profile has it from its second start |
| No autoconfig | It runs with full rights inside Firefox |
| Esc held for 0.8 seconds over another program closes it, with the circle closing on the strip's button. The program still gets the key, so a short press does what it does there (closes a dialog, leaves full screen) | The same as everywhere in Albatross. Before this, only the strip and Alt+F4 closed other programs |
| A small helper in C, `albatross-keys` (`shell/system/keys.c`), reads the keyboards and tells Albatross only "down" and "up" for Esc. systemd starts it when Albatross connects (`distro/package/albatross-keys.socket`) | Wayland gives the keys only to the window in front, which is right: no program can read what is typed in another. Taking Esc in the window manager would keep it from the browser, and an extension in Firefox does not see the address bar |
| The helper runs as a user made by systemd, in the group `input`, without network, without anything to write to and without other devices. Only the group `albatross` may open its socket | Whatever reads the keyboards could read everything typed, so it is kept small, alone and shut in. Albatross itself does not get that right |

## 2026-12-20: Notices

| Decision | Why |
|---|---|
| A notice comes in the lower right corner for a moment (6 seconds) when a chat in Squid has a new message, when Gmail or Outlook has new mail and when an app is ready or removed. Pressing it goes there: the chat, the mail, Apps. A cross takes it away, and it stays while the pointer rests on it | The developer's wish. It replaces the small notice of Apps, which could not be pressed |
| One at a time; a newer takes the place of the one shown. What went wrong (an app that could not be added, an update that did not work) stays until it has been seen on the home screen, and what comes meanwhile waits | Only one thing at a time is easy to follow. What went wrong must not be missed |
| It never takes the highlight. Ctrl+Enter goes to what it is about | What one is typing must not be taken away by a message. The keyboard can still reach it |
| Over another program's window it is a small window of its own, as the strip is (LayerShellQt, on top of everything, without the keys). There Ctrl+Enter does not reach it | Albatross cannot draw in another program's window, and the program must keep what is typed. LayerShellQt is used for the strip already, so it costs nothing more |
| Settings, Notices turns them off one by one: each mail account that can tell about new mail, each chat that is on, and apps from Flathub and from Debian. What went wrong cannot be turned off | The developer's wish: per mail account and per service |
| Gmail and Outlook are looked at every 5 minutes, with a connection of their own, only when they are signed in in Albatross's view and their notices are on. The first look only notes what is there | There is no other way to hear about new mail without keeping a connection open. Five minutes is often enough for mail and costs little. Listed in `docs/privacy.md` |
| Mail services shown as web pages (Proton Mail, iCloud Mail, Yahoo Mail, and Gmail or Outlook as web pages) give no notices | Their pages are not running when Emails is closed, and keeping them running would cost far too much memory |
| Chat pages give a notice when the number of unread in their title grows, which needs "Show new messages on the home screen". WhatsApp in Albatross's view tells who wrote and the start of the message; not for a chat silenced in WhatsApp, and not for what was there before it connected | The pages say only how many. Silenced is silenced |
| No sound | Not asked for |

## 2026-12-20: Apps installed by hand

| Decision | Reason |
|---|---|
| A program installed by hand with `apt` or from a `.deb` file gets an icon in the ring and a row under Installed, with Remove, like one installed from Apps | The developer's wish: what is on the computer should be seen and be removable, however it got there |
| Only what was chosen by hand (`apt-mark showmanual`), has a window (a `.desktop` file that the menu shows, not for the terminal) and is not part of the computer. Part of the computer is: what the package `albatross` needs, Debian's packages of priority required, important and standard, and what Debian's installer set up (section `tasks`). Libraries to build with do not bring apps along | Otherwise the system's own parts would turn up in the ring. The developer's rule |
| A `.desktop` file that no package owns (put in place when installing, as Spotify does) belongs to the package that has a file of the same name, or else the program it starts | Otherwise such an app would have no window according to `dpkg` |
| A package without a window that brought apps with windows (such as `libreoffice`) has each of them in the ring, in one group, and one row under Installed. This is found from how the package is built, not from a list of names | The developer's design |
| The group is made once per profile. Then it is the user's: renamed or taken apart, it is not made again. It goes when the package is removed. More than seven apps are shared between several groups | A group is the user's to arrange, and the limit of seven stays |
| Installed shows where an app comes from: Flathub, Debian, the name the other archive gives itself, or File for a `.deb` that no archive has. The version is shortened to three numbers. The size is what removing it gives back | "apt" is also how Debian's apps are installed, and is jargon |
| Remove works for these too, with the same rights as for Debian apps: any profile that is not restricted, with its own password. Never a part of the computer, and never if something else would go with it. An archive that was added by hand is left | It was added by hand, and is taken away the same way |
| **Apps** is on the home screen also with both stores off, when there is something from Debian or installed by hand | Otherwise there would be nowhere to remove it |
| Albatross looks again three seconds after `/var/lib/dpkg` or `/usr/share/applications` changes | An app installed over ssh shows without a restart. It is asked of the computer only. **The time it takes has not been measured** |

## 2026-12-21: Buttons for the volume

| Decision | Reason |
|---|---|
| A fifth button stands furthest to the left in the arc around the black half circle. It brings out one that turns the sound off, furthest to the left, and plus and minus above each other with a line and a circle to drag between them | The developer's design. The volume keys are not on every keyboard, and not on a touch screen or a gamepad |
| While the sound is off, or all the way down, the button is red with a crossed out loudspeaker | The developer wants it seen at once on the home screen |
| The five stand evenly, with the network straight above the middle. The button for the keyboard on the screen is just right of the middle, as there are then six | Five in the old places would not have room |
| The strip over another program has minus, the line and plus to the left, only while that program plays sound. Not in Albatross's own apps | The developer's design. Albatross's own apps play no sound |
| All of them change the volume of the whole computer, as the keys do, not that of one program | One volume is easy to understand. With one for each program, a program could be silent though the computer is loud, with nothing to show why |
| Plus and dragging turn the sound on if it was off. Minus leaves it off | As the keys do. Nobody wants the sound to start when pressing minus |
| `pw-dump` is now asked every other second also while another program is in front | It is how the strip knows that something plays. **What it costs on an old computer has not been measured** |
| The buttons run the same small script as the keys (`distro/package/volume`), one at a time. While the circle is dragged only the latest volume is set | Nothing new to install |

## 2026-12-21: Other programs' windows stay in their place

| Decision | Why |
|---|---|
| Every program's window fills the screen below the strip and cannot be moved. labwc maximizes it before it is first drawn (a window rule in `distro/package/rc.xml`), and gives it no title bar of its own: the strip is its bar | Firefox could be dragged by its row of tabs inside the screen, with the strip and Albatross behind it, and its lower edge, such as the bottom of Outlook, was then off the screen. The developer wants each app inside Albatross's frame |
| A window that is maximized is not torn loose by dragging it (`resistance` in `rc.xml`). One that comes loose anyway, as when the row of tabs is double-clicked, is maximized again by Albatross (`src/waylandwindows.cpp`), at most once a second for each window | Firefox draws its own tabs and asks to be moved or unmaximized from them. A window that refuses must not be asked without end |
| Not `fixedPosition` | It would also keep a window from following the room as the strip comes and goes, and the top of the window would be under the strip |
| Dialogs, which belong to another window or have a fixed size, keep their size, in the middle | A small question filling the screen would be odd |

**Not tried on Linux:** the window rules and the resistance in labwc 0.8.3 (Debian 13), and the maximizing again. Only `waylandwindows.cpp` was checked, on the Mac against stand-in headers.

## 2026-12-21: Create in Diggy, formatting in tables, one alignment button, search in Settings

| Decision | Why |
|---|---|
| **Create** is the top of the left side in Diggy and in cloud drives, in the aurora green with a plus with round ends (`shell/CreateButton.qml`), with a line under it before the places. It is the only button that is filled from the start. In the trash it is dimmed | It is the one thing to press to make something. On the left it is found in the same place whatever folder is shown. The aurora green is what the brand uses to catch the eye, and a plain filled button needs no other picture. The keyboard ring is put outside it, with a gap, as it would not show on the same colour |
| The cells of a table in Inks take what the buttons of the toolbar do: bold, italic, underline, font, size and placing. The titles and the lists do not apply and are dimmed. A row is higher when a cell in it has a large size | A table is for figures and short words, and has no titles. Making a row higher keeps large letters from being cut off |
| That look is kept in the DOCX file, in Albatross's own copy of the table and as ordinary run and paragraph properties for other programs. A cell with a look and no words is kept too | Otherwise it was lost the next time the document was opened |
| The **brush** in the toolbar takes the look of where the cursor is (the title, the letters and the placing) and gives it, once, to what is chosen next: text, after a moment with the mouse button up, or cells, when tapped or Enter is pressed. Taking it again, or pressing the brush, cancels it | It is how Word's format painter works, and "make this look like that" is how people think about it |
| The four buttons for placing the text are one in Inks. It shows the way it is placed where the cursor is, and a list of Left, Middle, Right and Both sides opens below it. The list is put in the window of the app, above the page, so that it takes the clicks (the text took them when it lay over it). Cells still has four buttons | It saves room in the toolbar, as asked. Cells was not asked about |
| The list of the style choice is wide enough for "Numbering" | The word came outside the box |
| The search on the home screen also looks in the titles of the blocks in Settings (`inside` in `shell/topics.js`), such as Keyboards under Controls and Updates under About, and opens the page with the block in view. A test checks that every title there is written on its page | They were not found by their names, only by the topic. A title that is changed on a page would otherwise lead to nothing |

**Not tried on Linux or on a screen with touch.**

## 2026-12-22: Nothing is left behind by an app that is removed

| Decision | Why |
|---|---|
| Removing a Flathub app also removes its `cache` and `tmp` in `~/.var/app/<app>`, besides the runtimes that nothing else needs. Its settings and data stay | The cache and the temporary files have no use when the app is gone. The settings and the data are the user's, and are there again if the app comes back. **Open question for the developer:** should those go too? |
| Firefox is held to 100 MB of saved pages: Albatross writes `user.js` into each Firefox profile (`src/firefoxlook.cpp`), unless the profile has one of somebody's own. Policies cannot set it, as `browser.cache.*` is not among the preferences they may set | A measured Firefox cache of 568 MB in a test machine, where Firefox keeps up to a gigabyte by default. That is too much for an old computer, and 100 MB gives the speed for the pages visited most |
| `distro/vm/space.sh` shows what takes room on a machine, and changes nothing | To find out what to take away, from measurements and not from guesses |

**Measured 2026-12-22 in the developer's virtual machine (7.95 GB used, ARM):** the home folder 4.5 GB (Flathub 2.2 GB, `.cache` 0.8 GB of which Firefox 0.57, documents 0.5, the source 0.28), `/usr` 2.9 GB (including build tools), two kernels of 170 MB each, apt's lists 155 MB and cache 93 MB, the journal 51 MB, and 30 packages that nothing needs. No package is left as only settings (all were purged).

## 2026-12-21: Signing in to Microsoft without a code, and Outlook through Graph

| Decision | Why |
|---|---|
| Outlook and OneDrive sign in as Google Drive does: Microsoft's page opens in the browser, and the browser goes back to Albatross by itself. The code to type on Microsoft's page is gone | The developer tried it: the code could not be copied and was too long to remember, so it had to be photographed. Microsoft also advises organisations to block signing in with a code |
| Outlook is read and sent through Microsoft Graph, as OneDrive already was, and no longer with IMAP and SMTP | IMAP is off from the start in Outlook.com, and sending with SMTP is off in organisations with Microsoft's security defaults. Nobody should have to change such settings, or lower the protection |
| Albatross's app at Microsoft is registered (one ID for both), and its ID is in `shell/registered-apps.json`. An ID that a user typed before is recognised as Albatross's own | It is not a secret. Only **Sign in** is pressed |
| The page that ends the sign-in has a button, **Go back to Albatross Emails** or **Go back to Albatross Diggy**, which puts Albatross in front of the browser with that service open. The browser stays open. The page is made by Albatross, and the button carries a secret that no other web page knows | The developer's wish: to be told where to go, and be taken there |
| Dropbox signs in in the same way, with an app registered for Albatross, and no longer with a code to paste. It is sent back to port 27351, always the same | Dropbox only accepts the exact address that is registered, port and all. If something else uses the port, the sign-in cannot start |
| When a sign-in page is opened, the browser is put in front if it was open already | The page could otherwise open in a window behind Albatross |
| It also asks for `profile` | Some work accounts tell no address, only the name one signs in with, and a mail needs a sender |

**Tried 2026-12-21 in the developer's virtual machine, with a work account:** Outlook and OneDrive work. An administrator had to approve Albatross once for the organisation first, as is normal for mail. Dropbox works too, with access to the whole Dropbox (an app registered for "App folder" only shows a folder of its own, and that choice cannot be changed afterwards). So does the button back to Albatross. Not tried: a private Microsoft account.

## 2026-12-21: Stars and flags are On Deck, and more on email accounts

| Decision | Why |
|---|---|
| A mail that is starred (Gmail, iCloud Mail, Yahoo Mail) or flagged (Outlook) is on deck, with the picture of the service and a small circle with the star or the flag. It comes there also when it was marked in the phone or on the web page, and goes when the mark is taken away. Taken off or ticked off in On Deck, the mark is taken away at the service too | The developer's wish: one place for what is to be dealt with, whichever device it was marked on |
| In an email the button **On Deck** became **Star** (or **Flag** in Outlook) | One way of putting a mail on deck, which is seen in the phone as well. Mail put on deck before stays as it was |
| For Gmail, iCloud Mail and Yahoo Mail, the starred mail in the inbox is shown; one that is starred and archived is not. For Outlook, flagged mail in every folder | The inbox is what Albatross opens. Outlook can be asked about all folders in one request |
| Albatross looks every 5 minutes for every account, also when its notices are off, but then tells nothing | Otherwise what is starred in the phone would not come to On Deck. **Open question for the developer:** a way to turn the looking off? |
| An email account that is removed takes its stars and flags off On Deck, and leaves them at the service | They cannot be followed any longer |
| **Remove** next to the star puts the mail in the service's own trash, where it can be taken back from. It does not ask first | Nothing is lost, and it is what the services do |
| In Settings, three dots by an account open **Rename**, **Sign in again** and **Remove** | The developer's design. Signing in again keeps the name, the tab and what is on deck; a wrong password changes nothing |
| In Emails: a gear instead of the word Settings, a green button with a pen for a new mail, and arrows in a circle for fetching again | The developer's wish |

**Not tried with real accounts.**

## 2026-12-21: Files and a signature in a mail

| Decision | Why |
|---|---|
| A clip, **Attach**, in the window for a new mail opens a window to choose files in: the computer and the cloud drives that are signed in to, as in Diggy. Several can be chosen, also from different folders | The developer's wish |
| A file from a cloud drive is fetched when **Attach** is pressed, into a folder in `/tmp` that is emptied when the mail is sent or given up | A mail needs the file itself, and the copy is of no use afterwards |
| Files can be 18 MB together, and 14 MB for iCloud Mail | The services count a mail as it is sent, which is a third larger than its files: 25 MB at Google, Yahoo and Microsoft, 20 MB at Apple. A mail that is too large is turned away after it has been sent |
| Outlook sends a mail with large files in Microsoft's other way: as a draft, which gets the files one by one, those of 3 MB or more in pieces, and is then sent. If it does not work, the draft is removed | Microsoft takes at most 4 MB in one request. The mail would otherwise be stuck among the drafts |
| **Signature** puts the signature where one writes, on lines of its own, and takes it away if pressed again. With no signature yet, it offers to go to Settings, and the mail stays open | The developer's design: the signature is written under Settings, Emails |
| One signature for all the accounts | The developer asked for "the signature". One for each account can come later, if work and private mail need different ones |

**Not tried with real accounts.**

## 2026-12-21: Email accounts are added in Settings, and each has a name

| Decision | Why |
|---|---|
| Emails has a **Settings** button in the top right corner, which leads to Settings, Emails. There **Add Email Account** opens a window: a name and the service, **Next**, signing in, and **OK**. The accounts are listed there and can be removed. The + in Emails is gone, and so is **Sign out** | The developer's design. There is one place to add and remove, and one account for each service was too few: work and private mail are often both Outlook |
| An account has a tab in Emails with the picture of the service and the name the user gave it, such as "Work". A profile can have five | The developer's wish. The name says more than the service does, and five tabs fit |
| The account is added when the service has accepted the sign-in, and nothing is kept if it did not | No tab that does not work |
| Mail is no longer shown as web pages, and **Use the web page instead** and **Use my own app** are gone for mail | The developer's wish: one way, without choices that need explaining. They remain for the cloud drives |
| iCloud Mail and Yahoo Mail are read and sent by Albatross itself, as Gmail is, with an app password | They were web pages only. The code was there already, so it only needed their servers |
| Proton Mail is no longer in Emails. It is still reached in the browser | It cannot be read by other programs without Proton's own paid program beside |
| What an account is kept under is never used again after it is removed | A mail put on deck must not lead to another account |
| Gmail and Outlook from before are taken over as accounts with those names, still signed in | Nobody should have to sign in again |

**Not tried with real accounts:** Gmail, iCloud Mail, Yahoo Mail and a private Microsoft account. The servers of Apple, Yahoo and Google were greeted and offer the way of signing in that is used.


## 2026-12-21: Show in folder opens Diggy

| Decision | Reason |
|---|---|
| The shell takes the name `org.freedesktop.FileManager1` on the session bus (`shell/src/showinfolder.cpp`) and answers `ShowItems`, `ShowFolders` and `ShowItemProperties` by opening Diggy in the folder, with the file chosen. When another program is in front, Albatross comes in front of it | **Show in folder** in the downloads of Firefox did nothing: Firefox asks for this name first, and when nobody has it, opens the folder with the program for folders, and there is none. It is the same way as the window for Open and Save, with Qt D-Bus, so nothing new is installed |
| Only the first file is shown, and only one on this computer that is there. Properties are shown as the file | Diggy shows one place at a time and has no window for properties |

## 2026-12-21: The mark in the half circle and on the film

| Decision | Reason |
|---|---|
| The half circle on the home screen has the round mark in Nordic Pine in its middle, 54 pixels, in place of "albatross" written out. `wordmark.svg` is gone | The developer asked for it. The half circle was made smaller, and the mark is clear of the name and the date written along its edge |
| The film on the login screen has the mark in Winter Night at half strength in its upper left corner, 7 % of the screen's height, laid over the film by the login screen. It comes and goes with the film | The developer asked for a watermark. Winter Night shows both on the white of the first second and on the sky; Snow Light and Nordic Pine are lost on the white. Laid over the film, it needs no new film |

## 2026-12-22: The keyboard on the screen comes by itself

| Decision | Reason |
|---|---|
| On a screen wider than high the keyboard is low: three rows of letters, and a row with **?123**, **Space** and **Auto** (a switch). The numbers are a block of their own to the right, 1 2 3 at the top as on a telephone, and 0 under them. Letters that were in the row of numbers, such as ß, go after the top row | The developer's design: it takes less of the screen |
| On a screen higher than wide it is as before: the numbers in a row above the letters, and Auto in the top right corner | The developer's wish: that is better there |
| There is no Close button. A press beside the keyboard puts it away, and Esc does too | The developer's choice: one just touches beside it |
| The sign-in screen has no Auto | It keeps nobody's settings, so Auto could not be kept there |
| Turning Auto on says in a notice that the keyboard will come up by itself when there is something to write | Nothing is seen to happen when it is turned on |
| With Auto on, the keyboard comes when a field in Albatross gets the keys, and goes when no field has them. A press beside it puts it away for that field; a press on the field brings it back, and it comes for the next field. Where the press goes, it still does what it does. The search opens with it shown, and a press beside it closes the search as before | As on a telephone or a computer with a touch screen |
| It writes in a field by handing it key presses, as a real keyboard does (`shell/src/typing.cpp`) | Every field then works as it does with a real keyboard, also what it does on Enter |
| It lies along the bottom, or along the top when the line being written would be under it. The apps keep their size | Windows and dialogs in Albatross have fixed sizes, and would not fit in what is left above a keyboard |
| **?123** shows signs instead of letters, and **ABC** brings the letters back | Signs such as @ are needed for addresses and passwords |
| A field for numbers only gets a smaller keyboard with 0 to 9, erase and Enter, and Auto above; for a decimal number also a point, for a telephone number a plus | Fewer and larger keys |
| Over other programs, such as Firefox, Albatross is their input method while Auto is on, through the Wayland protocols `input-method-unstable-v2` and `virtual-keyboard-unstable-v1` (`shell/src/waylandtyping.cpp`, protocols from wlroots in `shell/protocols`). The program says when it waits for writing and of what kind, and the keyboard comes in a window of its own along the bottom (`shell/KeyboardWindow.qml`); the program gets the room above it. Text is handed over as text; erase and Enter are pressed on a keyboard of Albatross's own that has only those two keys | The same way as squeekboard on labwc, without a new program. The keyboard is made only while it is shown |
| Over other programs it is used with a finger or the mouse, not with the arrows. It goes when the program stops waiting for writing, as when one presses beside the field | The program has to keep the keys, or it stops waiting for writing |

**Not done:** with the arrows or a gamepad, the keyboard that comes by itself cannot be reached; it is for touch and the mouse. The search and the sign-in screen still have theirs.

**Not tried:** the keyboard over other programs has only been built and tested on the Mac, without Wayland. It has to be tried in the virtual machine with Firefox: that it comes up, that a field for numbers (such as `<input type="number">`) gets the numbers, and that erase and Enter work.

## 2026-12-22: Time zone and clock

| Decision | Reason |
|---|---|
| **Settings, Time and Date** (first called Time zone) shows where the computer's clock is set for and what time it is there, and has **Choose another time zone** and the **Clock**: 24-hour or 12-hour (moved here from Appearance), "Set the time by itself", and **Set the date and time**. It comes after Controls, and not for a restricted profile | The first of the settings for a place, which the installation needs too. The developer tried it in the virtual machine (it works) and asked for the name. Everything about the clock is in one place |
| A zone is chosen in two steps, only by pressing: a part of the world (Europe, Africa, America, Asia, Australia and the Pacific, Islands), then a country and city in a list with the time there now. Iceland, the Faroe Islands, the Canary Islands, Madeira, the Azores and Svalbard are under Europe. Antarctica and the zones without a place are left out | Nothing to write, so that it works with a finger alone. The time beside each place helps to find the right one without knowing what a time zone is called |
| The places come from Qt's list of zones, with the country from the zone itself. Only one place per country and city is listed | Nothing new to install; on Debian it is `tzdata`, now named in the package |
| The date and time are set with a button above and below each number (day, month, year, hour, minute), and **Set the clock**. Holding a button goes on. Setting it turns off "Set the time by itself" | Nothing to write here either. The clock cannot be set by hand while it sets itself |
| "Set the time by itself" is `systemd-timesyncd` and Debian's time servers, **on from the start**. It is in the privacy list and can be turned off here | A clock that is wrong breaks secure web pages and the codes from the phone. Only the time is asked for |
| The work is done by `timedatectl`, which asks systemd. A polkit rule lets a profile at the computer change the zone, the clock and whether it sets itself, without a password, but not a restricted profile | It is in Debian already, and the setting is the same for every profile. GNOME also lets the person at the computer change the zone; it asks for a password for the clock, but Albatross has no window for polkit to ask in |
| Without `timedatectl`, as on the Mac, the zone is only shown | The Mac's clock is not Albatross's to set |

**Not tried on Linux:** that the clocks of Albatross (Tick Tock, the date by the bird) follow a new zone without a restart, and the polkit rule. Built and tested on the Mac with a program in place of `timedatectl`.

## 2026-12-22: Installing from a USB stick (the ISO made, the installation not built)

| Decision | Reason |
|---|---|
| Albatross will be made into an ISO with live-build, from the same package as today. Started from a USB stick, it runs as it is, without touching the computer, and has **Install** | The developer's choice of the three ways looked at (Debian's installer with its answers given in advance, Calamares, or one of Albatross's own) |
| The installation is Albatross's own, in QML, with a short script as administrator that does the work: the whole disk is used, and the stick's system is copied to it | The same look and the same ways of steering as the rest. One choice of disk, no partitions to choose and no other system beside it, which is where the other ways are hard |
| The installation is gone through only by pressing: clear choices and large buttons, so that it works with touch alone. **There is nothing to write until the installation is done**: the name and password of the first profile are given on the sign-in screen afterwards, as today | Somebody with only a touch screen must be able to install. The sign-in screen already makes the first profile, which becomes the owner |
| Time zone and keyboard are chosen with the same windows as in Settings | They are made for pressing only |
| Wi-Fi is asked for during the installation, with **Later** beside it. Its password is the one thing that is written before the installation is done, with the keyboard on the screen | The developer's wish. Nothing in the installation needs the internet, so it can always be put off |
| Encryption is not chosen during the installation, but afterwards in Settings | The developer's choice (2026-12-22). See below |
| The ISO is built in the Debian virtual machine on the Mac (`distro/iso/build.sh`), not in GitHub Actions. The x86 ISO is made there through emulation (qemu), with the latest released Albatross for x86, checked against its signature as an update is. An arm64 ISO, with Albatross from the code at hand, is for trying it in UTM | The developer's choice (2026-12-22): to try again and again without waiting for GitHub. Albatross itself cannot be built for x86 on ARM in reasonable time, but it is built on GitHub for every version already |
| Started from the stick, the profile **Guest** (password `live`, made by live-config) is logged in at once, by greetd, and is the owner | There is nobody to ask for a name before the installation, and the sign-in screen should not stand in the way of trying it |
| The ISO has firmware for Wi-Fi (Intel, Realtek, Atheros, Broadcom), Intel's sound (`firmware-sof-signed`, added 2026-12-23 after a laptop from about 2018 had no sound) and AMD graphics, and the processors' microcode, from Debian's `non-free-firmware`, on x86 only. Not all of Debian's firmware | Old laptops often need it for Wi-Fi, and Debian's own images have it. All of it would be many hundred MB. What it costs on the disk is to be measured |
| The ISO is packed with zstd, not xz | Faster to make and to start; somewhat larger. To be measured |
| Without a graphics card is decided as the stick starts, not when the ISO is made | The package decides it when it is installed, and in the ISO that would be the machine that built it |

**Tried** in UTM (2026-12-22): the arm64 ISO starts into Albatross as Guest. **Not tried:** the amd64 ISO, and a real computer.

## 2026-12-22: Updates from Debian, and Firefox

| Decision | Reason |
|---|---|
| **Check for updates** under Settings, About also fetches Debian's lists and counts Debian's updates; Firefox is among them, and so is a new Linux. **Install** installs a newer Albatross first, then Debian's updates (`apt-get upgrade --with-new-pkgs`, without what is only recommended). One button and one password for all of it | Before this, only Albatross was updated: the computer never got Debian's fixes for Linux, Firefox and the rest. The developer wants one button |
| Looking needs the administrator, since only it may fetch Debian's lists, so it goes through sudo without a password. It installs nothing | `apt-get update` only fetches lists that Debian has signed |
| A new Linux asks for a restart (**Restart now**), a new Albatross for logging in again | They are only used then |
| Firefox ESR is Debian's, and Mozilla's own updater is not used. When Firefox is started from Albatross, and was not open, Albatross asks Debian in the background whether there is a newer one: `update firefox-check`, which fetches Debian's lists only if they are more than an hour old | Firefox gets fixes often, sometimes for holes that are already used. The developer wants to be asked when Firefox starts. Once an hour keeps it from fetching at every start |
| A newer one gives a notice over Firefox, for 30 seconds: "A new version is ready. Press here to update." Pressing it shows **Update Firefox?** in Albatross, with **Update**, **Not now** and **Don't ask again**. Not now tells again at the next start, without asking Debian again | A notice does not stop what one is doing in Firefox, and the window explains it in Albatross, where it can be pressed, also with a gamepad |
| Update closes Firefox's windows, goes to the home screen, where the Web icon goes round with how far it has come ("Updating Firefox" by the bird), and opens Firefox again when it is ready. `update firefox` installs only `firefox-esr`, without a password | The developer's design. It is only Debian's own newer version of what is installed, so a password would only be in the way |
| Not for a restricted profile, which neither looks nor installs; the program also turns it away by its group | A restricted profile may not update the computer (roles.js). The owner's Check for updates brings Firefox to it too |
| "Update web browser automatically" under Settings, About turns the looking off. Then nothing is fetched when Firefox starts; a new Firefox still comes with Check for updates | For those who do not want Albatross to ask the internet without their knowing. It is in the privacy list |
| About has two cards: **This computer**, where OS says "Albatross" and the version, and **Updates**. The version is the one the package was made as (`ALBATROSS_VERSION`, which main.cpp gives the program) | The developer's design: the version where one looks for the computer's facts, and updates at the top of their own card |
| What Check for updates finds is shown as a table of **Name** and **Description**: Albatross with its notes, Firefox, Linux, and the rest of Debian as one row. The check tells them apart (`firefox`, `linux`, `others`) | So that one sees what is going to be installed. Debian's other updates are often many small parts with names that say nothing to most |
| **Install** opens a window that lists what is installed and asks for the password. It stays until the work has begun, so a wrong password is told there; then About shows how far it has come | The developer did not want a password field on the page. The window also says once more what is about to happen |

**Not tried on Linux:** all of this has been built and tested on the Mac, with programs in place of `update` and `apt-get`. Pages open in Firefox are closed when it is updated, as Firefox is not set to open them again.

## 2026-12-22: Encryption (each profile built, the whole disk not)

The developer's wish: **both** the whole disk and each profile, turned on afterwards in Settings, not during the installation. The whole disk under **Settings, Diggy, Storage** ("Encrypt storage"); each profile under **Settings, Profile**, in the list of profiles.

| What | How it could be done | To weigh |
|---|---|---|
| The whole disk | LUKS2. Encrypting a disk that is in use is done at the next start, before the system is mounted (`cryptsetup reencrypt --encrypt`, from the initramfs). It rewrites the whole disk once, and can go on after a power cut | Takes as long as writing the whole disk, about 10 to 60 minutes on an old computer, which must be plugged in. **A password is asked for at every start, before Albatross is there**: on a text screen, with a real keyboard only, not touch or a gamepad. Unlocking by itself with the computer's TPM chip avoids that, but few computers from about 2016 have TPM 2.0, and it then only protects a disk that is taken out |
| Each profile | fscrypt, which is part of Linux's ext4: the profile's folder is locked with its password and opened at sign-in (`pam_fscrypt`), on Albatross's own sign-in screen, which has the keyboard on the screen | The owner can no longer read the other profiles' files. **A forgotten password means the files are lost**: the owner can give a new password, but not the files back. Changing the password must also change fscrypt's key, which `profiles password` has to do |
| Speed | Processors with AES-NI, which nearly all Intel Core and AMD processors from about 2011 have, encrypt much faster than an old disk reads. Without it, as on some cheap Celeron and Pentium, Adiantum is used, which is made for weak processors | Both at once encrypts the files twice. With AES-NI that costs a few percent at most; **to be measured on the test computer** |

**Each profile, as built (tried in the ARM VM 2026-12-22: encrypting a new profile, signing in and out, locking after logout, changing one's own password, an owner giving a new password; not yet on the x86 test computer):**

| Decision | Reason |
|---|---|
| A profile is pressed in "Profiles on this computer", where each row says Encrypted, Not encrypted or Encrypted at the next sign-in. The window has **Encrypt <name>'s profile**. An owner can do it for anybody; everybody for their own profile | The developer's design |
| It is done at the profile's **next sign-in**: PAM runs `profiles at-login` as root once the password (and the code from the phone) were right (`pam_exec` with the password, optional, last in `/etc/pam.d/login` or `greetd`). The folder is copied into a new, encrypted one (`fscrypt encrypt --source=pam_passphrase`), which takes its place. Until then it is only marked, in `/var/lib/albatross/encrypted` | The folder is locked with the profile's password, which is only there when it signs in. An owner does not know the others' passwords |
| A new profile is encrypted unless that is unticked, at its first sign-in, when its folder is nearly empty | Safe by default, and cheap then |
| Nothing is done if there is not room for a copy and 512 MB more, or if the profile is signed in elsewhere; anything that goes wrong leaves the folder as it was. The unencrypted copy is removed, but may lie on the disk until written over | Never lose files to it. Encrypting the whole disk is what removes that last trace |
| Once done it cannot be turned off here; before that it can | Taking it off again would need the same copying, the other way, for little use |
| Changing the password changes the password first, then fscrypt's lock (`fscrypt metadata change-passphrase`, given a terminal since it asks on one); if the lock cannot be changed, the old password is put back. What fscrypt said goes to the journal, without the passwords | If the two ever differed, the folder could not be opened. fscrypt only takes a new password for a login protector that already is the user's login password, so the other order failed (found in the VM 2026-12-22) |
| When the last of a profile's programs has ended, what it left running is ended and its folder is locked for good (`profiles lock`, from `user-runtime-dir@`'s stop). Tried in the VM (2026-12-22): after logging out, `fscrypt status` said "Partially (incompletely locked)" | pam_fscrypt locks as the session ends, but a file that a program still has open keeps that part open until the computer is restarted |
| greetd may lock any amount of memory (`LimitMEMLOCK=infinity`); the session sets it back to 8 MB for its own programs (`ulimit -l` in `session`) | pam_fscrypt keeps what it works with where it cannot be swapped out, and under the usual limit it could not open the folder at sign-in ("could not lock key in memory"), found in the VM 2026-12-22. 256 MB was not enough either: the folder stayed locked while the session ran |
| An owner can give another profile a new password (**New password** in its window; `profiles reset`). For an encrypted profile the window warns in red: its files are locked with the old password, so they are removed and the profile starts over empty, to be encrypted again at its next sign-in. fscrypt's old lock is removed too, also when a profile is removed | A forgotten password is the common case in a family. Nobody but the profile can open its encrypted files, which is the point of it; the new folder must not be locked with the old lock |
| The filesystem gets ext4's `encrypt` feature and fscrypt's files the first time a profile is encrypted, not before | Nothing changes on a computer where nobody uses it |
| Kiosk is shown among the roles, greyed: coming later | The developer's wish |

**The whole disk** is shown under Diggy, Storage, with what it means and a password for the disk, but the last button cannot be pressed: it needs a /boot of its own, which the coming installer makes.



## 2026-12-22: Settings, Profile, Search and About made over

| Decision | Reason |
|---|---|
| **Privacy** is no longer a topic of its own, but the last block of **About**, under This computer and Updates: that nothing is sent, and what connects to the internet | The developer's wish: one page less, and what the computer is and does is in one place |
| Profile begins with **Signed in as <name>**: a large picture with a small camera button on it that changes it, and beside it rows of two columns: Name, Role and Password (**Change**). Under **Security improvements** come MFA (**Set up**) and Profile encryption (**Set up**) while they are off. Turned on, each moves up among the rows above; MFA then has **Remove**, and encryption nothing to press, as it cannot be undone. **Off** is red and **On** green, also in the list of the other profiles. What can be pressed there is a link (`LinkButton.qml`), not a button, with a ring for the keyboard and a finger's room around it | The developer's design (2026-12-22, links and colours after trying it): one's own profile in one block, and what would make it safer is plain to see until it is done |
| The text about what MFA is, is in the window that Set up opens, not on the page | The page stays short; the text is read when it is chosen |
| Set up for encryption opens the profile's window with the box **not** ticked, and its button reads **Turn on**, which can be pressed only when the box is ticked. Then the password is asked for | The developer's wish after trying it: encrypting is a choice that is made actively, and Save said nothing of what happens |
| **Profiles on this computer** is only for an owner, and lists the others, not oneself | One's own is in the block above. Only an owner can change the others |
| Search has a picture like Notices: a word is typed in the search box over the background, and what is found comes under it, on the computer and on the internet. The switch reads **Add internet search to desktop search** | The developer's wish. Drawn in QML, so that it is sharp at any size, and moving only while the page is shown: a few letters and one list every seven seconds |

## 2026-12-23: Files and folders, Squid and On Deck

| Decision | Reason |
|---|---|
| **Diggy** is called **Files and folders** everywhere in the interface: on the home screen, in its window, in Settings and in what is written about it. The code and these notes may still say Diggy. What was saved under the old name (groups, a picture, a place on the home screen) moves along at start | The developer's wish: the name says what it is |
| New pictures for Files and folders (a wooden folder with the bird) and Squid (the squid with a speech bubble), drawn by the developer, as PNG of 256 × 256 pixels, cut round with a clear edge (`images/apps/folders.png`, `images/apps/squid.png`) | About 90 and 60 KB on the disk, and 256 KB each in memory once shown: too little to measure against the goals. Big enough to stay sharp on the home screen also at twice the size |
| Settings, Squid begins with **Albatross Squid**: its picture over the aurora and "The squid keeps all your conversations in one place." The chats have a block of their own under it | The developer's wish: Squid made fresher, like Notices and Search |
| What is put on deck is told in a notice ("… is on deck."), also a mail that is starred or flagged, here or elsewhere; several at once as a number. It cannot be turned off, and is not shown to one who is looking at On Deck. Pressing it opens On Deck | The developer's wish: it is good to know, and a mail flagged on the phone otherwise comes on deck unseen |
| Pressing On Deck on the home screen opens it at once. The small icons with the latest on deck, and **All**, are gone | The developer's wish: one press less |

## 2026-12-23: Appearance, the time zone, and a gear in Squid and Files and folders

| Decision | Reason |
|---|---|
| The backgrounds are chosen in **boxes with a picture and a name**: the four that come with Albatross and a fifth for one's own. The fifth is empty with a camera until a picture has been chosen; pressed then, it looks for one in the files. Afterwards it shows the picture, and "Choose another picture…" is under the boxes | The developer's wish: one sees what one chooses. The pictures are drawn at the size of the box, once, so they cost little memory |
| **Arrange icons** (was Home screen): a small picture of the home screen and two choices, **Circle** and **Two rows**. Nothing changes until **Save**, which can only be pressed when something is different; it puts the icons in the chosen way, also those moved by hand, and says so in a notice | The developer's wish. Saving first lets one look at the small picture before the home screen changes |
| In two rows the icons lie in two centred rows across the middle of the screen, the upper one the longer. The arrows then go to the nearest icon, as when icons have been moved by hand | Two rows of straight lines are easier to read than a ring for some; the arrows should go where the eye goes |
| The time zone window shows the parts of the world as **boxes with maps**, three in a row, still with their names (Europe and so on), and a **flag** before each country | The developer's wish. The maps are drawn from Natural Earth (public domain), simple and only the land, 16–36 KB each as SVG. The flags are letters that the colour emoji font, which is installed already, draws: nothing new to carry. The window is a little taller (720 pixels), so that the list still shows several places |
| In **Squid** and **Files and folders** a gear in the top right corner goes to Settings, where chats and cloud drives are added and removed, as in Emails. The "+" and its list in the apps are gone | The developer's wish: one place for accounts, and the same in every app |
| **Unlink** for WhatsApp is no longer in Squid but in Settings, Squid, under the chats: "WhatsApp is linked to this computer. Unlink", asked about first. It shows while WhatsApp runs, which it does once Squid has been opened | The developer's wish: Squid is for the chats. It is still reachable, and still asked about, as it removes the messages kept here |
| When the keyboard on the screen comes up for writing in Squid, Squid is pressed together above it, and the keyboard stays at the foot of the screen. Elsewhere a field low down still sends the keyboard to the top | The writing is at the foot of Squid: with the keyboard at the top the chat itself was hidden |

## 2026-12-23: Lock, and the band with Lock, Sign out, Restart and Shut down

| Decision | Reason |
|---|---|
| Esc held on the home screen (0.8 seconds, while a circle closes around the bird) brings a band with **Lock**, **Sign out**, **Restart** and **Shut down**, in two rows, with the picture and name of the one logged in in a large circle to the left. The power button brings the same band. It looks like the list of open apps, over the home screen blurred | The developer's sketch. The same hold as everywhere else, and one place for all four |
| The small circles behind the power button are gone (replaces the decision of 2026-12-19). In the band a press is enough: holding to get there is what keeps them from being pressed by mistake. **Lock** has the highlight, so Esc held and then Enter locks | The developer's choice |
| "Sign out", not "Log out", in the band | The developer's sketch |
| The blur is a picture of the window 320 dots wide, blurred once in `Frost` (made smaller, then averaged), as the glass by the half circle. Not a graphics effect | It costs a moment when the band opens and nothing after, also without a graphics card. Made large without blurring first it showed squares |
| Installed on Linux, the lock is a window of its own on each screen, over every other window, panel and notice (the layer shell's top layer, "overlay"), that takes every key (exclusive keyboard). labwc then gives the keys to no other window, also not to one that opens or is brought forward meanwhile. Should Albatross stop, the session ends with it (labwc is started with `-S`), so nothing is left open | Bringing Albatross's own window in front could be undone with Alt+Tab or by a program opening a window. `ext-session-lock` would be the protocol made for it, but Qt has no part for it, and this needs nothing new |
| While locked, no notice and no keyboard on the screen shows over the lock, and Esc held does not close the program behind it | A notice can tell what a message says |
| The password is checked by `profiles unlock`, through sudo, as the other questions to the system are: only one's own, also for a restricted profile, and with the same wait after a wrong one. Not the code from the phone | No new part. The code is asked at sign-in, which is the door; unlocking is opening one's own screen again |
| Before the computer sleeps, as when the lid is closed, the screen is locked: Albatross asks systemd (logind) to wait, at most a few seconds, until the lock is drawn | Otherwise whoever opens the lid finds the profile open. Not tried on the test computer yet |
| Without a profile, as on the Mac with none made, Lock is greyed out | There is no password to ask for |


## 2026-12-23: Tried on an x86 laptop from the USB stick

| Decision | Reason |
|---|---|
| The ISO has `firmware-sof-signed`, Intel's sound firmware, on x86 | On the test laptop (Intel Cannon Lake, about 2018) there was no sound card at all without it: PipeWire played to a "Dummy Output" and nothing was heard. Installed by hand on the stick, the sound worked |
| From the USB stick, Storage under Settings, Files and folders says "Albatross runs from the USB stick. What you do here is kept only until the computer turns off", with the room left until then, instead of the pie. Encrypt storage is not shown there. This computer gives the size of the computer's own disk (the largest in `/sys/block` that is neither the stick, nor removable, nor made in memory) | From the stick the home folder is in memory: the pie showed "Disk: 4 GB" (half the memory), which is neither the stick nor the computer's disk. Live-boot is known by `/run/live/medium` |

## 2026-12-23: The OpenH264 codec in Firefox

| Decision | Reason |
|---|---|
| `policies.json` turns on `media.gmp-gmpopenh264.enabled` (as a default, so it can be turned off in Firefox) | Debian turns it off in its own Firefox, as Firefox then fetches Cisco's binary. Without it, Xbox Cloud Gaming loaded, showed its logo and then failed with "could not start your session": the stream is live video (WebRTC) in H.264, which Firefox on Linux decodes with OpenH264. Tried from the USB stick: turned on by hand, the game started |
| FFmpeg (`libavcodec61`) was already on the system | Not the cause; it decodes ordinary video, not the live stream |

The codec is fetched by Firefox from Mozilla's update service and Cisco, listed in `privacy.md`. Not tried: whether a new profile fetches it by itself, without "Check for Updates" in `about:addons`. On the USB stick the profile is new at each start, so it is fetched again each time.

## 2026-12-23: Bluetooth

| Decision | Reason |
|---|---|
| **Bluetooth** is a topic in Settings, after Controls: a switch that turns it on and off, **Search**, and **Paired devices**, the connected first with a green "Connected", the others "Not connected" in grey. Each has Connect or Disconnect, and a reddish Remove that asks first | The developer's wish, first for the Xbox controller, which the test laptop could not use. Paired devices are the same for every profile, as Wi-Fi networks are |
| Search opens a window that looks for half a minute and lists what is found and tells its name, with how to make an Xbox controller ready. Pressing one pairs, trusts and connects it; the window then closes and a notice says so | A step window, as elsewhere (one thing to do in it). Trusted, a controller connects by itself when it is turned on. Devices without a name cannot be told apart, so they are left out |
| Through BlueZ's own program `bluetoothctl`, as Wi-Fi goes through `nmcli`; no Qt Bluetooth, no new library. While the page is shown it is looked at every 4 seconds, and not otherwise | Nothing new to carry beyond `bluez` (`bluetoothd` takes a few MB; not measured). The tests use a `bluetoothctl` of their own |
| Pairing is done in **one `bluetoothctl` that Albatross speaks to on its input**, as a person types: `scan on`, `pair`, `trust`, `connect`, then `scan off` and `quit`. A question to accept the pairing or a service is answered yes; a device that asks for a code (to compare or type in) is told "asks for a code. Albatross cannot do that yet." | Tried from the USB stick (2026-12-23): `bluetoothctl pair` as a command on its line registers no agent, and BlueZ refused the Xbox controller ("No agent available for request type 2"). Spoken to on its input it registers one, and the controller paired, trusted and connected without a question. Looking for devices meanwhile is as it was tried. Pressing the device in Search is the person's yes. Codes are in `later.md` |
| **`libspa-0.2-bluetooth`**, PipeWire's part for Bluetooth, is installed | Without it a speaker or headphones can be paired but get no sound. Debian only recommends it, so it was left out. A few MB with its codecs; not measured |
| The profiles of Albatross (group `albatross`) may use BlueZ (`/usr/share/dbus-1/system.d/albatross-bluetooth.conf`) | Debian lets the group `bluetooth` in, which profiles are not in |

## 2026-12-23: Game controllers

| Decision | Reason |
|---|---|
| Game controllers are read with **SDL 3** (`libsdl3-0`, 3.2 in Debian 13), only its part for controllers, without video. It is asked 60 times a second while a controller is connected and once a second otherwise, for one that comes | SDL knows the buttons of most controllers (Xbox, PlayStation, Switch and many more), so nothing has to be set up: the developer chose not to map buttons by hand. A controller SDL does not know does nothing in Albatross for now |
| While a window of Albatross is in front, a controller is its **keyboard**: the arrow pad and the left stick are the arrows (repeating when held), the lower button (A, cross ✕) is Enter, the right one (B, circle ○) is Esc, also held, and the middle button (Xbox, PS) opens the list of open apps, and closes it again | Everything that works with the keyboard then works with a controller, with one highlight, without a second way through every page. By where the buttons lie, not by their letters |
| While another program is in front, such as a game, Albatross does nothing with a controller, except the **middle button held for 0.8 seconds**, shown along the strip ("Keep holding for open apps"), which brings the list of open apps. Albatross never takes a controller from a program; a short press goes to the game alone | The developer's wish: a game must not be steered by Albatross at the same time. The middle button is the console's own way out, and few games use it. Steam uses it too, for its own overlay; not tried |
| Settings, Controls, **Game controller**: which is connected, and a picture of a controller with lines from the buttons that matter to what they do, with the letters of the kind connected (Xbox, PlayStation, Nintendo). The picture is drawn for Albatross, not taken from a maker | The developer's sketch. A picture says it faster than a list |
| Not measured: memory and processor time of SDL; whether the middle button of an Xbox controller reaches SDL over Bluetooth | To be tried on the test laptop |
| A controller that Linux reads with the **right stick on Z/RZ and the triggers on BRAKE/GAS** (an Xbox controller over Bluetooth) is given the usual layout by a small helper, `albatross-pad` (`shell/system/pad.c`): udev (`pad.rules`) hides it from programs and starts the helper, which makes a controller of its own with the right stick on RX/RY and the triggers on Z/RZ, the four buttons Linux gives it but that it never presses left out, and moves every press across. It is found by its layout, not by its maker | Tried from the USB stick (2026-12-23): in Firefox the right stick moved the triggers (B6, B7) and the triggers did nothing, as Firefox reads every controller with the usual layout (`LinuxGamepad.cpp`). Linux does the same also in 7.0, and Firefox has no setting for it. PlayStation and Nintendo controllers have the usual layout over Bluetooth already and are not touched. A driver of its own (xpadneo) would need a compiler and Linux's headers on the computer, hundreds of MB. The new controller says it is an Xbox controller on a cable (045e:0b12), whose layout it now has, so that SDL does not read it with the Bluetooth layout. Not tried yet: whether SDL then sees the controller twice, once more through `hidraw`; vibration is not passed on |
| The new controller gives the button marked **X as `BTN_WEST` and Y as `BTN_NORTH`**, where Linux says those buttons lie, not as the Xbox drivers do (X as `BTN_X`, which is `BTN_NORTH`) | Tried from the USB stick (2026-12-24): X and Y were the wrong way round in Firefox and in Xbox games. Firefox turns them round itself only for a controller on the `xpad` or `microsoft` driver (`IsXboxDevice` in `LinuxGamepad.cpp`), and it asks the kernel, so the new controller, which has no driver, cannot pass for one. Albatross uses only A, B and the middle button, so it does not notice. **The cost:** SDL reads `BTN_X` as X unless the maker is Sony, so a game on the computer that reads controllers with SDL gets X and Y the wrong way round. A line for SDL was suggested in `later.md`, which the developer judged solved on 2026-12-25 |

## 2026-12-23: Apps is the stores, and what is installed is under Settings, Apps

| Decision | Reason |
|---|---|
| **Apps** on the home screen opens small icons around itself, as Inks shows its documents: **Flathub** and **Debian packages** if they are turned on, **Steam** if it is installed, and **Xbox Cloud Gaming** if it is turned on. Apps is there when one of them is. Steam no longer has an icon of its own in the ring | The developer's wish: the stores in one place, and a calmer ring. Replaces the decisions of 2026-12-15 and 2026-12-16 that Apps has an Installed tab and that Steam has its own icon |
| Flathub and Debian packages each open a store of its own: a search, and Install. What is installed already says **Installed**, and pressed, goes to Settings, Apps. A **gear** in the top right corner goes there too | One thing to do in a store. Removing, and the icons of apps without one, are looked after in one place, as accounts are for the other apps |
| **Settings, App stores** is now **Settings, Apps**: the stores as before (Flathub, Debian packages, Steam), **Xbox Cloud Gaming**, and **Installed apps**, from both stores and also those installed by hand, each with **Remove** (reddish, asked first; Debian's asks for the password) and, without a picture of its own, **Change icon** | The developer's wish. A restricted profile still has no Apps topic |
| The notice "X is ready." leads to Settings, Apps, where the app is listed. A package of Debian's that could not be added leads to the Debian store, where the password is given | The Installed tab it led to is gone |
| **Xbox Cloud Gaming** is a switch that is off at first. On, it is under Apps with an icon of its own (a cloud with a controller, not Microsoft's mark), and pressed it only says that it is not ready yet. It connects to nothing | The developer's wish, for later: Firefox can already play it since OpenH264 is turned on |


## 2026-12-23: Round pictures in Settings, and other words in the search

| Decision | Reason |
|---|---|
| Every picture in Settings is round: a whole circle with the drawing at 90 %, as the pictures of the apps. Storage, Signature, Flathub and Debian packages have round ones of their own in `images/settings/`; the logos of services (OneDrive, Gmail and so on) in the rows stay as the companies draw them, and so do Flathub and Debian under Apps on the home screen | The developer's wish: the list mixed rounded squares (Settings' own) with circles (the apps') |
| The titles inside Settings have other words people search with (`also` in `topics.js`): "patching" or "upgrade" finds Updates, "gamepad" or "playstation" Game controller, "country" or "region" Time zone, and so on for Clock, Paired devices, Storage, This computer, Background, Mouse, Keyboards and Installed apps. They are not shown: what is found keeps its own name. A word may find more than one, as "xbox" | The developer's wish and choice of words. Only English, as the rest of Albatross |

## 2026-12-23: From the second USB stick: battery, scrolling, Firefox, Cloud games

| Decision | Reason |
|---|---|
| Without the cord, a notice "Battery low" tells at 20, 10 and 5 percent how much is left, each once, and again only after the cord has been in. At 5 percent it says that the computer turns off soon, and stays longer | The developer's wish, after the battery was seen to be read right on the laptop |
| The page follows the fingers, as on a phone, from the start. **Scroll the other way** turns it the old way. The setting has a new name (`classicScroll`), so one that was turned on before is now as the start is | The developer had to turn it on each time. Before, Albatross left the direction to libinput, which turns it the old way |
| **Web** in the ring brings Firefox forward if it is open, and otherwise starts it without a page. Only a page found in the search, or signing in, is sent to it as a tab of its own. Firefox opens where it was left (`StartPage: previous-session`), with the start page when there is nothing to open | Each press of Web gave a new DuckDuckGo tab, also when coming back from Settings. On the USB stick nothing is kept after a restart, so the tabs only come back within one start |
| `policies.json` sets `app.update.timerFirstInterval` to 10 seconds and `app.update.timerMinimumDelay` to 30 seconds, as defaults | Firefox does not look for OpenH264 when it starts, only when its timer for add-ons comes, and its timers come at least two minutes apart: on the stick about:addons said "will be installed shortly". These make them come sooner; they make no new connections. Not tried yet: whether it is installed within a minute on the next stick. By hand it is at once: `about:addons`, the gear, **Check for Updates** |
| **Xbox Cloud Gaming** is now **Cloud games**, with "Play Xbox games over the internet" under it, and its icon is blue instead of green. About ends with "Xbox is a trademark of the Microsoft group of companies. Albatross is not made by or connected with Microsoft." Searching for "xbox" still finds it | Microsoft's rules for its marks: the name may describe ("Xbox games"), but not be the name of an app or service; its logos and green sphere are not to be used or resembled; nothing may look made with or by Microsoft; and it asks for such a line. Microsoft's own page in Firefox is shown as it is, without add-ons that change it. Still not ready: it does nothing |

## 2026-12-24: The boot menu of the ISO

| Decision | Reason |
|---|---|
| The ISO's boot menu is Albatross's own (`distro/config/bootloaders`): the logo with the Aurora mark on Winter Night, **Start Albatross** and **Start Albatross in safe mode** in Snow Light, the chosen one on Aurora Green, in Poppins. No Debian, build date or versions, and no Utilities | The developer's wish: it showed live-build's helmet, "Live system (arm64)" and lines about the build. The words as everywhere in Albatross. Safe mode is live-build's own, for a computer on which the ordinary start goes wrong |
| It **starts Albatross by itself after 3 seconds**, and says so | Before Linux starts, only a keyboard works there: no touch and no controller. Nobody then needs to press anything. The installed computer has no menu at all (`distro/package/grub.cfg`) |
| The same look in GRUB (UEFI, also UTM) and in ISOLINUX (old BIOS computers) | Ten-year-old computers may start the old way. It costs nothing once Albatross runs |
| Not tried: either menu on a real computer. GRUB is to be seen first in UTM with the arm64 ISO | It can only be seen once an ISO is built |

## 2026-12-24: The middle button and closing, the same everywhere

| Decision | Reason |
|---|---|
| The middle button of a controller is **always the list of open apps**: a press in Albatross's own apps, held 0.8 seconds over the browser and other programs, which use the button themselves (Xbox games in the browser open their own menu with it). The strip says "Keep holding for open apps" | The developer's choice (2026-12-24), as it was not the same everywhere: over Firefox the bar along the strip, the same as for closing, with "Keep holding for Albatross", looked as if Firefox was being closed |
| In the list, every app but Home has a reddish **Close** under its card, reached with Down from the card; Left and Right go along them. It closes as when a fourth app is opened: Diggy writes an open document first, another program is asked to close. The list stays, without it. Closing the app the list was opened from leaves the home screen behind it. The list's own button is now **Back**, not Close | B held closes Albatross's own apps, as Esc held does, but over the browser and games B is theirs, so the browser could not be closed with a controller at all. Now everything can be closed in one place. Two buttons named Close would not tell which closes what |
| The list keeps the highlight when it is opened over the browser | Tried from the USB stick (2026-12-24): when Firefox, opened with Web, went behind Albatross for the list, Albatross went home, and the ring under the list took the highlight, so both moved |

## 2026-12-24: Cloud games opens the games

| Decision | Reason |
|---|---|
| **Cloud games** (under Apps, when turned on in Settings, Apps) opens Microsoft's page for Xbox games over the internet (`www.xbox.com/play`) in **Firefox with a profile of its own**, `~/.local/share/albatross/cloud-games` (`src/cloudgames.cpp`). Signing in to Microsoft is kept there only: the ordinary browser gets no Microsoft cookies, and Microsoft sees none of the ordinary browser's. Pressed while it is open, it is brought forward | The developer's wish (2026-12-24): one press, already signed in, after the password is given once. The developer chose this over the ordinary browser in a window of its own, which would use less memory but share sign-ins and cookies. Firefox already plays the games (Fortnite was tried with every button on the USB stick) |
| Its window goes by a **name of its own** (`--name albatross-cloud-games`, which is the window's app id on Wayland), so the list of open apps shows "Cloud games" with its icon, Web does not bring it forward, and it counts as one of the three open apps | Without it, it would be one more Firefox window, taken for Web. The name also keeps Firefox from handing it to the ordinary browser, or the other way round. **Not tried on a real computer yet** |
| It fills the room **below the strip**, with Firefox's bars hidden by a `userChrome.css` of its own, not in Firefox's kiosk mode. The page can still fill the whole screen with its own button | Kiosk mode fills the whole screen, over the strip, and a finger could then not reach the albatross button, which every app has to have. Esc held and the middle button held work either way |
| The profile always starts on Microsoft's page, not with the tabs that were left (its own `user.js`), and keeps the cache to 100 MB as the ordinary browser does | The ordinary browser opens as it was left (`policies.json`); with the page asked for too, that would be two tabs |
| A new profile gets the **OpenH264 codec copied** from the ordinary browser's profile, if it has fetched it, with the lines in `prefs.js` that tell Firefox which version it is. If not, it says "Getting ready to play. The first time, wait a minute before you start a game." | The games need the codec, which Firefox fetches by itself only a minute or two after a profile first starts (decisions of 2026-12-23) |
| Microsoft's question about cookies on xbox.com is **answered by Firefox with Reject all** (Firefox's cookie banner handling, `cookiebanners.service.mode` 1, with a rule of Albatross's own for xbox.com in the profile's `user.js`) | Tried from the USB stick (2026-12-24): the banner had to be pressed before signing in. The developer wants as few presses as possible. Rejecting keeps the cookies the page needs, signing in among them, and is what the privacy promise asks. Firefox's own rule for Microsoft's banner covers only microsoft.com and office.com. The rule presses the second button of Microsoft's banner (`wcp-consent.js`: Accept all, Reject all, More info); if Microsoft changes it, the banner is simply shown again |
| **Turn off**, in the window about Cloud games in Settings, Apps, also signs out: it closes Cloud games and removes the profile, and with it the sign-in, the cookies and the codec. There is no Sign out of its own | The developer's choice (2026-12-24): one button for both. A way to take away what Microsoft keeps on the computer, without a Firefox window to find it in |
| The window about Cloud games says, in the developer's words: "A shortcut to Xbox Cloud Gaming. Play hundreds of games from Microsoft Xbox Cloud Gaming, right in your web browser. Cloud Gaming is just a prepared shortcut to reach the Xbox Cloud Gaming in the fastest way." and "This is an external web service provided by Microsoft. An active Xbox account and a supported subscription may be required to access certain games and features. Albatross is not affiliated with, endorsed by, or sponsored by Microsoft Corporation." | The developer's choice of words (2026-12-24) |
| The icon is **Aurora Green** (the gradient of Albatross's mark, `#7EA9A2` to `#397B70`), not blue. Still a cloud with a controller, and still not Microsoft's green sphere or an X | The developer's wish. Blue-green and the drawing keep it apart from Microsoft's mark (decision of 2026-12-23) |
| Not measured: how much memory a second Firefox takes with Web and Cloud games both open (guessed at a few hundred MB). On the USB stick nothing is kept, so one signs in after each start | To be measured on the test laptop |

## 2026-12-24: Settings, Apps made new

| Decision | Reason |
|---|---|
| Settings, Apps has two blocks: **App stores**, with four large boxes two and two (Flathub, Debian packages, Steam, Cloud games), each with its name, what it is and "Set up", or in green "On" or "Installed"; and under it **Installed apps** as before, each with Remove. The switches and long texts of each store are gone | The developer's wish (2026-12-24). Boxes as for the roles of a profile, one thing highlighted, the arrows going two and two |
| On a computer that Steam is not made for, its box is **grey**, says "Not on this computer" and cannot be pressed, instead of being hidden | The developer's wish: one sees that it is there |
| Pressing a box opens **a window about the store** (`StoreSheet.qml`): a few lines on what it is and whether an account is needed, and under them **Privacy**: "Flathub (Debian, Valve, Microsoft) collects the following:" with a list (Flathub and Debian: the network address and which apps are downloaded; Valve: the account and purchases, what is played and for how long, friends and chats, the network address; Microsoft: the account, what is played and for how long, saved games, friends and chats, the network address). Cloud games has the developer's own text above the list. **Set up** turns it on; when it is on, a reddish **Turn off** | The developer's wish, a step window as elsewhere. Saying what is kept before it is set up, not after |
| **Steam** goes one step further: what it is, then **Next**, then how much room it needs (about 1 GB downloaded, about 3 GB on the computer, games more) and **Install**. Removing asks once more. Back goes to the step before | Steam is the only one that downloads something large when it is set up |
| While **Steam starts**, its small icon under Apps and the Apps icon in the ring go round, and the bird says "Starting Steam…", until its window is there (`Jobs.qml` now looks among the small icons of Apps too) | The developer's wish: Steam takes a while to start, the first time minutes, and nothing showed that it was starting |
| The search in Settings finds the stores by their names under **App stores** ("flathub", "steam", "xbox" and so on) | Every title the search knows is a block on its page |

## 2026-12-25: What simple language means

| Decision | Reason |
|---|---|
| Simple language in the interface means **clear and concise, not childish**. Established terms are fine (account, subscription, download). A text is written to the user and says **what** something is and what it means for them, not how it works, unless that touches privacy | The developer's clarification (2026-12-25): the texts had become long and explained mechanics. Pithy is better than simplified |
| What a company collects is said where it is set up, as **Privacy**, "<company> collects the following:" and a list | The developer's wish: clearer than a sentence inside the text. "Privacy" rather than the developer's "Integrity", since the Swedish "integritet" in this sense is "privacy" in English, and Settings already uses the word |
| The rule in `CLAUDE.md` now says this, with the signature in Settings, Emails as its example: "Your sign-off, ready to add to any email." and "Saved automatically." | The developer's choice (2026-12-25), after trying the rule on one text |
| The signature has a box, **Add to new emails** ("Replies too. Signature takes it away again."), off at first. Ticked, a new email starts with the signature at the end, and a reply has it above what is replied to | The developer's wish (2026-12-25): most people expect the signature to come by itself. Off at first, so that nothing changes for those who use the button |
| Each box under App stores has **a picture behind it** (`shell/images/stores`), under a light layer that is strongest on the left, where the words are (about 88 %), and lightest on the right (about 40 %), so that the words can be read and the picture is seen. Cloud games and Steam have pictures that the developer gave for Albatross (2026-12-25), scaled down to 720 pixels wide (about 140 kB each); Flathub and Debian have simple drawings of Albatross's own until they get theirs | The developer's wish. Pictures of others could not be used: Steam's own picture has Valve's logo, which its rules keep for Valve's partners and not as the main thing in others' work, and the art of the games around it belongs to their makers; a first green picture borrowed from Nintendo, Sony and others. The new ones have no marks or known figures. An even 50 % layer, as first asked, left the words hard to read on the darker pictures |

## 2026-12-25: Mail with its formatting

| Decision | Reason |
|---|---|
| A mail that has a page (HTML) is shown as one, with **Qt's own rich text**: headings, bold and italic, colours, lists, simple tables and the pictures that come in the mail (`cid:`). A mail that is only text is shown as before. Replies and On Deck still use the text | The developer's wish: mail looked plain. Qt draws this without a new dependency. A web engine (Chromium) would show every mail as in a browser but takes 100 to 200 MB per view, against the first principle |
| The page is **made safe in C++** before it is shown (`Mime::safePage`): pictures from elsewhere, backgrounds, style sheets and fonts from the net or the disk are taken out, and the mail's own pictures get an address under `image://mail/`. Pictures from elsewhere are not shown at all for now | Otherwise QML fetches them by itself, and a picture from the sender's server tells them that the mail was opened, when, and from which address (tracking pixels). Decision of 2026-12-12 kept: nothing in a mail can report that it was read |
| The mail's own pictures are kept only while it is open, and are **drawn at most 1600 by 4000 pixels** and never wider than the view | A large photo is tens of megabytes once unpacked. The mail itself is at most 2 MB as before |
| Outlook is asked for the page instead of text. Its pictures are fetched one by one, at most 2 MB together, and other attachments are only named, as before | The same limit as for a mail from the others. Graph does not count the pictures as attachments, so they are looked for when the page points to one |
| Links are shown but **cannot be followed yet**. Pictures from elsewhere get a button (**Show images**) in a later step | Rich text cannot give links the highlight with the keyboard or a controller, and every function must be reachable that way. The button was asked to wait |

## 2026-12-25: The Debian store for users, updates for Flathub, old Linux, copy and paste

| Decision | Reason |
|---|---|
| A profile that is **not an owner** gets only apps with a window from the Debian store: packages that AppStream calls a `desktop-application`. Others, such as `openssh-server`, `samba` or `tor`, are not shown to it and are refused by `packages install`. Without AppStream's data nothing is let through. An **owner** gets everything as before | The developer's choice: network services only for owners. They run as administrator and listen on the network, and a user may not open the terminal either. AppStream's data is fetched with the lists already (2026-12-16) |
| A user **cannot remove what an owner installed**: from the store (kept in `/var/lib/albatross/packages-owned`) or by hand in the terminal, which only an owner can open. What a user installed, any profile that may use the store can remove | Apps are there for every profile, and a child should not take away the parent's. What was installed from the store before this is counted as a user's |
| **Check for updates** also asks Flathub, as the profile (`flatpak remote-ls --user --updates`), but only when the profile has apps from there. **Install** updates them after Albatross and Debian (`flatpak update --user`), and then removes what no app needs any more (`--unused`). With only Flathub to update no password is asked: the apps are the profile's own | Apps from Flathub were never updated and kept their old holes (later.md). One button for all of it. Flathub's apps are in the profile's own folder, so nothing runs as administrator |
| How far Flathub has come is not shown as a number: Albatross and Debian are the first 80% of the bar, Flathub the rest | `flatpak update` does not say it in a way that can be read. The own helper (`albatross-flatpak`) only installs |
| After every installed update, `apt-get autoremove --purge` takes away what nothing needs any more, among it old versions of Linux, 300–400 MB each | Nothing did, so the disk filled over the years. apt keeps the Linux that runs and the one before it, and never takes what was installed by name. **What it takes on the stick has not been looked at:** `distro/vm/space.sh` shows it |
| The keyboard on the screen has a row above the keys with **Copy**, **Paste** and **On Deck**, for a field in Albatross's own window: Paste when something has been copied, Copy and On Deck when something is chosen. The search box has Copy and Paste. Up from the keys reaches the row with a controller. There is no Cut: ⌫ takes away what is chosen. The row is only there when one of them is | The developer's design (later.md). A row never covers the text and needs no menu that has to go away. Without anything to show the row takes no room, so the keyboard stays low over the home screen |
| While the keyboard is shown for a field, the field keeps what is chosen also when the keyboard has the keys (`persistentSelection`), and gets its own way back afterwards | Walked with the arrows, the field loses the keys, and Qt would forget what was chosen: Copy and ⌫ would then have nothing |
| In Wayland, Albatross keeps what another program copied, when it sees it: text, formatted text and pictures up to 16 MB, only in memory. When that program closes and nothing is copied any more, Albatross offers it instead. Not what a password manager marks as secret (`x-kde-passwordManagerHint`) | Albatross closes apps by itself (the three that stay open), and in Wayland what was copied went with them. Qt's clipboard holds it: no new library. **The limit:** Wayland tells only the program that has the keys what is copied, so Albatross sees it only when it has the keys after the copying, as when the fourth app is opened from the home screen. Copied and closed while another program had the keys, it is still lost. (From 2026-12-25 through `wlr-data-control`, which sees everything, and this is only where that cannot be.) |
| Not done yet: **choosing text with touch and a controller** | Qt Quick chooses with the mouse, a finger only moves the cursor. In later.md |
| X and Y in games that use SDL (later.md, 2026-12-24) is taken away from later.md | The developer judged it solved (2026-12-25). Nothing was changed in Albatross for it |

## 2026-12-25: Apps that sleep, several documents, swap in compressed memory, earlyoom, and pictures for Apps, Inks and Cells

Changes 2026-12-17 ("The three apps used last stay open"): still three open, but the list shows more, as on a phone.

| Decision | Reason |
|---|---|
| The **three** apps used last are still open. One that is closed because a fourth was opened is **asleep**: it keeps its card in the list of open apps, which looks the same as the others, and choosing it opens it again. At most **six** apps in the list, open and asleep together; the one used longest ago goes first. **Close** under a card that is asleep takes it out of the list. An app closed on purpose (the albatross held, or Close) does not sleep | The developer's choice: it feels as if many apps are open, which suits a computer that can hold more too, while an old one still has only three in memory. Nobody has to think about the limit |
| An app of Albatross's own is opened again with what it was opened with (the document, the folder, the topic) and its picture in the list is kept, a few hundred kilobytes at most. Not where it had come to after that: the folder walked to, the scroll, what the terminal showed | Its state is in memory, which is what is given back. The document was written when it went to sleep |
| A window of another program sleeps only when Albatross knows how to open it again: Firefox, Cloud games, and apps from Flathub and Debian whose window goes by their name. **Firefox opens its tabs again by itself** (`"StartPage": "previous-session"` in its policies, already set). Other programs start as new; what they keep is their own business, as before | Albatross cannot see inside another program. A window that it cannot open again would be a card that does nothing |
| What is asleep is kept only while Albatross runs, and is gone after signing out | Little to gain from more, and nothing to write |
| **Swap in compressed memory** (`systemd-zram-generator`, `distro/package/zram.conf`): as large as the memory unpacked, packed with zstd, before any swap on the disk. A generator at start, no program that runs | Probably the largest gain with 2 GB and Firefox (later.md). It never writes memory to the disk, which suits encrypted profiles. Not measured |
| **earlyoom** (`distro/package/earlyoom.conf`): when under 10 % of the memory and 10 % of the swap is left, it ends the largest program at once. **Never** Albatross, labwc, greetd or Xwayland (`--avoid`); a tab of Firefox first (`--prefer`, its processes `Web Content` and `Isolated Web Co`), which only loses that tab. No reports to the journal | Linux steps in only when nothing at all is left, and with swap in memory the computer can stand still for minutes before that. A low `oom_score_adj` for Albatross was planned (2026-12-17), but it is passed on to every program Albatross starts, so Firefox would be just as protected, and only an administrator can set it lower. earlyoom tells them apart by name. About 1 MB of memory. Not measured |
| "Only the number of apps is limited" (2026-12-17) still holds for what Albatross does. earlyoom is only there for when the memory is nearly gone | Albatross itself still does not look at free memory |
| Apps in the ring has the developer's own picture (`images/apps/apps.png`): the word Apps over a download arrow on a rounded square, as PNG of 256 × 256 pixels with a clear edge. The topic Apps in Settings and its block App stores have it too; apps without a picture of their own keep `software.svg`. The block **Installed apps** has no picture and is Granite (`Theme.granite`, #829BB8), while each app in it keeps its white box; the note when nothing is installed is written in the dark text colour, as the grey is too faint on Granite. **Inks** and **Cells** have the developer's pictures in the same way (`inks.png`, .doc in white on blue; `cells.png`, .xls in white on green), in the ring, at the top of the app and on Open in Files and folders. Files of those kinds, in lists and among the recent documents, have a page with lines and a sheet with cells, drawn after an earlier picture of the developer's without its mark (`documents.svg`, `cells.svg`), and `inks.svg` is no longer used | The developer's pictures. The mark cannot be read at the 20–40 pixels of a list, and the file's own name says what kind it is. The square fits inside the round icon in the ring without its corners showing. About 80 KB on the disk and 256 KB in memory once shown, as Files and folders and Squid |
| The rings on the home screen go round the same apps as the list of open apps shows, those asleep too (`listedApps` in `Main.qml`). Only the open ones count for sound | Tried on the stick: the list showed six apps and the home screen rings round two. What the user sees as open must be the same in both places |
| **Several documents and spreadsheets are open at once.** Each is an app of its own in the list (`inks:3`, `cells:4`), by its name, with the icon of Inks or Cells, and counts as one of the three open; Inks and Cells have a ring while one of theirs is open or asleep. Opening a file that is open already goes to it; Inks without a file goes to the one used last, and **New** always makes another. A document asleep is written first and wakes with its file, also after it was renamed; one that was never written does not sleep. Closing one opened in Files and folders goes back there, otherwise home | The developer's wish (2026-12-25), found on the stick. Changes 2026-12-17 ("one view of each"). A document is cheap to wake, since it is written to its file, so the three in memory are kept |
| The views of the documents still live in Diggy (`FileManager.qml`), each in its own slot, made with `createObject` and taken away when it is closed; Diggy is there while it or one of its documents is open. Only the one shown is seen and takes the keys, and Ctrl+S saves only that one. A file from a cloud drive is sent back when its own document closes | Diggy has the folders, the cloud drives and the way back to them; nothing of that is written twice. Not measured: the memory of several documents at once |

Not tried on Linux: the swap in compressed memory, earlyoom's settings, a sleeping Firefox opened again with its tabs, and an app from Flathub or Debian found by its window. To try on the stick: `swapon --show` shows `/dev/zram0`; `systemctl status earlyoom` shows the arguments; several heavy pages in Firefox until earlyoom ends a tab, and Albatross stays. Not done: telling the user when earlyoom ended something, and settings such as `vm.swappiness`, which wait for the measuring.

## 2026-12-25: The serial number, networks for restricted profiles, and hardened root programs

| Decision | Reason |
|---|---|
| The serial number under About is asked of **systemd-hostnamed** (`GetHardwareSerial`, over the system bus), which a polkit rule allows for a profile at the computer, not a restricted one. `serial.conf`, which let every program read `/sys/class/dmi/id/product_serial`, is gone, and the package closes the file again when it is installed | The file was readable by every program, Flathub apps too (Flatpak shows `/sys/class` inside the sandbox): a number that follows the computer everywhere, against principle 3. Flathub apps cannot reach hostnamed, as they get no system bus. No new dependency: Qt D-Bus is linked already. **Not tried on Linux:** the name of the polkit action (`org.freedesktop.hostname1.get-hardware-serial`) and that hostnamed answers |
| A **restricted** profile may look for networks and connect to the saved ones, but not add, change or remove one (only `network-control` and `wifi.scan`; `settings.modify.system` is for the others). Choosing a new network then says "This profile can only use saved networks. Ask an owner to add this one." without asking for a password. The role's description says so | With `settings.modify.system` a restricted profile could change any saved network for every profile, such as its DNS. A network of its own (`nmcli … private yes`) would need a place to keep its password for it, which Albatross does not have |
| `profiles`, `albatross-keys` and `albatross-pad` are built with Debian's protections: `-D_FORTIFY_SOURCE=3 -fstack-protector-strong -fstack-clash-protection` and `-Wl,-z,relro -Wl,-z,now` | They run as administrator or read every keyboard, and cpack does not add `dpkg-buildflags` as `dpkg-buildpackage` does. Built only on Linux: **the first build on GitHub shows whether the flags work** |

## 2026-12-25: Settings, Squid: bubbles, two columns, and a window that turns a chat on

| Decision | Reason |
|---|---|
| The picture at the top of Settings, Squid moves: speech bubbles go between the chats' icons (four to the left, three to the right) and the squid, a message in the chat's colour and a white answer back ("How are you?", "👍", "See you there" …). The one that gets a bubble nods. The heading **Albatross Squid** over it is gone (`SquidBanner.qml`) | The developer's wish: it shows at a glance that the chats meet in one place. Drawn in QML, and moving only while the page is shown: one bubble every 1.5 seconds, at most two at a time. Changes 2026-12-23 |
| The chats' switches are in two columns. Left and Right go along a row, Up and Down between the rows; Left from the first column goes to the topics | The developer's wish: the chats are seen together |
| Turning a chat on opens a window (`ChatSheet.qml`): what it is, and under **Privacy** what the company behind it collects, then **Turn on** (a web page: then "… now has a tab in Squid. Sign in there.") or, for WhatsApp in Albatross's own view, **Next** to link it with the phone's QR code in the same window, and last **OK**. Nothing is turned on if it is cancelled on the way. While it links, the WhatsApp helper runs also when Squid is closed and WhatsApp's notices are off (`WhatsApp.held`) | One step at a time, and said before anything is contacted (principle 3). Squid's own **Link WhatsApp** stays, for a link that the phone has ended |
| The switch **Show new messages on the home screen** is gone from Settings, Squid. A chat that is on with its notices on in Settings, Notices stays connected, to count new messages and tell about them; with them off it connects only while Squid is open. A line under the table in Notices says it costs memory (`keep` in `ServiceTabs.qml`, `Notices.allowed`) | The developer's wish: the two did the same, and notices belong in one place. Changes 2026-12-12 and "on by default" (the notices are on by default) |
| Turning WhatsApp off unlinks it, after asking ("Turn off WhatsApp?"). The line "WhatsApp is linked to this computer." with **Unlink** is gone; the switch tells it | The developer's wish: the switch is enough. A WhatsApp that is off and still linked would only keep messages on the computer for nothing |

## 2026-12-25: New passwords by Debian's rules, a bar under them, and Security Center

| Decision | Reason |
|---|---|
| A new password (a new profile, the first one at the login screen, a changed one and one an owner gives another profile) has to pass **Debian's own rules for passwords**: libpwquality, set in `/etc/security/pwquality.conf` and `pwquality.conf.d/`, which its program `pwscore` checks (`libpwquality-tools`, with `cracklib-runtime` for its list of common words). The root helper `profiles` checks it before `chpasswd`, and Albatross asks the same before the next step, so that the reason comes at once. Debian's defaults ask for at least 8 characters and no common word or user name | The developer's rule: the policy for passwords comes from Debian where it has one, and Albatross makes up none of its own. An owner who wants stricter rules sets them in pwquality.conf, and Albatross follows. Changes the 4 characters of before (later.md, 3), which a stolen, encrypted disk did not stand long against |
| Where there is no `pwscore` (the stand-in on the Mac, or a computer without the package) only the old shortest length of 4 counts | Not a rule of Albatross's own, only what kept working before; the package depends on `libpwquality-tools`, so the installed Albatross always has it |
| A **bar** under the field for a new password (`PasswordMeter.qml`): three parts and a word, **Too weak** (red, with Debian's reason, such as "The password is shorter than 8 characters."), **Fair** (brown) or **Strong** (green). It asks `pwscore` when the typing has paused for 0.3 seconds, not at every key, and shows nothing where Debian cannot judge. Fair and Strong are pwscore's score under and over 50, as its manual puts it | As people know it from web pages. A program is started only when the typing pauses, and only while the field is shown. The password goes to `pwscore` on its standard input, never as an argument, where other programs could see it |
| How Debian judged a password when it was set, "fair" or "strong", is kept as a mark per profile in `/var/lib/albatross/password-quality/<user>`, readable by root and the group `sudo` (the owners) only. Never the password or anything made from it. A password set before, or outside Albatross, is "Not known" | Security Center needs it, and a password cannot be judged afterwards. Only owners see it, as they can already give any profile a new password |
| **Security Center**, the last topic in Settings, only for an owner who is logged in, on a light Snow background (`Theme.security`) and with its row in the topics in the same colour: how many things could be safer; a table of the profiles with their password (Strong, Fair, Not known), encryption (On, At next sign-in, Off) and code from the phone (On, Off); and the updates. A profile opens its window, to give it a new password or encrypt it; Updates goes to About. Searching for "security", "2fa" or "weak password" finds it | The developer's wish: one place for an overview of the security. Everything in it is already known to Albatross; nothing new is collected or fetched. The code from the phone is set up by each profile itself, as it is their phone. The lock after sleep and a firewall get rows when they exist (later.md, 2 and 6) |
| The topics in Settings get lower (down to 36 pixels from 48) when they would not all fit, as with Security Center at 720 pixels | Otherwise the last topic was cut off on a small screen; there is no scrolling in the list of topics |

Not tried on Linux: `pwscore` itself and Debian's messages, the marks in `/var/lib/albatross/password-quality`, and that an owner can read them through `profiles list`. The size of `libpwquality-tools` and `cracklib-runtime`, with its word list, is not measured. To try on the stick: a new profile with "abc12345" should be refused with Debian's reason, Security Center should show the new profile's password as Fair or Strong, and the older ones as Not known.

## 2026-12-25: Debian's packages before other sources, and a firewall

| Decision | Reason |
|---|---|
| **Debian's own packages always come from Debian** (`/etc/apt/preferences.d/albatross.pref`, from `distro/package/debian-first.pref`): priority 600 for packages whose origin is Debian (Debian itself, its security updates and its updates). Another apt source, such as Spotify's, keeps the default 500 and can no longer replace a Debian package with its own, however high its version. What only that source has is installed and updated from it as before. Backports are "Debian Backports" and are not raised | Programs that add their own apt source could replace any Debian package, `openssl` or `libc6` say, and Install upgraded from it as administrator: a source that was taken over, or a package built for another Debian, would have reached the whole computer (later.md, 4). Below 1000, so nothing installed is taken back to an older version by this. Nothing runs and nothing is fetched. It does not protect against the source's own programs, which are still trusted as administrator when installed |
| **A firewall** (`albatross-firewall.service`, rules in `/usr/share/albatross/firewall.nft`): what comes in from the network is refused unless this computer asked for it. Let in: answers to what it asked for, loopback, what the network needs to work (ICMP and ICMPv6 apart from ping, which finds the router and neighbours over IPv6) and the router's answer with an address (DHCP). What goes out is not touched. A table of its own (`inet albatross`), started early at boot and on at once when the package is installed; connections that are already up go on | Albatross itself waits for nothing, but programs added afterwards do: Spotify (port 57621), Steam, KDE Connect. On an open network, at a café or a hotel, anyone on the same Wi-Fi could reach them, and a hole in one would let them in without the user doing anything (later.md, 6). Only the program `nft` from Debian's `nftables`: the rules are in Linux, nothing keeps running. Not ping, which only tells others that the computer is there. Its own table leaves any other rules on the computer as they were |
| **The trade-off:** also at home it stops what other computers start, such as Steam Remote Play to this computer, KDE Connect, finding printers and computers by name (mDNS) and games over the local network. Finding a speaker or a TV to play on, as Spotify does over mDNS, may stop too, since the answers come from another address than the question went to: not tried. Nothing to turn it off in Settings yet; a network to trust is in later.md (26) | The developer chose the rule as it stands. The family uses none of those today, and it is easier to let something in when it is missed than to know what was let in |
| Security Center has a row for the firewall: **Refused** (on), **Let in** (off, which counts as a thing that could be safer) or not known. It asks systemd over D-Bus whether the service is active, each time the page is shown (`Machine.firewall()`), so no program is started | An owner should see at a glance if it has been turned off. Reading a unit's state over D-Bus is allowed for everybody, so no new polkit rule |

Not tried on Linux: that `nft` takes the rules (`sudo nft -c -f /usr/share/albatross/firewall.nft`), that the network still works with Wi-Fi, IPv6 and DHCP, and that apt really takes Debian first (`apt-cache policy openssl`). To try on the stick: `systemctl status albatross-firewall`, `sudo nft list table inet albatross`, Security Center showing Refused, web pages, updates, Flathub and WhatsApp working as before; from another computer, `nc -vz <address> 57621` with Spotify running should time out. The size of `nftables` is not measured.

## 2026-12-25: Updates by themselves, apps by their names, and Devices with the screen that locks

| Decision | Reason |
|---|---|
| A block **Update automatically** under Updates in About, with three boxes to tick: **Albatross and Debian** (together), **Firefox** and **Apps**. The first two are the same for the whole computer and only an owner changes them (`update automatic-set`, words on standard input, the owner checked by the group `sudo`; kept in `/var/lib/albatross/automatic`); others see them greyed. Apps is each profile's own (`Prefs.appsUpdate`). All three are ticked from the start | later.md, 1: the family never presses Install, so Linux and OpenSSL were never updated. Albatross and Debian hang together because a new Albatross needs Debian's packages as they are. Ticked from the start because the computer is for people who do not think of it |
| Albatross and Debian, and Firefox, are installed by **`albatross-automatic.timer`**, as administrator: a quarter of an hour after the computer started at the earliest, then once a day, at the lowest priority (`Nice=19`, `IOSchedulingClass=idle`, `CPUWeight=idle`, also for apt itself). The same steps as Install, with the same signature check. **Firefox only while it is closed**: else it is held (`apt-mark hold` for the time it takes, unless somebody held it already) and comes the next day. Nothing from the USB stick, where it would only fill the memory. What was installed is written to `/var/lib/albatross/automatic-done`, which About shows ("Updated by itself on 26 December: …") | A timer, not a program that keeps running. Under Firefox's feet an update makes it ask for a restart in the middle of what one does. A new Linux needs a restart, which is not done by itself: About tells, and the next start uses it |
| Firefox's question when it starts ("A new version is ready") now follows the Firefox box too; "Update web browser automatically" is gone, as the box takes its place | One place for it |
| **Apps** are updated by Albatross while it runs, for the profile: 15 minutes after it starts at the earliest, at most once a day, under `nice` (`Updater.updateApps()`). A notice names them: "Drawio", "Updated to its newest version.", or "Apps updated", "Drawio and GIMP." | Flathub's apps are each profile's own, so no administrator is needed. Nothing is shown while it works |
| **An app is called by its name**, not by where it comes from: in the table under Updates each app is a row of its own ("Drawio", "A new version of the app."), while installing it says "Updating Drawio", and afterwards "Drawio is updated." Only what the apps are built on, alone, is "Parts of your apps". Flathub is no longer named there | The developer's wish (2026-12-25), found with drawio: what matters is which app gets something new; that it comes from Flathub is secondary |
| **Controls is Devices**, with four large boxes, two and two, as App stores: **Mouse**, **Keyboard**, **Game controller** and **Screen** (`DeviceBoxes.qml`). Each shows how it is set without being opened: "Scrolls the usual way", the keyboard's flag and language ("🇸🇪 Swedish", "Also on the screen"), the connected controller's name, "Turns off after 2 minutes, Then it is locked". The game controller is greyed while none is connected, but opens, to pair one under Bluetooth. A box opens a window with its settings (`DeviceSheet.qml`), what was on the page before; Done or Esc closes it, and the keys are back on the box. The flags are emoji in `keyboards.js` | The developer's wish. Seeing the setting on the box saves a press. The search finds Mouse, Keyboard, Game controller and Screen, also by "keyboard layout" or "screen saver" |
| **The screen turns off when the computer is not used**, after 2 minutes from the start (1, 2, 5, 10 or 30 minutes, or Never, under Devices, Screen), and **the computer is locked** then, so that waking it asks for the password. `swayidle` tells Albatross (it prints "idle" and "resume", which `ScreenSleep` reads), and `wlopm` turns the screen off and on. A video that plays in Firefox keeps it on (idle-inhibit). Without a profile there is no password, and the screen only turns off | later.md, 2. Two small programs from Debian, 59 and 41 kB, through labwc's ext-idle-notify and wlr-output-power-management: no Wayland protocol written in Albatross. The lock before sleep (lid closed) was already there |

Not tried on Linux: the timer and `update automatic` as administrator (held Firefox, `apt-mark`, the low priority), that labwc tells swayidle and lets wlopm turn the screen off, and that a video in Firefox keeps the screen on. To try on the stick: `systemctl list-timers albatross-automatic`, `sudo systemctl start albatross-automatic` and then About, two minutes without touching it (the screen off, the lock on waking), and a video in Firefox for more than two minutes.

## 2026-12-25: Security Control, and the firewall run from it

| Decision | Reason |
|---|---|
| **Security Center is called Security Control** | The developer's wish: it is now where the firewall is run, not only looked at |
| **The firewall as a picture**: the internet and the network on the left, the firewall in the middle, this computer on the right, and two arrows across. **Outgoing**: all is let out, except the ports an owner has stopped. **Incoming**: all is stopped at the wall, except the ports an owner has let in, which go on to the computer as a thin green line. Turned off, the wall is grey and Incoming goes through in red, "All let in". Each arrow can be chosen, by pointer, touch, keyboard and gamepad, and opens a window to add a rule for that way | The developer's wish: to see what the firewall does, and to change it where it is shown. Stopping is the exception going out and letting in the exception coming in, as the firewall already was |
| **A rule** is a port (one, or two with a dash between), a protocol (TCP, UDP or both) and a name; coming in also **from where**: **the home network** (private addresses: 10/8, 172.16/12, 192.168/16, 169.254/16, and fe80::/10 and fc00::/7), chosen from the start, or anywhere. A port that is often used (`ports.js`: SSH, KDE Connect, Steam Remote Play, Spotify and others) gets its name and protocol suggested, which the owner can change. The rules are listed under the picture, each with Remove | A program that waits for others, such as an SSH server, Steam streaming to this computer or KDE Connect, needs its port let in. Most of them are for the home only, so the home network is the safe default; the internet then reaches the port only if the owner says so and the router lets it through |
| The rules are kept in **`/etc/albatross/firewall`**, one a line, readable by everybody, and changed only by **`/usr/libexec/albatross/firewall set`** through sudo, which lets only an owner through, takes the whole list on standard input and checks each rule (ports from 1 to 65535, the words it knows; at most 100). `firewall apply`, which `albatross-firewall.service` now runs, gives nft `firewall.nft` and the rules in one go, so that the firewall is never half loaded; a line in the file that is not right is left out. The names are never given to nft. Going out, a stopped port is refused (`reject`) rather than dropped, so that a program is told at once | Changing the firewall needs the administrator. Loaded in one go, nothing gets through while it is loaded anew |
| **Each change asks for the owner's password**, last, in a window of its own that says what is going to be done ("Let in SSH, TCP 22, from the home network", "Remove SSH, TCP 22", "Turn off the firewall") and stays open on a wrong password. The program reads it first on standard input and checks it with `profiles confirm`, as `update install` does. **Turning it on needs none** | The developer's question: without it, any program that runs as an owner could open the computer to the network with `sudo -n`, unseen. Turning it on only makes the computer safer |
| **A switch turns the firewall off**, which first asks, with a warning: "Other computers on the network, and on the internet if the router lets them, can then reach anything on this computer that waits for them." Turning it on does not ask. Off is remembered in `/var/lib/albatross/firewall-off`, so that an update of Albatross does not turn it on again (postinst) | The developer's wish: a switch, but with a warning. An owner who turned it off for a reason should not find it on again after an update |

Not tried on Linux: that nft takes the rules for the home network and for TCP and UDP together (`sudo /usr/libexec/albatross/firewall apply`, then `sudo nft list table inet albatross`), that the output chain does not stop anything else, and the sudo rules. To try in the VM: let in "SSH, TCP 22, from the home network" under Security Control, and `distro/vm/sync.sh` should reach it again.

## 2026-12-25: Softer changes, a clearer On, and Security Control's banner and privacy summary

| Decision | Reason |
|---|---|
| **Softer changes between windows**: an app or Settings fades in over a quarter of a second and grows a little (`Appearing.qml`, was a sixth); a new topic in Settings fades in; the lock screen fades in when the computer is locked and out when it is opened (the lock stays a moment after the password is right, but nothing can be done in it then, and the computer counts as open at once); Albatross comes softly out of black after the login screen, which ends in black. Nothing waits for an animation: keys and clicks go through the whole time | The developer's wish: a softer feeling, above all at login, locking and opening, and going into Settings. Fades cost little, also on an old computer |
| **On is clearer**: every switch in Settings is green with "On" or red with "Off", the knob moving softly (`OnOff.qml`, in `Toggle.qml` and the table of notices). The app stores under Apps show a green dot and On, a red dot and Off (Steam: Not installed), or grey while something is done or where it cannot be used | The developer's wish: a small round mark, green or red, seen at a glance |
| **Security Control begins with a banner** from edge to edge, as About does: an albatross over the sea (the developer's picture, `images/security-banner.jpg`, 1600 pixels wide, 236 kB), darker on the left, with **Security Control** in Pine (#E8C9A8) | The developer's wish |
| **Privacy summary**, the last block of Security Control: what is turned on for the profile that a company collects data through, with "<company> collects the following:" and the list, in the same words as where it was set up: chats (`chats.js`), email accounts, cloud drives, the app stores, Steam, Cloud games and the search suggestions (`collectors.js`, which the window of an app store now reads too). With nothing on it says so. Albatross's own connections are in `docs/privacy.md` and not repeated here | The developer's wish: one place for an overview of what one has let in. The lists for email accounts and cloud drives are new; they are kept short and say only what the service must have to work |

## 2026-12-25: Security Control as a list of what to do

| Decision | Reason |
|---|---|
| Security Control is, in this order: the banner, **Security overview** as a list of what to do, **Firewall** and **Privacy summary**. The blocks fill the width, as the banner does, and the page has the same background as the other topics (the light Snow, `Theme.security`, is gone) | The developer's wish: a clear list of actions, less scrolling, and no colour that sets the page apart |
| **Each row of the list** has a round mark in the colour of how it is (✓ green, ! amber, ✕ red, – grey where it cannot be known), what it is, how it is in a few words, and the way to it: **Profile encryption** ("1 of 3 profiles is encrypted"), **Strong passwords** and **Code from the phone**, each leading to the profiles under Profile; **Firewall**, with a box to tick, "Enabled" (unticking asks, warns and wants the password, as before; it replaces the switch in the Firewall block); **Updates**, "Recommended: turn on automatic updates" unless Albatross, Debian and Firefox update by themselves, leading to Update automatically in About (or to Updates when some are waiting); and **Encrypt storage**, which says that it comes with the installation and opens its window. The table of profiles is gone: the rows say the same counted, and the profiles are one press away | A row says what to do and leads there. Encrypting the whole disk cannot be done yet, so it is shown but not counted among what could be safer |
| The privacy summary is in **two columns** where there is room (640 pixels or more) | Less scrolling, now that the block is wide |


## 2026-12-25: Lighter in the background, and less to install

| Decision | Reason |
|---|---|
| **The sound of other programs is followed by one `pw-dump --monitor`**, which PipeWire tells of each change, instead of a new `pw-dump` every other second while another program is in front. Albatross reads its stream, merges what is told for each node and forgets a node that is gone; if it stops, it is started again after two seconds (`sound.cpp`) | In Firefox, which is nearly all the time, that was a program started 30 times a minute. Nothing in the strip or the ring changes for the user |
| **AppStream's data is read once into a small index** ("package, type, picture"), kept in the profile's cache (`~/.cache/albatross/appstream-index`, for root `/var/cache/albatross`), and made again only when the data is other or newer. **`packages list`** is kept in the same way until dpkg's status, the store's own list or the apps change (`packages`) | Each search in the Debian store unpacked tens of MB and read them with awk: seconds on an old processor. The answers are the same |
| **The check for a new Firefox runs at the lowest priority**, for the processor and the disk (`renice 19`, `ionice` idle), and **a minute after Firefox starts** instead of at once (`firefoxWait` in `Main.qml`) | It ran just as Firefox started, and competed with it |
| **When the memory is full and earlyoom ends a program, the profile it belonged to is told**: "A tab was closed to free memory. Reload it to get it back." for a tab of Firefox, "Closed to free memory, which was nearly full." for another program. earlyoom runs `/usr/libexec/albatross/ended`, which writes the number of the user and the program's name in `/run/albatross-earlyoom` (the newest 20); Albatross watches the folder and tells only of its own profile's programs (`ended.cpp`) | A tab or an app was just gone, with no word why. The folder can be read by every profile, so one profile could see the name of a program another profile lost; nothing more, and it is gone at restart |
| **Swap in memory: `vm.swappiness` 100 and `vm.page-cluster` 0** (`/usr/lib/sysctl.d/90-albatross-swap.conf`) | Usual for zram: taking a page back from compressed memory costs little, so it is used before files are dropped from the cache, and one page at a time. Not measured on the test computer |
| **The WhatsApp helper gets `GOMEMLIMIT=64MiB`**, unless one is set already (`courier.cpp`) | It runs all the time while WhatsApp's notices are on. A soft limit: Go collects its garbage sooner, and may still go past it for a long history or a big picture |
| **uBlock Origin from Debian** (`webext-ublock-origin-firefox`) is installed, and Firefox turns it on by itself (Debian's Firefox turns on what is in the system's folder for add-ons) | Ads take most of the processor on an old computer. Debian updates it with the rest. Its filter lists are fetched from their sites now and then: in privacy.md. How much memory it takes and saves is not measured |
| **`perl` is no longer needed**: profiles are removed with `userdel --remove`, and taken out of a group with `gpasswd --delete`, both from `passwd`, instead of `deluser` (`profiles.cpp`). `adduser` stays; it needs only `perl-base`, which every Debian has | `deluser --remove-home` needs all of perl. Perhaps 40–60 MB less, not measured |
| **`xfonts-base` is no longer installed** | Old fonts for X's own way of drawing text, which today's programs do not use; Xwayland has the two it must have built in. A few MB |
| **apt fetches AppStream's icons in one size, 64×64** (`/etc/apt/apt.conf.d/91albatross-icons`, installed with the package only), for pictures in the Debian store | Debian's `appstream` turns every size off, and only `apt-config-icons`, which it merely suggests, turns 48×48 and 64×64 on: the store had pictures only for what brought its own. The developer's choice (2026-12-25): about 7 MB packed for main, fetched again when it changes. Larger and hidpi sizes stay off |

Not tried on Linux: the real `pw-dump --monitor` stream, the index on Debian's real AppStream data, earlyoom's `-N` under its unit's limits, `userdel` on an encrypted profile, that uBlock Origin is on from the start in a new profile, and that the icons come (`ls /var/lib/swcatalog/icons/*/64x64 | head` after `sudo apt update`).

## 2026-12-25: Blocks at the side in Settings, and the firewall's rules as a table

| Decision | Reason |
|---|---|
| **The chosen topic in Settings opens at the side into its blocks** (Updates, Privacy and so on under About), lower and in smaller type than a topic. Pressed, the page moves softly to the block. The block in view is marked with a line in the accent colour: the one with the keyboard, the one chosen, or else the one at the top of what is in view. Up and Down go through the topics and the blocks of the chosen one; Right or Enter on a block goes to its first choice, and stays at the side when it has none. A page of one block lists none. The side moves when it does not all fit, keeping the chosen topic in view | The developer's wish: easier to find one's way on the long pages. The blocks are found on the page as it is shown, so a block that is hidden, such as Update automatically for a restricted profile, is not listed |
| **The firewall's rules are a table**: Name, Way (Incoming or Outgoing, with the arrow's head in its colour), Protocol, Port and From. **A heading sorts by its column**, up, then down, then as added; ports as numbers | To see at a glance what is let in, what is TCP, or what is on 22 or 443 |
| **Change, not Remove, on each rule**: it opens the rule in the same window as adding, with its way, port, protocol, from where and name to change, **Save**, and **Remove** (reddish) on the other side. Saving says in the password's window what it becomes and what it was ("Let in SSH, TCP 2222, from the home network (was TCP 22)") | As under Profile: one way into a rule, and taking it away is a step further in |
| **A chosen row sets its arrow going** in the picture: dots run along Incoming through the wall to the computer for a port let in, and along Outgoing from the computer to the wall, where a cross beats, for one stopped going out. The row itself is the one thing highlighted; Enter on it opens Change | Makes the way of a rule plain. The animation runs only while a row is chosen |
| **Security Control's page is a darker grey** (`Theme.controlPage`, #4a4d50), with the white cards on it, changing softly from the other topics' | The developer's wish. All that is on the page is on a card, so nothing is left to be read against the grey |

## 2026-12-25: The firewall drawn anew, storage encryption as a row, and a new folder picture

| Decision | Reason |
|---|---|
| **The firewall's picture follows the developer's sketch**: the internet as a circle on the left, the firewall as a block in the middle, the computer as a square on the right; **Incoming** goes across above, to the right, and **Outgoing** below, to the left, each as two arrows, one on each side of the wall, with its word in the middle of each. The words are coloured and underlined under the pointer as the links elsewhere, and the whole way is the choice. Past the wall it is said what gets through: Incoming fades with a red cross at the wall when all is stopped, and is green when some is let in; dashed and pale, the wall is off | Plainer, and it can be seen that the words are what to press |
| **The words Incoming and Outgoing** throughout: the windows are "New incoming rule" and "New outgoing rule", the window to change a rule chooses its **Direction**, Incoming or Outgoing, as does the table's column, and the password's window says "Incoming: let in SSH, TCP 22, from the home network" or "Outgoing: stop Email out (SMTP), TCP 25" | The developer's wish: the same two words in the picture, the table and the windows |
| **Encryption is told beside Storage's heading**, with no words under it, to scroll less: "Not encrypted" in red with **Set up**, which opens what it means and then **Encrypt disk**; "Encrypted" in green when the disk is. The switch under the pie is gone. Whether the disk is encrypted is read from the system: the device of the root folder, or one under it as with LVM, made by cryptsetup (`Storage.encrypted`). Security Control then shows the whole disk as encrypted, in green. Setting it up still cannot be finished: that comes with the installation | A switch said that it could be turned on and off at once, which it cannot. "Set up" rather than "Settings", as the row is in Settings already |
| **A new picture for Files and folders**: the light wooden folder (the developer's picture), on a dark circle at half opacity with a ring in Pine (#E8C9A8), without the background around it (`images/apps/folders.png`, 256 × 256, 48 kB) | The developer's wish |
| **The firewall's picture drawn out further**: the internet is a blue globe of Albatross's own (`Globe.qml`: the land as dots from a coarse table written from memory, white great circles as the network, drawn in a Canvas), which **turns slowly while a rule going out is chosen**, a turn in 40 seconds, about 30 pictures a second, and is drawn once otherwise. The computer is a screen in black and white with the Albatross mark. The wall is of faint red bricks | The developer's wish. The globe is drawn, not a picture: no picture from elsewhere, nothing to load, and it costs only while it turns |

## 2026-12-25: Bluetooth codes, trusted networks, and later.md's small security items

| Decision | Reason |
|---|---|
| **Bluetooth devices that show numbers can be paired** (later.md 5). A phone or a computer shows six numbers: the window shows them large, "Does <name> show the same numbers?", with **Yes, the same** (highlighted) and **No**. A keyboard that is to have numbers typed on it: "Type these numbers on <name>, then press Enter on it.", with **Cancel**. Old devices that ask for a PIN get 0000 once; an old keyboard gets six random numbers to type instead. Another PIN: "It asks for a PIN other than 0000." Closing the window while numbers wait gives the pairing up. The numbers are **never answered by themselves**: only "Accept pairing" and "Authorize service" are, as before | The numbers are what make sure that nobody nearby has come in between. All of it works with touch, keyboard and controller, as buttons |
| **bluetoothctl's agent is `DisplayYesNo`** (`bluetoothctl --agent DisplayYesNo`), not its default `KeyboardDisplay` | The computer then never has to have numbers typed on it, which would need a number pad that works with a controller. The cost: a device with a screen but no buttons (rare) pairs without numbers, as a controller does. If one asks anyway: "It asks for numbers to be typed on the computer, which Albatross cannot do yet." |
| **Trust this network** (later.md 26): under the saved Wi-Fi in use, for an owner, a switch with what it means ("Lets printers, computers and games on Home find and reach this computer. Only for a network you know, such as your own at home."). On asks for the owner's password in its own window (the firewall's); off asks for nothing. While the computer is on a trusted network, **what comes from that network is let in**, on every port: from the addresses on it, as the device's own routes say (not the router's way to the internet), and from IPv6's link addresses (fe80::/10), on that device only | Finding printers and computers by name (mDNS) and games over the local network work with nothing to know about ports. Only what is on the same network: a café's network has the same kind of addresses, so "private addresses" would not do. Elsewhere the firewall is as strict as before |
| A network is known by **NetworkManager's uuid of the saved network** (`/etc/albatross/trusted-networks`, `<uuid> <name>`, readable by all). **NetworkManager tells which network each device is on** through a dispatcher script (`/usr/lib/NetworkManager/dispatcher.d/50-albatross-firewall`), as a file a device in `/run/albatross-networks`, and applies the firewall again. `firewall trust` also asks `nmcli` once, for a network joined before Albatross was installed. `firewall apply` never asks NetworkManager | The firewall starts before NetworkManager (`Before=network-pre.target`): asking it then could wait for a NetworkManager that waits for the firewall. A network with the same name and password as the trusted one is trusted too; that is the same as NetworkManager joining it |
| **The lists for email accounts and cloud drives were checked** against each company's privacy policy (later.md 27): all four email services and Microsoft, Google and Dropbox keep device information as well as the network address ("Your device and network address"); the drives keep what is done with the files, and Dropbox whom they are shared with; **Yahoo looks at the mail from shops and companies for its ads** ("Which shops and companies email you, for its ads"), which the others say they do not; Proton cannot read the files or their names, but sees when files are added or changed and whom they are shared with, and keeps the network address for a short time. Each email service has its own list now (`Collectors.mail(service)`) | Sources: policies.google.com/privacy, microsoft.com/privacy/privacystatement (Outlook and OneDrive sections), apple.com/legal/privacy and support.apple.com/102651, legal.yahoo.com, dropbox.com/privacy, proton.me/legal/privacy and proton.me/drive/privacy-policy, read 2026-12-25 |
| **Security Control has a row for the screen lock**: "Locks when not used for 2 minutes", good up to 10 minutes, amber above and at Never ("Never locks by itself"); it leads to Devices, Screen (later.md 28) | A computer left open is the commonest way in at home |
| **Small fixes** (later.md 7–11): `profiles avatar` reads at most 256 KB + 1 byte as root before the size is checked; the login screen gets `ulimit -l 8192` as the session does; every `curl` that fetches updates or the ISO's Albatross has `--proto-redir =https` too; the GitHub Actions are pinned to commits, with the version in a comment, to be updated by hand; privacy.md says what fscrypt encrypts and what it does not | curl's `--proto` already covers redirects, but saying it again keeps it so if the line is changed. A tag can be moved by whoever owns the action |

Not tried on Linux: pairing a real phone and a real keyboard with `--agent DisplayYesNo`, the dispatcher script under NetworkManager (`ls /run/albatross-networks; cat /run/albatross-networks/*` after joining a network), and the rules (`sudo nft list table inet albatross` on a trusted network, then mDNS: `avahi-browse -a` if installed, or a printer found by name).

## 2026-12-25: The windows that ask for a password

| Decision | Reason |
|---|---|
| **The windows that ask for a password look the same** (`Sheet.paper`): warm paper (`Theme.paper`, a light Nordic Pine), the whole Albatross logo in Winter Night at the top in place of the title (`images/logo-light.svg`, made by `design/brand/make.py`), two soft hills of Nordic Pine along the bottom, drawn to the window's size inside its rounded corners, and a heading (`PasswordHeading.qml`): a lock in Pine Bark on a tile of Nordic Pine, "Enter your password" large in Winter Night, and under it what the password is for. The button that goes on is filled with Spruce Forest (`BarButton.strong`) | The developer's sketch, with the real logo and the hills kept. Flat colours only, as the brand asks of the interface |
| Where: changing the firewall and trusting a network, installing updates, Debian's packages, adding a profile (the owner's step), what is done to a profile (a new password for another, and the owner's step), changing one's own password, the code from the phone (on and off) and the disk's password. **Not the login screen or the locked screen**, which have their own look. In a window of several steps only the steps that ask for a password look so | The developer's wish |
| **An eye at the end of a password shows what is typed**, and hides it again (`Field.showable`): pressed with a pointer or a finger, or reached with Right from the end of the text and pressed with Enter, as with a controller; Left goes back to the text. It is hidden again when the window closes. Every password in Albatross has it but the login screen and the locked screen, also Wi-Fi's and an email account's | Easier to type a long password right, on a touch screen above all. Only one thing is highlighted: the eye gets the ring, the field loses it |

## 2026-12-25: All that is copied, and choosing text with touch and a controller

| Decision | Reason |
|---|---|
| **Albatross keeps all that is copied through the window manager** (later.md 25), on `wlr-data-control` (`shell/protocols`, `src/waylandclipboard.cpp`), as `wl-clip-persist` does: it sees each thing copied, in any program, keeps text, formatted text, a picture and files copied (`text/uri-list`), up to 16 MB, only in memory, and offers it when the program it came from has closed. Not what a password manager marks as secret. In a thread of its own with a Wayland connection of its own; where the window manager does not have the protocol, the old way is kept (only what Albatross sees when it has the keys) | The old limit: copied and closed while another program had the keys, it was lost. labwc has the protocol, and the thread needs no new library. A program that does not hand over what it copied within a second is not waited for |
| **What Albatross copies itself, as in Inks, it offers the same way at once**, beside Qt's own offer | Copy in Inks did not reach Firefox. Qt offers what is copied through the window, which the window manager may refuse, for one, when it does not take the moment of the press as the latest. The window manager does not ask that of `wlr-data-control`. The keeper's own thread hands it over, so a paste in Albatross of its own copy waits on nobody |
| **Copy and Paste on the keyboard over another program**, as Firefox: as **Ctrl+C and Ctrl+V**, pressed on Albatross's own small keyboard (`virtual-keyboard`, which already had erase and Enter). Copy is always there, Paste once something is copied, in any program (`Typing.copied`, told by the keeper). No On Deck or Select there | The developer missed them in Firefox. What is chosen in another program is not told to Albatross (GTK 3, as Firefox, does not say it), so Copy cannot come only when something is chosen. Ctrl+C and Ctrl+V work in nearly every program and keep formatting and pictures, which typing the text in would not. Not in a terminal, where pasting is Ctrl+Shift+V |
| **Select on the keyboard on the screen** (later.md 24), last in the row above the keys when there is writing that is not a password: pressed, it is filled, and the arrows choose, as Shift and the arrows do; in a field of one line Up and Down choose to its start and end. Enter on it again, Esc or Copy ends it, and the highlight then goes to Copy | For a controller, with which there is no Shift. The highlight stays on Select while choosing, so only one thing is highlighted |
| **A double tap on writing chooses the word** (`Typing.doubleTapped`), with **two handles** at its ends, drops in the accent colour, dragged to choose more or less, and **Copy** above it when the keyboard on the screen is not there (`ChoiceHandles.qml`). A tap beside them puts them away; nothing chosen, they are gone. Also in writing that cannot be changed, such as a mail being read. Never in a password | Qt Quick chooses with the mouse, while a finger only moved the cursor, and Qt has no handles of its own outside its own keyboard. A double tap is as a phone does it |

Tried on the test computer by the developer: copied in Inks, pasted in Firefox and in drawio. Not tried on Linux: Copy and Paste on the keyboard over Firefox, a thing copied in a program that is then closed (`wl-copy hello`, close the terminal, paste in Albatross), and the double tap on a real touch screen.


## 2026-12-26: Told in the corner what was added, "new" in twenty languages, and the right icon in the list of open apps

| Decision | Reason |
|---|---|
| **A notice in the corner when an app store, an email account, a cloud drive or a chat is added or removed**: the name as the title, and "Added to Apps." / "Removed from Apps.", "Added to Emails.", "Added to Files and folders.", "Added to Squid." and so on. Steam already had its own ("Steam is ready.") | The developer's wish: it is said where it went. Always shown, since it comes from what the user just did |
| **An icon that has been added and not opened yet sends out the word "new"**, one word after another as the notes leave an app that plays, in twenty languages (New, 新, नया, Nuevo, جديد, Nouveau, নতুন, Novo, Новый, Baru, نیا, Neu, 新しい, New in Nigerian Pidgin, חדש, नवीन, Mới, కొత్త, Sabo, Yeni), each in one of Albatross's six colours chosen at random, with an edge that keeps it readable on any picture (`NewWords.qml`). Only after a download (Flathub or Debian) or after an app store is turned on; on Apps, on the small icon of the store or app, and on a group that has one. Opened once, from wherever, it stops (`Prefs.newApps`) | The developer's wish. Twenty steps a second only while something is new and the home screen is seen, as the notes |
| **The scripts that Poppins has no letters for come from Noto**, cut down to the letters of those words (`shell/fonts/AlbatrossNew-*.ttf`, six files, 25 KB in all, SIL Open Font License in `fonts/OFL-Noto.txt`), renamed "Albatross New …", as the licence asks of a changed font | Debian's own fonts for Chinese, Japanese, Arabic and the others weigh tens of MB. Hindi and Marathi are in Poppins already |
| **The list of open apps shows a downloaded app's own picture**, as the ring does, not the old Apps picture. A window is known by its app's id, a part of it (`steam`, `drawio`) or the app's name | drawio showed the Apps picture |

Not tried on Linux: the words on the real home screen, and drawio's window in the list of open apps.

## 2026-12-26: The firewall's switch by its heading, and connecting to Wi-Fi as a picture

| Decision | Reason |
|---|---|
| **The firewall is turned on and off by a switch beside its heading** in Security Control (`OnOffSwitch.qml`, the green or red `OnOff` that can be chosen on its own). Off asks first and needs the password, on does not, as before. **Off greys out the picture and the rules**, which cannot be chosen then | The developer's wish: the switch is where the firewall is, and greyed out it is clear at a glance that the rules do nothing while it is off |
| **The firewall's row in Security overview only tells how it is** ("On: what comes in unasked is stopped", "Off: everything that comes in is let in") with **Firewall ›**, which goes down to the switch, as the other rows lead to their place. The box that turned it off there is gone | The overview is a list of what to do, each row leading to where it is done |
| **Wi-Fi asks for a password in a window** over the list, with Cancel and Connect, and then **shows connecting on a page of its own** (`WifiPicture.qml`): this computer on the left, as in the firewall's picture (`ComputerPicture.qml`, shared), the network as a disc with the waves of Wi-Fi on the right, and dots running between them while the waves light up one after another. Connected, the line turns green with a tick; failed, a red cross and why, with **Back** and **Try again**, which asks for the password again | The developer's wish, in the manner of the firewall's picture: one sees that something is happening, and what came of it |
| **Connected, an owner can trust the network on that page**, with the same switch and words as under the network in use in the list, and goes back with **OK**. The switch shows once the network is saved and in use. `Wifi.joined(name, ok)` tells the page how the try went | Trusting is decided when one has just connected, not looked for afterwards; the list still has the switch, to change it later |

Not tried on Linux: the page with a real `nmcli`, how long it shows connecting, and that the network is known in use soon enough for the switch to show.

## 2026-12-26: A queue for apps being added, and faults from the test computer done

| Decision | Reason |
|---|---|
| **An app chosen while another is being added waits in a queue** (later.md 31), one for Flathub (`Flathub.queued`) and one for Debian's store (`Packages.queued`), and is added by itself when the one before is ready or has failed. Its button in the store says **Queued**; under the pointer or the keyboard it becomes a reddish **Cancel**, which takes it out of the queue. On the home screen it is a faint icon without a circle, and by the bird it says "Queued: Paint". Steam in Settings says Queued too | Before, the second app did nothing and nothing was said |
| **Debian's queue is installed with the password already given**: one chosen while something of Debian's is being done is queued without asking. The password is kept in Albatross's memory only until the queue is empty, and written over then. If it was not taken (nothing had begun), the queue is given up, and each app in it is told as not added | Asked for once, as the developer suggested. Kept no longer than the queue needs it |
| Removing is not queued: it still waits until nothing is being added | Removing is done in Settings, one at a time, and is short |
| **Enter, Copy and Paste on the keyboard over other programs** (later.md 30, done in 0.8.2.9) tried by the developer on the test computer: they work, and the session no longer ends | |
| **Bluetooth after start** (later.md 32) works on the test computer, by the developer; nothing was changed in Albatross for it | |

Not tried on Linux: the queue with real `flatpak` and Debian's `packages` program.


## 2026-12-26: Touch keyboard, one switch

| Decision | Reason |
|---|---|
| **Touch keyboard is one switch** (`TouchKeyboardToggle.qml`): a tile of light wood with a finger on it, a line, "Touch keyboard" and a switch, green with the knob to the right when on, red when off, without words. It takes the place of "Keyboard on the screen" and of **Auto**: on, the keyboard comes by itself where there is something to write, in the search, in Albatross's fields and over other programs | The developer's design. Two switches for one thing were one too many |
| **It is turned on only in Settings, Devices, Keyboard**, and the same switch, small, is on the keyboard where Auto was (beside Space, or in the top right corner on a screen higher than wide). There it turns the keyboard off, and a notice says where it is turned on again: "Turned off. Turn it on again in Settings, Devices, Keyboard." The sign-in and lock screens have no such switch, as before | One way to turn it on. Off where one sees that it is not wanted |
| **The button for the keyboard by the albatross while searching is gone**, and the buttons by the bird no longer move aside for it. With Touch keyboard on, the search has the keyboard at once, and a press on the search box brings it back after Esc | It came by itself anyway |
| In the window of the keyboard in Settings, Touch keyboard comes first with what it does, then **a clear line**, then the keyboard's language | The two have nothing to do with each other |

This replaces the earlier rows about Auto (beside Space, in the corner, its notice) and about the button above the half circle.

## 2026-12-27: An external screen: mirrored at first, or one, or extended

| Decision | Reason |
|---|---|
| **A screen that is connected shows the same as the built-in one**, at once, also on the login screen, and **a notice says so**: "New external screen", with the screen's name and "Press here for other choices", which opens Settings, Display. Connected again later, it is mirrored again | labwc put it beside the other, black, with only the pointer on it (tried on the test computer). The developer's wish |
| **Settings has a topic of its own, Display**, after Devices, with what is connected and four choices: **Mirror screens**, **Only external screen**, **Only primary screen** and **Extend**. As the buttons of a choice elsewhere in Settings (`Options`), not a drop-down list | Albatross has no drop-down list; one design for choosing one of several |
| **The primary screen is the built-in one** (`eDP`, `LVDS`, `DSI`), else the first by name. Mirrored, the external one lies over it, scaled so that all of it is seen, in the middle; with another shape there is a dark edge | labwc does not mirror. Laying them over each other costs nothing, where copying the picture (as `wl-mirror`) would cost all the time |
| **Albatross sets the screens up itself**, through the protocol `wlr-output-management` (`src/screens.cpp`, `src/waylandscreens.cpp`), which labwc has | No new package: `wlr-randr` would do the same from outside, and nothing would tell Albatross when a screen comes |
| **With the lid closed the built-in screen is off** while another is connected, whatever was chosen. Read from `/proc/acpi/button/lid` every 2 seconds, only while another screen is connected | Debian lets the computer stay awake with the lid closed when a screen is connected, but labwc would keep drawing on the closed one, maybe with Albatross on it |
| **Extended, the external screen is put beside the primary one in a picture of the two**, on one of four sides, in the middle of it: dragged with the mouse or a finger it lands on the nearest side; with keys or a controller, Enter takes it, the arrows move it and Enter puts it down. **While it has the keys, each real screen shows "Primary" or "External" in its upper right corner** (`ScreenNameWindow.qml`) | The developer's design. Four sides rather than any place, so that keys and a controller can do all of it |
| **Switch screen, under Close in the list of open apps**, moves the app to the other screen and shows it there; each card says which screen it is on. Another program's window is moved by labwc's `MoveToOutput`, through F21 to F24 in `rc.xml`, pressed on Albatross's own small keyboard (`virtual-keyboard`): the protocol for taskbars can say which screen a window is to fill, but labwc 0.8.3 does not heed it. An app of Albatross's own went with the whole of Albatross, one window, until each app got a window of its own (2026-12-29, "Each app in a window of its own") | A window per app was thought to cost too much memory and rebuilding; built with the screens extended only, it costs nothing with one screen |
| **Extended, each screen has its own strip** over the window on top there (`WindowStrip.output`, `OtherWindows.frontOn`), and the screen Albatross is not on has the background picture (`BackdropWindow.qml`), drawn at the size of that screen | Without the strip a program on the other screen could not be closed with the albatross. Without the background it is black |
| **The strip, the keyboard on the screen and the notices over other programs are on the screen Albatross is on**, and made anew when it moves. Since 2026-12-29 the keyboard and the notices are on the screen of the program in front ("Each app in a window of its own") | A screen that is turned off takes its panels with it |

| **The screen in the computer is called Built-in**, not Primary. Replaced on 2026-12-29 by "Home screen" and the other screen's own name ("The screens as pictures") | The developer's wish (2026-12-27): it says which screen it is, where "primary" says nothing to most |

Tried on the test computer (2026-12-27): the mirror when connected, Extend with the arrangement, Only built-in and Only external work. Two faults: Firefox moved to the external screen lost its strip, and Settings moved there left the built-in screen black. Lines beginning "Screens:" in the journal now tell which screen each window, strip and background is on.

Not tried on Linux before that: any of it. On the test computer with a screen on HDMI: the mirror when it is connected and when Albatross starts with it, the four choices, the lid, the names in the corners, Switch screen with Firefox and with Albatross, and the strip on the other screen.

## 2026-12-27: A softer look, as the developer's design "Nordic Frost"

| Decision | Reason |
|---|---|
| **Cards and dialogs have corners of 18 and a soft shadow** (`Theme.cardRadius`, `Shadow.qml`), boxes to write in corners of 14 (`Theme.fieldRadius`). Buttons stay wholly round at the ends | The developer's design: rounder and lighter, in the same colours |
| **The shadow is one small picture**, 112 × 112 pixels and about 50 KB once shown, stretched under every card (`BorderImage`, made by `design/brand/shadow.py`), **on every computer**. Not a graphics effect | It looks the same, also without a graphics card. A shadow drawn by an effect keeps a copy of each card in memory, and Settings has some ten cards |
| **No live blur.** The glass in the design lies over the still background picture, and `Frost` already makes that once, on every computer | Live blur works only with a graphics card and costs all the time; over a still picture it shows nothing more |
| **The one thing to do in a dialog (`primary`) is filled in Spruce Forest**, not dark grey; it is darker under the pointer. Colours change in 200 ms (`Theme.quick`) | As "Next" and "Check for updates" in the design |
| **The colours, the glass on the home screen and the windows stay as they are.** The design's colours are close to the six of Albatross and are not taken over; its glass at 30 % and the minimize, maximize and close buttons are left out | The colours' contrasts are measured in `design/brand/README.md`. Dark writing cannot be read on glass that thin on every picture, and the albatross button is the one way back, in windows that fill the screen |

Step 2, the same day:

| Decision | Reason |
|---|---|
| **The chosen topic in Settings is filled in Spruce Forest**, round at the ends, with white writing; the keyboard's ring lies around it | The developer's design. The ring outside, because Aurora Green on Spruce Forest cannot be seen |
| **The pictures at the top of About and Security Control are cards** with corners of 18, as wide as the cards under them. The corners are covered with the colour behind them (`CornerCaps.qml`), not cut with an effect | A picture cannot be cut round without an effect, which costs a copy in memory and does nothing without a graphics card |
| **The boxes of Add a profile have a round picture each, in a colour of its own**: a crown in Spruce Forest (Owner), a person in Granite (User), a shield in Pine Bark (Restricted user), a screen in grey (Kiosk). The window is 700 wide instead of 640 | The developer's design. One sees at once which is which |
| **The arrow beside a password is a round button** (`ArrowButton.qml`): Spruce Forest on the white card of the login screen, light glass with a white rim on the lock screen, where the field is also larger | The developer's design |
| **The volume button on the home screen is Spruce Forest with a white loudspeaker while plus, minus and the line are out**; the circle on the line is Winter Night. The strip over other programs has the loudspeaker between minus and the line | The developer's design. It shows what the plus and minus belong to |
| **The buttons in the arc over the half circle (the volume, Settings, the network, the battery, power) and plus, minus and Off are of dark glass**: Winter Night at 40 % over the frosted picture, a white rim and white signs (`images/light/`). This replaces "the glass on the home screen stays as it is" above for these buttons; the icons of the ring are as before | The developer's wish (2026-12-27), after seeing the light grey glass in the virtual machine: "as in the pictures". The glass darkens what is behind it, so white can be read on every picture, also on snow |
| **Settings has no search field yet**, though the design has one | It is a function of its own, not a look; it is decided separately |

## 2026-12-28: Alt+Tab shows the list of open apps

| Decision | Reason |
|---|---|
| **Alt+Tab shows Albatross's list of open apps**, also over another program, on the app used before; each further Alt+Tab goes to the next card, and letting go of Alt goes there. labwc takes the keys and runs `/usr/libexec/albatross/switch` (`rc.xml`), which writes the time in a small file that Albatross watches (`src/switchkey.cpp`). labwc's own switcher is no longer used | The developer's wish, from the test computer. As on other computers. Only that these two keys were pressed reaches Albatross; the helper that reads the keyboards (`system/keys.c`) still says nothing but Esc |

**The strip on each extended screen** was worked out once, when it was made, and never again: the window list was only read in its binding, not used, and may be left out when the QML is compiled. Now it is used in the answer (`WindowStrip.qml`). Found from the "Screens:" lines in the journal on the test computer (2026-12-28): Firefox was on HDMI-A-1, and no strip was ever shown or hidden.

In 0.8.3.4 the strip followed Firefox (tried on the test computer, 2026-12-28), but **the background and the strip made for one screen could end on the other**: "strip made for eDP-1 on HDMI-A-1", and a background of the built-in screen's size on HDMI-A-1 behind Albatross, which left the built-in screen black. They were given their screen but kept the position 0,0, and Qt gives a window whose size changes to the screen its middle lies on: the one in the top left corner. Now each is placed where its screen lies (`virtualX`, `virtualY` in `Main.qml`), and the journal says where they go ("moved to"). Tried in 0.8.3.4.5 (2026-12-28): the built-in screen keeps its background when Settings is moved. But the external screen's strip went to the built-in one as the screens moved apart ("strip for HDMI-A-1 moved to eDP-1 at 0,0"), and never came back, so Firefox there had none; the white "Web" window was most likely that strip. Now **the strips and backgrounds are made anew whenever a screen moves or changes size** (`screenPlaces` in `Main.qml`), and one that still ends on another screen than its own is made anew, at most three times until the screens change again, so that it cannot go on and on. The journal says so ("made anew"). Not yet tried on the test computer.

In 0.8.3.4.6 (tried 2026-12-29) the strip stayed on the external screen and showed over Firefox there, but **the built-in screen had none**: every window there was "on no screen" in the journal. The window manager tells which screen a window is on once for each time the program has bound that screen, and Qt binds every screen too; Albatross knows only the names of the screens it bound itself, and when Qt's came last the window had no screen. Which comes last depends on the order the screens were bound, so it struck the screen that was there from the start. Now only Albatross's own count, and a window is on the last screen it came to whose name is known (`waylandwindows.cpp`). Not yet tried on the test computer.

**The lock with the screens extended** (tried 2026-12-29): the built-in screen still showed the open window, the external one was black, and the password could be written though its field was not seen. The lock's windows had the same fault as the strips, the position 0,0, so Qt could put both on one screen; and the one with the password was the first screen in Qt's list, not the home screen. Now each lock window is placed where its screen lies, and the password is on the home screen: the built-in one, else the one Albatross is on (`homeScreenName` in `Main.qml`); the other screen is dark. Not yet tried on the test computer.

**Alt+Tab held down goes one step at a time**, four a second at most: the key comes again many times a second while held, and the list flew past (tried on the test computer, 2026-12-28). A press sooner than a quarter of a second after the last is let go (`lastSwitchKey` in `Main.qml`).

## 2026-12-28: Settings in a window of its own, to try

To try what every app in a window of its own would be like (later.md, 38), **Settings can open in a window of its own**, behind a switch that is off from the start: the file `~/.config/albatross/settings-window`, or `ALBATROSS_SETTINGS_WINDOW=1`, when Albatross starts (`OtherWindows.settingsApart`, `SettingsWindow.qml`). The window is titled "Settings", over the whole screen like the main window, and the home screen stays where it is. Switch screen in the list of open apps moves only Settings (`OtherWindows.moveOwnToScreen`); the albatross button, Esc held and the controller's middle button work in it as in the main window. Albatross's main window is told from it by its title, "Albatross" (`waylandwindows.cpp`).

| What | Why |
|---|---|
| Behind a switch, off from the start | It is a try: the memory is measured with it on and off (`/usr/libexec/albatross/memory`), and nothing changes for anybody who has not turned it on |
| Not yet with it: the keyboard on the screen over Settings, and the list of open apps on Settings's screen (later.md, 36) | They belong to the main window; they come with 38 if the try is good |
| The window is made by a `Loader`, not an `Instantiator` | Qt 6.8 (Debian 13) makes an Instantiator's object anew each time its model is worked out again, also to the same number: opening Settings again made a second window, and the albatross of the first closed nothing. Found on GitHub, and again with Qt 6.8.3 on the Mac |

## 2026-12-29: Two screens at most

**Albatross supports two screens, no more**: the built-in one, or the one with the home screen, and one more. The developer's decision. It keeps Display, the list of open apps and the pictures for the screens (later.md, 43) simple: "Home screen" and the other screen's own name are always enough. What a third screen does when connected anyway is still to be decided, and is not built.

## 2026-12-29: The list of open apps as cards on glass

The developer's picture (`design/switcher-sketch.png`, later.md 40 until now). `Switcher.qml`:

| What | How |
| --- | --- |
| Behind | The screen blurred once as the list opens (`Frost`, as the power menu): the app on screen as it was just taken, otherwise the background picture. No graphics effects. |
| Pane | A large rounded pane of light glass with "Where do you want to go?". No Back, at the developer's wish: Esc, the gamepad's middle button again, or touching beside the cards goes back. |
| Cards | Light, with icon and name at the top and, with the screens extended, the screen as a grey label with its picture and name (since 2026-12-29: the home screen, or the other by its name). The picture under: the background for Home, the app as it was left, or its icon large on a white field. "You are here" is gone. The card with the highlight has a green border and a soft glow. |
| Buttons | Inside the card at the bottom: Switch screen (filled dark green, with a white screen) and Close (reddish). Side by side where a card is at least 300 wide, otherwise Close over Switch screen, as before. |
| Another program moved | The page Albatross shows behind it, such as "Web" behind Firefox, gives way to the home screen, so that it is not left alone on the first screen (seen on the stick, 2026-12-29). |
| Home | Had Switch screen, which moved Albatross; since each app has a window of its own (2026-12-29) the home screen stays where it is, and Home has neither Switch screen nor Close. |
| Keys | Down from a card goes to Close, as before; Left goes from Close to Switch screen beside it; Left and Right go on to the cards beside. |

Cards are 150 to 340 wide. `BarButton` got `symbol`, a plain picture before the text. Item 43 replaces the labels with the two screen pictures.

## 2026-12-29: The login screen's password field as the lock screen's

The developer's wish (later.md 41 until now). In `Login.qml` the password field and the field for the code are 56 high, as on the lock screen, and the arrow is the full 56 `ArrowButton`. The arrow is of glass as on the lock screen, with a white rim and a white arrow (the developer, 2026-12-29: "it should look like Locked"): on the light card of the sign-in the glass is darkened, as light glass would not show there. `ArrowButton` is no longer ever filled green.

## 2026-12-29: Firewall rules only let through

Until now an incoming rule let a port in, and an outgoing rule stopped one: two kinds of rule, and no way to let out only some things. The developer's decision (2026-12-28, later.md 42 until now): **rules only let through**, in both directions, as in firewalld.

| What | How |
| --- | --- |
| Allow all outgoing traffic | A rule of its own (`out all all any Allow all outgoing traffic`), in the list from the start; called "Everything going out" until 0.8.3.5, and read under its new name from a file that has the old one. While it is there nothing going out is stopped, as before, and nft gets no output chain. |
| Without it | An output chain with `policy drop`. Always let out: loopback, answers (`established,related`), names (53), the time (123), the address from the router (DHCP 67, DHCPv6 547) and ICMP. Then what the rules let out, and the rest is refused at once (`reject`), so that a program is not left waiting. |
| Removing it | Only from its own window, which says what it means and offers to let out the web in its place (TCP 80, TCP and UDP 443), chosen from the start. Then the password. |
| Putting it back | "Allow all outgoing traffic" under the picture (the developer's words, 2026-12-29), with the password. |
| The file | Begins with `# allow-only`. A file without it is from before: its outgoing rules stopped ports, so they are left out (by the script and by Settings), everything is let out, and Firewall names them until the rules are next changed. Nothing changes for anybody who does not change the rules. |
| The chosen rule | Its name in a small box where its flow begins: by the computer for one going out, by the internet for one coming in (the developer's wish, 2026-12-29). |
| Words | "Outgoing: let out …"; the picture says "All let out", or "All stopped" and "Stopped, except N" for outgoing as for incoming, with a red cross at the wall, and dots for a chosen outgoing rule now run through the wall. |

Not tried on Linux with real nft: the tests check what nft is given. To try on the test computer before it is recommended to anybody.

## 2026-12-29: The tests in four parts, and less waiting

The build on GitHub took about 20 minutes, 13 of them the tests, and a test that failed half way pulled the next ones down with it (later.md 44 until now). The developer wanted it faster.

| What | How |
| --- | --- |
| Four parts | `tst_shell` has its own `main`: `ALBATROSS_TEST_PART=2/4` runs the second part, the tests from the one named in `partStarts` to the one before the next part's, in the order they are written. CMake adds `shell-1` to `shell-4`, and GitHub and `./run.sh test` run them with `ctest --parallel 4`. Each part is its own program with its own home folder. A new test goes with the tests around it. |
| Dependencies | Tests build on the ones before. Where a part needed something from an earlier part, the test now makes it itself: `letter()` writes Letter.docx when it is missing, the chats test turns WhatsApp on, and the trash test asks for at least one thing in the trash, not two. |
| Shorter hold | `Theme.hold` (0.8 s) is what the albatross button and the strip wait for. `closeWithEscape()`, used 139 times, lowers it to 0.15 s and holds Esc until `Theme.holdsDone` says the circle closed, at most 1.5 s: a fixed 0.4 s was too short with four parts at once. The tests of the hold itself keep 0.8 s. |
| Screenshots | `settle()` waits before a screenshot only when screenshots are taken (`ALBATROSS_SCREENSHOTS`), not on GitHub: 88 waits, 25 s. One wait was also needed for Copy, and stays. |
| A failed test | `cleanup()` goes home after a test that failed: closes the list of open apps, the power menu and every app, and puts `Theme.hold` and the switch for app windows back. |
| `clickTopic` | Waits up to five seconds for the topic to come into view, not one. |

Measured on the Mac with Qt 6.8.3 offscreen and the software renderer: the four parts at the same time took 176 seconds, against about 13 minutes in one run; each part 150–175 s. Not yet measured on GitHub. The parts were chosen from one timed run on 2026-12-29 and may need moving when tests are added.

## 2026-12-29: Each app in a window of its own

Every app of Albatross's own can be on either screen, as on a Mac or a PC (later.md 38 until now, with 35 and 36). `AppWindow.qml`, `Main.qml` (`placeApart`).

| What | How | Why |
| --- | --- | --- |
| When | **With the screens extended**, each open app is a window of its own. With one screen, or mirrored, they are drawn in the main window as before. The file `~/.config/albatross/app-windows` (or the old `settings-window`), or `ALBATROSS_APP_WINDOWS=1`, turns the windows on also with one screen (`OtherWindows.appWindows`), to measure them | Each window has its own surface to draw on, about 8 MB for a 1920 × 1080 screen, more with a graphics card. Only when there are two screens is there anything to gain. The memory with windows is not measured yet: to be done on the test computer with `/usr/libexec/albatross/memory` |
| How | The app's view is made in the main window as before, and **moved into its window** (an item can change window in Qt Quick). A window is made when an app opens and taken away when it closes or falls asleep; the screens no longer extended, the views go back into the main window, still open | No app had to be rebuilt, and nothing is made twice |
| The home screen | **Stays in the main window, on the home screen**: the first screen (the built-in one, else the first by name). The main window goes back there if it is elsewhere when the screens are extended. Home has no Switch screen | The developer's decision (2026-12-28) |
| Names | Each window is titled "Albatross: " and the app ("Albatross: settings"); the main one "Albatross". `OtherWindows` knows them as Albatross's own by the app id, and Switch screen moves one by its title (`moveOwnToScreen`) | So that the window manager can be asked about each |
| Diggy, Inks and Cells | **One window**, as they are one view today: the window shows the one used last of them, and Switch screen moves all three. Since 2026-12-29 Inks and Cells have a window each, with tabs ("Inks and Cells in windows of their own, with tabs") | The developer wants Inks and Cells as windows of their own with tabs (later.md); that is a larger change of the view |
| The app on screen | The window that has the keys is the app on screen (`shownKey`); the main window in front is the home screen. Opening an app, or choosing it in the list, brings its window in front | One highlight: only the window with the keys has the ring |
| The list of open apps (was 36) | Comes in the window it was asked from. Asked for over another program, from its strip or with Alt+Tab, it comes on that program's screen: in Albatross's window there, or in a window made only for it, which goes again with it | Where the person is looking |
| The keyboard on the screen and the notices (was 35) | Inside Albatross, in the window that has the keys. Over another program, on the screen of the program in front (`outsideScreenName`) | Where one writes |
| Keys | Ctrl+W, the volume and Ctrl+Enter for a notice work in every window of Albatross's; the gamepad's middle button too | As in the main window |
| The tests | `find()` looks in every window; keys go to the window that has them | |

The switch for Settings alone (2026-12-28, "Settings in a window of its own, to try") is replaced by this, and `SettingsWindow.qml` is gone.

## 2026-12-29: The screens as pictures

The developer's picture and answers (`design/screen-icons-sketch.png`, later.md 43 until now). What matters to the user is where the home screen is, not which screen is built in.

| Where | What |
| --- | --- |
| The words | "Home screen" for the first screen, which has the home screen, and the other by its own name as it presents itself, such as "Dell U2415" (`Screens.roleOf`, `labelOf`). No more "Built-in", "External" or "Main" |
| List of open apps | Each card's label: a small picture of the home screen (a few icons and the half circle, `screen-home.svg`) or of an empty screen (`screen-other.svg`), and the words. Mirrored, there is no label |
| Switch screen | The two screens with an arrow to the one the app goes to, which is drawn larger (`screen-to-other-light.svg`, `screen-to-home-light.svg`); on a narrow card the words alone |
| Display | The screens dragged about are drawn as the two screens, in their own proportions. The choices are "Mirror screens", "Only Dell U2415", "Only the home screen" and "Extend", and the help says the same |
| Connected | The notice says "New screen: Dell U2415", or "New screen" when it has no name |
| While arranging | Each screen's corner says "Home screen" or its name |

## 2026-12-29: After trying 0.8.3.5 on the stick with two screens

The developer tried the apps in windows of their own on the test computer: moving Settings, Firefox and the terminal one by one works, the home screen stays on the built-in screen, the list of open apps comes where it is asked for, and going back to Mirror brings the apps back into the main window. Changed after:

| What | How | Why |
| --- | --- | --- |
| The list of open apps highlights the app one is in | Opened by its button or the controller's middle button, the card of the app it was asked from has the highlight; by Alt+Tab, the one used before it, as on other computers. Clicking an app's window makes it the one used last | The developer found it confusing that another app was highlighted |
| The keyboard and the notices over another program are placed where their screen lies | `x`/`y` from the screen, as the strip, and made anew when the screens move | Without them Qt gave them the screen in the top left corner: over Firefox on the built-in screen, the keyboard came on the external one |
| The screen a window of Albatross's own is on is asked of the window manager first (`OtherWindows.screenOfOwn`) | Qt learns it only a while after the window is shown | The built-in screen's app was first labelled with the external screen's name |
| The keyboard on the screen writes in the terminal | Something that is not a field can ask for a keyboard (`screenKeyboard` property, `Typing.kindOf`); the terminal is pressed together above it, as Squid | It showed no keyboard at all |
| "Allow all outgoing traffic" is the rule's name too | Also in the list of rules and the windows that ask for the password; a file that has the old name is read under the new one | The button had the new name, the rule the old |

## 2026-12-29: After trying 0.8.3.5.1 on the stick with two screens

The keyboard follows Firefox between the screens, the list of open apps highlights the app it was opened in, the notices and the terminal's keyboard come where they should, and the rule is called "Allow all outgoing traffic" everywhere. Changed after:

| What | How | Why |
| --- | --- | --- |
| The apps open when the screens are extended stay on the home screen | Their windows are made on the home screen, not on the screen the main window is said to be on; later ones come where Albatross's window in front is, as before. The journal tells which screen each was asked to come on | Mirrored, the main window is on both screens, and the window manager named the external one: Settings went over to it when Extend was chosen, and was rightly labelled with its name. The developer wants an app to stay until it is moved |

## 2026-12-29: Inks and Cells in windows of their own, with tabs

The developer's decision (2026-12-28, later.md 38 until now): with each app in a window of its own, Inks and Cells have a window each, and the documents are tabs in it, not a window per document. Diggy's window shows only Diggy. `Main.qml` (`hostOf`, `shownIn`, `documentHostMaker`), `FileManager.qml` (`hosts`, `shownIn`, `tabsOf`), `DocumentBar.qml`, `AppBar.qml`.

| What | How | Why |
| --- | --- | --- |
| The windows | "Albatross: inks" holds every document of Inks, "Albatross: cells" every one of Cells. The documents are still made in Diggy, where their folders are, and moved into their app's window, as the other apps' views are moved; they go back when the windows are no longer wanted | Nothing in Inks or Cells had to be rebuilt |
| Which document is seen | Of those in the window, the one used last: chosen in its tab, in the list of open apps, or opened again | The same rule as the list of open apps |
| The bar | In the window, **two rows**: the albatross, the button for the open apps and the app's name in the first; the document's name, or a tab for each document, and the pencil in the second. With several documents a tab for each in the order they were opened, the one seen filled in; the pencil renames the one seen. Since 2026-12-29 the tabs are there with one screen too, in one row, and where the document is is no longer in the bar (below) | The developer's drawing (2026-12-28). The name is in its tab, so it is not shown twice |
| Closing | The albatross held closes the document seen; another is then shown in the same window. The last one closes the window and goes home, as the other apps | One closes a tab, not the window, as in a browser |
| The list of open apps | Each document is still a card of its own. Switch screen on one moves its app's window, with all its tabs | A tab cannot be on another screen than its window |
| How many | At most three apps are open together (`mostOpen`), so at most three tabs | Unchanged |
| The keys | The tabs are on the way from the button for the open apps to the pencil, Tab and the arrows between them. The document that comes to be seen has the keys in its window | Every function with keys, a finger and the controller |

Tried only in the tests (`documentsOpenInTheirAppsWindowWithTabs`), not on Linux with labwc.

## 2026-12-29: Tabs with one screen, and no breadcrumb

The developer's wishes (later.md 48 and 49 until now). `DocumentBar.qml`, `RenameSheet.qml`, `FileManager.qml`.

| What | How | Why |
| --- | --- | --- |
| Tabs | Whenever more than one document of Inks or Cells is open, also with one screen, in the bar where the breadcrumb was. Closing one shows the next of the same app | The developer wants tabs whenever several files are open |
| How many | At most three apps open together (`mostOpen`), each document counting as one, so at most three tabs. Whether one app's documents should count as one is left until the memory is measured (later.md 38) | Three open apps were measured at about what one screen allows |
| No breadcrumb | The bar has the name (or the tabs) and the pencil. The window behind the pencil says where the document is, as "In Albatross › Documents › Letters", to read, not to press. Diggy is reached from the ring and the list of open apps. `folderRequested` and `folderChosen` are gone | Leaving a document by pressing a folder in its bar was odd |
| The keys | The button for the open apps, then the name or the tabs, then the pencil, then the gear | In the order they are seen |

## 2026-12-29: Choosing cells for a function, in a clear order

The developer's wish (later.md 50 until now). `FunctionWindow.qml`, `Cells.qml`, `InkTable.qml`, `functions.js`, `Sheet.qml`.

| What | How | Why |
| --- | --- | --- |
| The order | fx, choose the function, and a function whose first field is cells goes straight to the document, with the numbers above already marked. Drag over the cells and press **OK**, beside **Cancel**. A function with nothing more to fill in is put in at once; otherwise the window comes back with the cells filled in | The old order (a field, Select…, then the cells) was illogical |
| The line | "Drag over the cells, then press OK". Tapping the first and last cell, the keys and the controller work as before; Enter takes the cells already marked | The mouse is what the developer reached for |
| Close | At the bottom of the function window, under the rest, and not reddish. Only this window (`closeBelow` in `Sheet.qml`) | Reddish is for what takes something away |

Dragging to mark was in the code before; why it did not mark on the test computer was not found. Try it there.

## 2026-12-29: A gear in Inks and Cells, with Search and Spelling

The developer's decision (later.md 51 until now): the gear at the right end of the bar opens a small list here, where in Files and the services it goes to Settings. `DocumentBar.qml`, `SearchPanel.qml`, `SpellingPanel.qml`, `src/marks.cpp`.

| What | How | Why |
| --- | --- | --- |
| Search | Takes the table of contents' place in Inks, and comes out as a left column in Cells: a field, the count ("3 of 12"), **Previous**, **Next** and **Close** at the bottom. Every match is marked, the one at hand more strongly and brought into view; Cells chooses the next cell that shows the text. Ctrl+F opens it, Enter is Next, Shift+Enter Previous, a short press on Esc closes it and holding it still goes back | As the developer described. Close at the bottom is for a finger and the controller, which have no short Esc |
| The marks | Drawn over the text, not in it (`QSyntaxHighlighter`), so nothing of them is saved | A search must not change the document |
| Replace | Not built | Not asked for |

## 2026-12-29: Regional settings, with spell check

The developer's decision (later.md 47 until now, with the sketch `design/regional-settings-sketch.png`): Time and Date becomes **Regional settings**, and Inks gets spell check with Hunspell. `SettingsView.qml`, `SpellLanguageSheet.qml`, `languages.js`, `dates.js`, `src/spelling.cpp`, `src/marks.cpp`, `Editor.qml`, `distro/package/packages`.

| What | How | Why |
| --- | --- | --- |
| The page | Four cards: **Time zone**, **Keyboard**, **Spell check**, **Clock and date**. The time zone is chosen in its window as before; not the sketch's drop-down | The window works with keys, a finger and the controller |
| The suggestion | From the time zone's country (Qt's, from the zone database): "Suggested for your region: German keyboard and spell check." with **Use suggestions** and **Not now**. Shown only when it would change something; Not now holds for that zone. Keyboard and spell check only, as the interface has only English. A spell check language not on the computer is downloaded, with the password | The sketch; Finland has a keyboard but no Hunspell dictionary in Debian, so only the keyboard is suggested there |
| Keyboard | The layout and the touch keyboard, as in Devices. **Devices keeps them too** | A restricted profile does not see Regional settings but needs its keyboard |
| Spell check | The languages in use as chips, each with a reddish ×, and **Add…**: a window with a search field and the languages, "On this computer" or "Download (N MB)" with the size from apt. Downloading asks for the password last, in its own step, and goes through the same root helper as the Debian store (`packages dictionary`): only `hunspell-*` from Debian's own archive, nothing taken away. Swedish and English come with Albatross (`hunspell-sv`, `hunspell-en-us`) | Debian's dictionaries are what LibreOffice uses, and Debian's servers are already in privacy.md |
| Restricted profile | The page stays hidden from it, as before | Decided later whether it may choose among the languages installed |
| Clock and date | 24- or 12-hour, and the new **Date format**: 2026-12-29, 29 December 2026 or 29/12/2026 (`Prefs.dateFormat`, `dates.js`). Used for full dates: the home screen, Settings, Files and its details, Emails (other days than today, and the line before a quoted answer). Short labels such as "29 Dec" in the chats, On Deck and "Saved" stay as they are. "Set the time by itself" keeps what it says on privacy | The sketch's "Keep the time accurate using the internet" left out that Debian's clock sees the network address |
| Spell check in Inks | Every language in use at once: a word is right if any of them knows it, and suggestions come from all. Misspelt words get a red wavy line, drawn by Inks over the part of the page that is seen (`spell-wave.svg` under each word, `Document::misspeltBetween`), not by the text: Qt Quick before 6.12, as in Debian 13, draws neither a wavy nor a coloured underline (seen in the virtual machine, 2026-12-29). Not saved. **Spelling** under the gear takes the left column as Search does: the word, its suggestions as buttons, **Add to dictionary**, **Ignore** (until Albatross starts again) and **Next**. The right button on an underlined word, or holding a finger on it, opens Spelling there. A replacement keeps the word's look and is one step to undo | One place to set the languages; a family that writes Swedish and English never switches. The column works the same with keys, a finger and the controller |
| Own words | Kept for the profile in `~/.config/albatross/words`, for every language | So the family's names are not marked |
| Each dictionary | Loaded once, when a language is put in use, and shared by every document | Memory not measured (later.md) |
| The build | `libhunspell-dev` in Debian, Homebrew's `hunspell` on the Mac. Without it Albatross builds without spell check, and the tests of it are skipped. The tests use a small dictionary of their own (`shell/tests/dictionaries`) | The build must stay green where Hunspell is missing |
| Cells | No spell check yet | Its cells are mostly numbers and short words |

Tried only in the tests on the Mac, not on Linux; downloading a language not tried at all.

## 2026-12-29: Numbered titles as in Word

The developer's choice after trying 0.8.3.6 in the virtual machine: the numbers hung out in the left margin, the longest almost to the edge of the page, and the titles did not line up as in another word processor. `Document::indentHeadings`, `Document::numberRoom`, `Editor.qml`.

| What | How | Why |
| --- | --- | --- |
| Where | The number at the left margin, the title after it, the rest of the text at the margin, as Word shows a DOCX with numbered titles. A title that runs over two lines goes on under its first word | Chosen by the developer among three (as Word, all in line, kept in the margin) |
| The room | As wide as the widest number of its level ("88.8.8") and a space, at least as much as the DOCX file says (432 twips and 144 more a level). It is the title's left margin in the editor, marked as the number's room, so only that is taken away when numbering is turned off; the DOCX file keeps numbering's own indent, not this | The numbers are drawn beside the text, not part of it |
| Undo | A title made, unmade or numbered gets its room in the same step as the change. Right after an undo it waits for the next change, so that redo still works | One step for undo |


## 2026-12-30: No crash reports from Firefox

Was later.md 39. Debian builds Firefox ESR with Mozilla's crash reporter on amd64 and arm64 (`CRASH_REPORTER = 1` in its `debian/rules`, both ESR 140 and 153), and the package has `crashreporter` and `crashhelper`. When Firefox crashes it offers to send a report to Mozilla, with the box ticked. `DisableTelemetry` does not cover that. `package/environment.sh`, `policies.json`

| What | How | Why |
| --- | --- | --- |
| The crash reporter | `MOZ_CRASHREPORTER_DISABLE=1` in `environment.sh`, which the session reads | Holds for every Firefox in the session, however it is started, Cloud games included. No report is made at all |
| A second lock | `browser.crashReports.unsubmittedCheck.enabled`, `browser.crashReports.unsubmittedCheck.autoSubmit2` and `browser.tabs.crashReporting.sendReport` false and locked in `policies.json` | In case Firefox is started without the variable, and so that reports from before are not sent by themselves |
| When Firefox crashes | It closes without asking; its tabs come back at the next start (`StartPage` `previous-session`) | No question left that sends something |

Tried in the virtual machine (2027-01-01): Firefox has `MOZ_CRASHREPORTER_DISABLE=1`, but `crashhelper` still starts with it (3 MB). It only keeps what a crash leaves on the disk; sending is the crash reporter's, which is off. Not tried: `about:support` under Crash reports.

## 2026-12-30: No lists of Debian's source code

Was later.md 45. The stick's `/etc/apt/sources.list` had a `deb-src` line for each of `trixie`, `trixie-security` and `trixie-updates`, so every `apt-get update` fetched the lists of Debian's source code too: 14.5 MB of the 50 MB fetched, seen on the test computer 2026-12-29. `distro/iso/build.sh`

| What | How | Why |
| --- | --- | --- |
| The sources | `--apt-source-archives false` in `lb config`: no `deb-src` lines on the stick, nor on a computer installed from it | They are only for building packages oneself (`apt-get source`, `apt-get build-dep`), which nothing in Albatross does. Installing, updating and the stores use only the lists of packages |
| A developer who wants them | Adds the lines again | Not for the family |

Not yet measured: the lists (`du -sh /var/lib/apt/lists`) and what an `apt-get update` fetches, before and after, on the test computer from a new stick.

## 2026-12-30: Firmware the computer does not use

Was part of later.md 22. The ISO brings firmware for many computers' Wi-Fi, sound and graphics, and microcode for both makers of processors (`config/package-lists`). A computer uses only some of it. `distro/package/firmware`, `distro/iso/build.sh`

| What | How | Why |
| --- | --- | --- |
| Knowing what is used | The stick starts with `firmware_class.dyndbg=+p`: the kernel writes each firmware file it loads to the log (`Loading firmware from ...`), at the debug level, so only `journalctl -k` shows it, not the screen | The exact files, from the computer itself, with no list to keep up to date. Only the stick starts so; an installed computer does not |
| What is kept | A package with a file that was loaded since the start; or with a file of the same kind (same folder, or same beginning of the name, such as `iwlwifi-`) as a driver in use asks for (`modinfo -F firmware`), for what is only loaded once it is turned on; `firmware-realtek` always; the microcode for the maker of this processor (`vendor_id`) | Never take away what the computer needs: without Wi-Fi it cannot be fetched again |
| `firmware-realtek` always | Kept on every computer | 2.7 MB packed, and what a Wi-Fi or network adapter that is plugged in later most often needs |
| What is not | Any other `firmware-*` package, `intel-microcode` and `amd64-microcode`. Packed, they are 16 MB (Intel Wi-Fi), 28 MB (Atheros), 5 MB (Broadcom), 1.3 MB (Intel's sound), 14 MB (AMD graphics), 12.5 MB and 0.3 MB (microcode), from packages.debian.org | |
| The program | `firmware unneeded [ROOT]` lists them, with their size in KiB; `firmware remove ROOT`, as administrator, removes them with `dpkg --root` from the system the installer copied, never the running one. Without the stick's log it says so and does nothing | For the installer, after the copy. Removing them from the stick itself would save nothing: its system is read from the ISO |

Not tried on Linux: only in the tests on the Mac, with a made-up computer. Not yet: the installer that calls it (later.md 22), and how much it saves on the test computer (`sudo /usr/libexec/albatross/firmware unneeded`, from a new stick).

## 2026-12-30: Spell check in Cells, Emails and Firefox

later.md 47. A restricted profile was the developer's choice among three (choose among the languages on the computer, also download, or no choice); the rest follows "Regional settings, with spell check". `src/spelling.cpp`, `src/firefoxlook.cpp`, `src/spreadsheet.cpp`, `src/document.cpp`, `SpellLines.qml`, `Cells.qml`, `MailClient.qml`, `Editor.qml`, `SettingsView.qml`, `SpellLanguageSheet.qml`, `topics.js`. This replaces the rows "Restricted profile", "Each dictionary" and "Cells" there.

| What | How | Why |
| --- | --- | --- |
| The word being written | Not marked while the cursor is in it after a change there; marked once the cursor leaves it, by a space, an arrow or a press elsewhere. A word one goes back into without writing keeps its line. Opening a document or a mail marks every word at once. In Inks, Cells and Emails | A word half written is not wrong yet |
| Cells | A wavy line under misspelt words in cells of text, not in numbers or formulas, and in the cell being written in. **Spelling** under the gear in the column at the left, as in Inks; the right button on a cell, or holding it, opens it there. Each cell from the chosen one on, row by row | The same as Inks, so nothing new to learn |
| Emails | The same wavy lines in the mail being written, not on lines that begin with ">", which quote another mail. A **Spelling** button beside Signature opens the column at the right of the mail, with four suggestions; Esc closes it and not the mail. The right button or holding a word opens it there. The window is 760 wide instead of 720, so that the buttons fit | A button is reached with keys and the controller; there is no gear in the window |
| Firefox | A `user.js` of Albatross's gets Debian's dictionaries (`spellchecker.dictionary_path`), the languages in use (`spellchecker.dictionary`, as "sv-SE,en-US") and, with no language, spell check turned off (`layout.spellcheckDefault`). Its first line is now "written again at each start"; one from before is also taken as Albatross's. The words added in Albatross and in each Firefox profile's `persdict.dat` go to all of them. Written when Albatross starts, when a Firefox window appears, and when the languages or words change; Firefox reads them when it starts | One spell check for web mail and forms too; words never leave the computer |
| A restricted profile | Sees Regional settings with Spell check alone, and Add… lists only the languages on the computer: "These are the languages on this computer; an owner can download others." The search on the home screen finds only that block for it | Its own languages without downloading anything to the computer |
| Each dictionary | Read the first time a word is checked, not when Albatross starts, kept while it is in use and let go when its language is taken away. Measured on the Mac: 9.2 MB for `sv_SE`, 4.5 MB for `en_US` | Nothing is held while nothing is written |

Tried only in the tests on the Mac. Not on Linux, not in Firefox, and the memory not measured there (later.md 47).

## 2026-12-30: Accounts in the apps, help and Accessibility

The first steps towards guides for the user, from the developer's concept of a welcome window, a guided tour, a checklist and a help button (later.md 52). Nothing of the guides themselves is built yet. `HelpButton.qml`, `DropMenu.qml`, `AccountsSheet.qml`, `AppBar.qml`, `DocumentBar.qml`, `ServiceTabs.qml`, `Squid.qml`, `Emails.qml`, `FileManager.qml`, `OnDeck.qml`, `SettingsView.qml`, `topics.js`, `Login.qml`. This replaces "Accounts are added and removed only in Settings" (2026-12-23).

| What | How | Why |
| --- | --- | --- |
| Accounts in the apps | The gear in Emails, Squid and Files and folders has a list: **Add account…** and **Manage accounts…**, and in Emails also **Signature…**, which opens Settings there. Add account lists what can be added (the chats and cloud drives not added yet; for email, the window that was in Settings), Manage accounts what has been, each with a reddish **Remove** (an email account: the three dots, with Rename, Sign in again and Remove). Taking WhatsApp away asks first, as before. With five email accounts, Add account shows them and says that five is the most. Settings has no Squid any more, and no Email accounts or Cloud drives; Signature and Storage stay | The developer's wish: one stays in the app, which guides better than being sent to Settings and back |
| The empty app | "No chats yet." and **Add account…**, which opens the same list | The way on is where one is |
| The ? for help | A round button at the far right of the top bar of Emails, Files and folders, Cells, Inks, On Deck and Squid, right of the gear: a list with Getting started, Take a tour, User guide, Keyboard shortcuts and About the app, all grey with "(Later)" until they are made. It is the last of the bar for the keyboard. In `AppBar`, so that an app gets it by giving its name | The developer's wish: help in the same place in every app, prepared before its content. The gear and the ? are two things |
| A list from a button | `DropMenu.qml`: under the button, its right edge under the button's, over the whole window, so that nothing drawn after the bar covers it. Up and Down along it, Enter chooses, Esc and Up from the first go back to the button, a press beside it puts it away. Used by the ? and by the gears of Emails, Squid and Files and folders | One list that works the same with keys, mouse, touch and controller |
| Accessibility | A topic in Settings, after Appearance, with nothing to set yet, and a round button in the lower right corner of the login screen that does nothing yet | The developer's wish: a place for it from the start, also before logging in. What goes there is later.md 53 |
| Guides in English | The help, the guides and the system's language are English only; the keyboard and spell check stay as they are | As the rest of the interface (CLAUDE.md) |
| No other way back | Holding the albatross or Esc stays the only way back; the guides add no close button and no alternative to holding | CLAUDE.md, principle 2 |

Tried only in the tests on the Mac.

## 2026-12-30: The signature in Emails, and a welcome in Squid and Emails

`SignatureSheet.qml`, `ServiceBanner.qml` (was `SquidBanner.qml`), `ServiceTabs.qml`, `HelpButton.qml`, `Emails.qml`, `Squid.qml`, `MailClient.qml`, `SettingsView.qml`, `topics.js`, `Main.qml`. This replaces "The empty app" above and the signature "under Settings, Emails" (2026-12-21).

| What | How | Why |
| --- | --- | --- |
| The signature | A window in Emails, **Signature…** under the gear, with the same text, box and Add to new emails as before. **Signature** in a mail being written, with no signature yet, opens the same window over the mail; Esc or Close goes back to the button, and the mail stays as it was. Settings has no Emails topic any more | The developer's wish: it belongs to the mail, and one is not sent away from what one writes |
| The empty app | **Welcome to Squid** or **Welcome to Emails**, two sentences on what the app is for, and **Add account…** under them. Above, the moving picture that was at the top of Settings, Squid: bubbles between the services' icons and the squid, or the envelope for Emails | The developer's wish: a welcome that says what one gets, not how it works |
| The words | Squid: "All your chats in one place. Add WhatsApp, Messenger, Telegram and more, and answer them without switching apps." Emails: "All your email in one place. Add up to five accounts from Gmail, Outlook, iCloud Mail or Yahoo Mail, each with a tab of its own." | At most two sentences, to the user, as the developer asked |
| About Squid and About Emails | Under the ?, no longer grey: a window with the same picture and words. In the other apps About stays grey | The developer's wish: the welcome can be read again after the first account |

Tried only in the tests on the Mac.

## 2026-12-30: A tour of On Deck

`Tour.qml`, `OnDeck.qml`, `AppBar.qml`, `HelpButton.qml`. The first of the guides (later.md 52). The developer's definition of Take a tour: an interactive walk that shows where things are and how the interface works, with nothing for the user to set up. This replaces "three to five steps … pressed for real" in later.md 52.

| What | How | Why |
| --- | --- | --- |
| How a tour looks | Everything is dimmed but one thing, with a rounded hole round it, and a card beside it: "2 of 8", a title, two sentences, sometimes pictures or a made-up example, and **End tour**, **Back** and **Next** (**Done** at the end). Steps about what happens elsewhere (other apps, email) have nothing lit and the card in the middle | One thing at a time (CLAUDE.md). The lit place is not drawn in the colour of focus, which stays on the card's buttons |
| Keys, touch and controller | Next has the keys from the start, so Enter or A walks through it; Left and Right go between the buttons; Esc or B ends it, back on the ?. Presses beside the card do nothing | The same everywhere, and the app beneath is not changed by mistake |
| Nothing changed | The tour shows the app as it is, also empty: no tasks or categories are made, and a made-up row shows what a task looks like | The developer's definition: nothing to set up |
| On Deck's eight steps | What On Deck is; **+ New** (tasks and categories, at most eight); the columns, with a made-up task; Group by category and sorting; Active and Complete; On Deck in Files and folders, Inks, Squid and the screen keyboard; starred and flagged email, also from the phone or the web, and that ticking it off takes the star or flag away; the ?, where the tour is again | The developer's wish: how tasks and categories are made, that things come from other apps, and that flagged email becomes part of On Deck |
| For other apps | `Tour.qml` takes a list of steps, each with the thing to light (or none), title, text, pictures and an example. An app turns on Take a tour with `tour: true` on its `AppBar` | The next tours are made the same way |

Tried only in the tests on the Mac.

## 2026-12-30: A warmer look from the Nordic forest

`Theme.qml`, `AppBar.qml` and the other bars, `Ring.qml`, `HomeButton.qml`, `shell/images/apps/`, `design/brand/`. The developer's design specification (`design/visual-spec.png`) and app icons (`design/brand/app-icons-sheet.png`). Replaces the six colours of 2026-12-20 in the interface.

| What | How | Why |
| --- | --- | --- |
| The colours | Forest `#2e5d4b`, Fir `#3f7a63`, Action `#2e7d61`, Mint `#a7d6c1`, Lichen `#8baa8f`, Sand `#e7ddc8` and Wood `#d8b794`, with warm surfaces (page `#f8f6f2`, lines `#d9d2c6`, writing `#1f2a24`). Aurora Green, Granite Blue and Snow Light are gone from the interface | The developer's choice: the design's palette, warmer and calmer |
| New names for two of them | The design's Pine is Fir, and its Moss is Lichen | Nordic Pine is the logo's colour, and Moss is one of the ten colours for telling things apart |
| The logo stays | The mark, its Nordic Pine and Winter Night, and the login and lock screens behind it are as before. The name on the design picture is misspelled, and its logo is not used | The developer's choice |
| Poppins stays | The design's Inter is not added | The developer's choice. It would also have cost another font on disk |
| The ring around what the keyboard or gamepad is on | Action on light surfaces, Mint on the dark bar and on the albatross button | The design's light green as a ring is 1.5 to 1 on light surfaces, far below the 3 to 1 a ring needs. No single green works on both light and dark |
| Red and amber | Lingonberry red is the design's `#c23b3b`. The amber is darker than the design's, `#a15c07` | The design's orange can only be read as large shapes (3.2 to 1) |
| The design's blue | Not used | Nothing in Albatross needs it yet |
| The bar at the top of an app | Forest, with the name in white. Buttons in it stay white, with their outline. With two rows (Inks and Cells in a window of their own), only the first is dark. Also the strip above other programs, Settings, Web and Squid and Emails | The design's bar. White buttons on it are easy to see, and no new kinds of buttons were needed |
| The albatross button on the bar | Fir under the pointer, where it was Forest | Forest would vanish against the bar |
| The app icons | The developer's icons, cut out as round pictures of 128 pixels by `design/brand/app-icons.py`: Files and folders, Inks, Cells, Emails, On Deck and Squid. Emails and On Deck are PNG now. The bubbles on the home screen are light green glass, and the clock is a Forest disc with the time | Pictures drawn once cost nothing to show, so their depth and shine are fine on an old computer. The rule of flat icons still holds for everything else |
| Not changed | The toggles, the ten colours for groups and profile pictures, the profile roles' colours, the icons of Web, Terminal and Apps, and the home screen's ring | The developer asked for no new parts. What people chose before is kept |

Tried only in the tests on the Mac.

## 2026-12-31: Inks and Cells freshened up; tables and pictures between paragraphs

`Editor.qml`, `Cells.qml`, `AppBar.qml`, `DocumentBar.qml`, `ColorChoice.qml`, `Tip.qml`, `InkTable.qml`, `InkPicture.qml`, `src/document.cpp`, `src/docx.cpp`, `src/xlsx.cpp`, `src/inkobjects.h`, `shell/images/scenery/`. From the developer's pictures of Inks and Cells. Replaces "A table floats over the text" (2026-12-15) and the floating pictures.

| What | How | Why |
| --- | --- | --- |
| A landscape in the bar | Inks has a still lake, Cells a forest of firs, at the right of the dark green row, fading into it at the left. Drawn once as SVG at the bar's height (`AppBar.scenery`), shown at its own size, no effects | The developer's pictures. A picture drawn once costs little on an old computer |
| The bar | A thin line between the app's name and the document's | As in the pictures |
| An airier toolbar | More room above it and between the groups, and the panels further from the edges | As in the pictures. The toolbar still fits in one row at 1280 pixels, also with a table chosen |
| Inks: the page | One large white panel with round corners, without the frame of each sheet. Where a page ends there is a thin line across the panel, and the page number stays at the bottom right | "The extra inner frame is removed." The text is still as wide as A4, so it breaks lines as it will on paper |
| Inks: the table of contents | "Table of contents", and "Your headings will appear here." while there are none | The developer's wording |
| Inks: On Deck | An icon, On Deck's own, in place of the word. It is lit when text is chosen. Its tip says "Add to On Deck" | The developer's wish |
| Tips | `Tip.qml`: a short word below a button, half a second after the pointer comes to rest on it, and at once while the keyboard or controller is on it. On On Deck and the two colour buttons | An icon alone must be explained, and without a mouse too |
| Colours | A button for the colour of letters (Inks: the text and the cells of a table; Cells), and one for the colour behind a cell (Cells, and in Inks while a table is chosen). Each opens a grid of eight: none and seven colours that can be read on white, or light enough to read black on. The arrows move in the grid, Enter chooses, and the name of the colour is shown | The developer's wish. Few colours, chosen to be read, rather than any colour |
| Colours in the files | DOCX: `w:color` for letters, `w:shd` behind a cell of a table. XLSX: the font's colour and a solid fill. CSV keeps none, as before | Other programs show them. Colours of a theme in other people's files are left out |
| Cells | The chosen cell's name in a field of its own, then the field for its contents with fx in front. Fainter lines between the cells, soft headers, the chosen column and row in light green, round outer corners | As in the pictures. The field with the name has no arrow, as there is no list behind it |
| Tables and pictures in Inks | Each has a paragraph of its own in the text: one character as high as the table or picture, which is shown over it (`inkobjects.h`). Text is above it or below it, never beside it, and it moves with the text. Dragged, it goes between the paragraphs nearest its top edge when let go of; up and down on its handle (or on the picture) move it past a paragraph; left and right still move it across. Its buttons are beside it when the page has room | The developer's rule: a paragraph is above or below a picture or table, never broken by it. As a character in the text, it is laid out with the pages, undone and redone with the text, and nothing is ever under it |
| The cursor | Goes past the line of a table or picture. Backspace after one, or Delete before it, chooses it rather than joining text to it; a chosen one is removed with Delete or its cross, after a yes. Text typed where it is goes into a paragraph of its own | Writing never ends up beside it |
| In the file | The table or picture is written in its place among the paragraphs, as before for other programs. Albatross's own copy (`albatross-tables.json`, `albatross-images.json`) is in the order of the text, and the place is read from where it is among the paragraphs. Older files, with places in pixels, are read in the same way | The place is the paragraph, not a number of pixels |
| Removed | A removed table or picture loses its paragraph and is no longer shown or saved, but Ctrl+Z brings it back where it was | Removing is undone like the rest of the text |
| Below the last | There is always an empty paragraph after a table or picture at the end, to write on | As in Word |

Tried only in the tests on the Mac.

## 2026-12-31: Tours and a welcome picture in Inks and Cells

`Tour.qml`, `Welcome.qml`, `welcome.js`, `AboutSheet.qml`, `AppBar.qml`, `Editor.qml`, `Cells.qml`, `DocumentBar.qml`, `FileManager.qml`, `Main.qml`, `Prefs.qml`, `images/welcome/`, `design/welcome/`. The next guides after On Deck's tour (later.md 52), from the developer's pictures.

| What | How | Why |
| --- | --- | --- |
| Inks' seven steps | What Inks is; titles, font and size; the table of contents, with a made-up one; Search and Spelling under the gear, with a made-up misspelt word and a link to Regional settings; pictures and tables, lit together, with a made-up picture and table; the pencil and plain text (TXT); the ? | The developer's wish: the table of contents, search and spelling, more languages in Settings, pictures and tables, and plain text |
| Cells' seven steps | What Cells is; the cell's name and the formula field; fx, with a made-up sum; formatting, and that CSV keeps none; Search and Spelling, with the same link; the pencil and CSV; the ? | "The same way, roughly" |
| More in `Tour.qml` | A step may light several things as one (`target: [a, b]`), and may have a link (`link`, `follow`) that ends the tour and goes somewhere. Up goes to the link from the card's buttons | Picture and table are two buttons side by side. Adding a language is done in Settings, not in the tour |
| Going to Settings from a document | `settingsWanted(topic)` from Inks and Cells, through Files and folders, opens Settings at the topic | The documents live inside Files and folders, which Main connects to |
| The welcome picture | The developer's picture, whole, as the app is opened: name, words, **Take a tour**, **Skip** and **Don't show this again** are drawn in it. What can be pressed lies over the drawing, at the same places, with a veil under the pointer and the ring of focus; the tick is drawn into its box. Up and Down move, Enter (A) chooses, Esc skips | The picture as the developer drew it. Real buttons over it keep keyboard, mouse, touch and controller working |
| When it comes | Each time Inks or Cells is started, that is with its first open document, until **Don't show this again** is ticked (`Prefs.quietWelcomes`). Not for a second document while the app is open. Take a tour begins the tour, and afterwards the keys are in the document | The developer expected it to come back until the box is ticked. A second document is not a new start |
| About Inks and About Cells | Under the ?: the same picture, cut to the icon, the name and the words, without the buttons (`AboutSheet.qml`, `images/welcome/*-about.jpg`), and one sentence on what the app is and which files it opens. In a window like About in Squid and Emails | The developer's wish. Cutting the picture keeps the developer's drawing as it is |
| Lighter pictures | JPEG at 220–290 kB instead of PNG at about 2 MB (`design/welcome/make.swift`). Read only while shown and not kept afterwards. The logo is painted out of the picture and drawn in the corner over it, so that a narrow screen, which cuts off the picture's sides, does not cut it off | The developer's wish to cut the cost. The picture fills the window and keeps its shape |

Tried only in the tests on the Mac.

## 2026-12-31: On Deck greets with a picture too

`OnDeck.qml`, `Welcome.qml`, `AboutSheet.qml`, `images/welcome/ondeck.jpg`, `images/welcome/ondeck-about.jpg`, `design/welcome/`. As in Inks and Cells (see above), from the developer's picture of the albatross on a ship's rail.

| What | How | Why |
| --- | --- | --- |
| The welcome | Each time On Deck is started, until **Don't show this again** is ticked; Take a tour begins On Deck's tour | The same as in Inks and Cells |
| The buttons' places | Given per picture (`tourPlace`, `skipPlace`, `neverPlace`), as each picture has them a few pixels apart | The press areas must lie over what is drawn |
| The logo painted out | From the sky above, below and right of it only (`make.swift`, a fifth number), as the ropes run close by on the left | Sky from the left would bring the ropes into it as streaks |
| About On Deck | The picture wider than in Inks and Cells, 1332 by 560, so that the albatross on the rail and the lighthouse are in it; the window is wider to match | Cut as narrow as the others, it cut the albatross in half |

## 2026-12-31: Squid greets with a picture and has a tour; icons for picture and emoji

`Squid.qml`, `ServiceTabs.qml`, `ChatClient.qml`, `Welcome.qml`, `Tip.qml`, `images/editor/emoji.svg`, `images/welcome/squid.jpg`, `images/welcome/squid-about.jpg`, `design/welcome/squid.png`. From the developer's picture of the squid in the sea.

| What | How | Why |
| --- | --- | --- |
| The welcome | As in Inks, Cells and On Deck: each time Squid is started, until **Don't show this again** is ticked. Squid may stay loaded unseen to count new messages, so it is greeted the first time it is shown after being started, and leaving it with the albatross starts that over (`ServiceTabs.welcomeKey`, `Welcome.greet`) | Counting documents, as the others do, does not work for an app that is not closed when it is left |
| A web page in the way | A chat's web page is drawn on top of everything, so it steps aside while the welcome or the tour is shown, as it does for the On Deck window | Otherwise the picture would be hidden behind it |
| Squid's six steps | The moving picture of the chats coming together (the same as on the empty Squid); Add account… and Manage accounts… under the gear, with the icons of the chats that can be added, and that what the company collects is shown first; the tabs; writing in WhatsApp, with a made-up row; emojis and pictures; the ? | The developer's wish: keep the animation, as it shows everything gathered, and show adding accounts, where one writes, emojis and pictures |
| About Squid | The picture without its buttons, wide enough for the tentacle, in place of the moving picture. Emails keeps the moving one | As in the other apps; the moving picture is in the tour |
| Picture and emoji | Two round icon buttons in place of "Picture" and "🙂", which were cut off: the picture icon from Inks, and a face drawn in the same style. Their names show as tips | The developer saw them cut off. Icons fit, and tips name them |
| Tips at the bottom | A tip goes above its button when there is no room below | The buttons for writing lie at the bottom of the window |

## 2026-12-31: Automatic updates as a switch; the profile by its name, and Profiles

`UpdateSettings.qml`, `AutomaticUpdates.qml`, `ProfileSettings.qml`, `ProfileList.qml`, `SettingsView.qml`, `SecurityControl.qml`, `topics.js`. From the developer.

| What | How | Why |
| --- | --- | --- |
| Automatic updates | Last in the Updates card in About: a row **Automatic updates** with an On/Off switch, how many are on ("1 of 3 automatic") and **Settings**, which opens a window with the three boxes: **System** (Albatross and Debian, as before), **Firefox** and **Apps**. The block Update automatically under About is gone | The developer's wish: less on the page Settings opens on. One switch for the common case, the boxes one press away |
| The switch | On while anything this profile may change is installed by itself. Pressed, it turns all of that off, or all on. An owner changes all three; others only Apps, as in the window | One press gives what Security Control recommends; the count says when only some are on |
| Security Control's Updates row | Leads to Updates in About, on the switch (the link is called Automatic updates), or to Updates when some are waiting | The block it led to is gone |
| The profile by its name | The topic Profile is shown at the side by the name of the one who is logged in, beside that one's picture. In the search it is still found as Profile | It is about that one; the picture was already there |
| Profiles | A topic of its own after the profile, only for an owner, with the block **Profiles** (was Profiles on this computer, on the profile's page). Security Control's Profile encryption, Strong passwords and Code from the phone lead there | One's own page is about oneself; the others are an owner's matter |
| No Privacy block in About | Gone; what is collected and by whom is in Security Control's privacy summary | The developer's wish: it is said there already. A profile that is not an owner does not see Security Control |
| Storage in About | The topic Files and folders is gone, and its block **Storage** (the pie, encryption of the disk) lies under the cards in About. The disk is measured when About is shown, which is when Settings opens | The developer's wish: fewer topics, and the storage is about this computer |
| Every row of This computer is found by the search | Name, OS, Serial number, Memory, Processor and Storage, each with other words (ram, cpu, hostname, operating system and so on). A row brings This computer into view (`shows` in `topics.js`); Storage is a block of its own | The developer's wish: what is written there can be searched for |

## 2026-12-31: Diggy's places in the left column, large folders, and folder pictures by name

`FileManager.qml`, `CloudView.qml`, `FilePreview.qml`, `ScrollHandle.qml`, `folderwords.js`, `Prefs.qml`, `images/emblems/`, `design/emblems/make.py`. From the developer's two sketches.

| What | How | Why |
| --- | --- | --- |
| Places | The left column lists Computer and each cloud drive, then On Deck, the folder tree and Trash. The drive tabs in the top bar and the Root folder are gone: pressing Computer or a drive is its top. Create is at the top of the column | The developer's wish. One column to find one's way, as in other file managers. Replaces the tabs from 2026-12-14 |
| A cloud drive | Its folder tree takes the place of the computer's in the left column, below the places | The places stay in view whichever drive is shown |
| On Deck | Shows the files from Diggy that are on deck, with Open and Take off deck, and how many on the place | What is being worked on is one press away |
| Search | Under the gear, as in Inks. It takes the place of the places and the tree until Close or Esc, and looks through the names on this computer (Ctrl+F too) | The developer's wish: the same place in every app, and room for the results |
| Large folders | The folders of a folder are shown as large tiles above its files, or as rows among them (the two buttons above the list). Remembered with the order: name, newest, oldest, largest, smallest | The developer's wish: folders stand out from the files. The order is a choice one keeps |
| Scrolling | A bar beside the list and the tree, which can be dragged or pressed | The developer's wish; a mouse without a wheel or a touch screen can scroll too |
| A picture enlarged | A magnifying glass in the corner of a picture in the preview, or a press on the picture, shows it in a window above Diggy, with Previous and Next through the folder's pictures | The developer's wish. A picture can be seen large without leaving Diggy |
| Folder pictures by name | A folder whose name has one of about 75 common words (Pictures, Travel, Recipes, Christmas …) gets a small picture on it, in 49 kinds. The words are in the 20 languages of New and in Swedish, whatever language Albatross is set to; accents and case do not matter, and Chinese and Japanese words are found anywhere in a name | The developer's wish: a small surprise that helps tell folders apart. The pictures are line drawings of about 17 KB in all, and a name is looked through in some microseconds. The words in Hausa, Telugu, Marathi, Bengali and Urdu are not checked by a speaker |

## 2026-12-31: Six new backgrounds, and Mystic first

`Prefs.qml`, `Main.qml`, `SettingsView.qml`, `Login.qml`, `ServiceBanner.qml`, `images/background-*.jpg`, `design/backgrounds/`. From the developer's pictures (later.md 57).

| What | How | Why |
| --- | --- | --- |
| The backgrounds | Mystic, Aurora, Blue mountains, Misty, Midnight and Sunrise, as JPEG of 1672×941 at quality 85 (160–290 KB each, 1.2 MB in all), in place of Aurora, Dawn, Night and Forest. Your picture stays. The list is in `Prefs.backgrounds` | The developer's pictures. Only the one in use is read, about 6 MB of memory |
| A new profile | Has Mystic | The developer's choice |
| Profiles that exist | Keep one close to theirs: Dawn becomes Sunrise, Night Midnight, Forest Misty, Aurora the new Aurora. A name not known, and a picture of one's own that is gone, become Mystic (`Prefs.knownBackground`, when the settings are read) | Nobody should find their screen changed to something far from what they chose |
| The login screen, the cards at the top of About and the banners | Mystic | The same picture as a new profile, so Albatross looks the same before and after logging in |
| The originals | The PNGs stay in `design/backgrounds/` | To make the JPEGs again, at another size or quality |

## 2026-12-31: Icons pushed aside push the next ones

`Ring.qml` (later.md 56). The developer saw, in two rows, Cells moved onto Apps when Inks opened, and Terminal against Firefox.

| What | How | Why |
| --- | --- | --- |
| A chain | While small icons are open, all places are worked out together (`spreadPlaces`). An icon near a small one moves straight away from it, as before; then, in up to eight passes over every pair, an icon that was pushed pushes the one it comes too close to, which pushes the next. Two that were both pushed make room half each. The icon that opened and one being moved stay put | Before, each icon moved on its own and could land on one that did not move |
| How near | Two icons are kept 104 apart beside each other and 130 above and below (an ellipse, for the name under the icon), the same as from a small icon; or as near as they are at rest, if that is nearer. All stay on the screen and clear of the half circle, closer together if there is no room | The same room as the small icons get. Icons put close by the user are left as close |
| Cost | Once for all icons for each step of the opening, not once per icon; about a hundred pairs for a home screen | Nothing next to the animation |
| Back | All move with the opening and come back together when the small ones close. In the circle the plain places are used again once they are closed | Without that, the circle came back half a pixel off |

## 2026-12-31: Diggy shows a folder from its top

`FileManager.qml`. The large folders are read after the files and make the part above the list taller; the list now stays at its top while they come in, until it is scrolled (`keptAtTop`). The developer saw the first row of folders hidden above the edge.

## 2027-01-01: Google Play through Waydroid

`distro/package/android`, `src/android.cpp`, `StoreBoxes.qml`, `StoreSheet.qml`, `Main.qml`, `Jobs.qml`, `firewall.nft`, `sudoers`. The developer's wish: Android apps, from Google Play, as an app store. Not tried on Linux (see below). Changes the decision of 2026-12-13 on Play Store (Home screen, second round): it is still not there from the start, but can be added.

| What | How | Why |
| --- | --- | --- |
| Waydroid | Android (LineageOS with Google's apps) in a container on Linux's own kernel, with each app in a window of its own (`persist.waydroid.multi_windows`). Not Anbox (no longer made), not Google's emulator (far too heavy) | The only way that runs Android apps on Wayland with little more than Android itself |
| From Debian's backports | Waydroid and what it needs only exist there for Debian 13 (`waydroid/trixie-backports`). The program adds the backports as a source (`albatross-backports.sources`) if the computer has none, asks for Waydroid by name, and for `dnsmasq-base`, which Waydroid uses for Android's network but does not ask for. apt takes nothing else from the backports: they are not raised by `debian-first.pref`. Removing takes away the source it added. The Debian store still refuses backports | Signed by Debian, as the rest. Updated with Debian's updates (backports upgrade what came from them) |
| Binder | Debian's kernel has it as a module for amd64 and arm64 (`CONFIG_ANDROID_BINDER_IPC=m`, Debian 6.12). The program stops if the module is not there | Android needs it |
| Google Play, not F-Droid | Android comes with Google's apps (`waydroid init -s GAPPS`). F-Droid and Aurora Store are left out | The developer's choice: the apps people use |
| Nothing runs until it is used | Waydroid's service is turned off after installing (Debian turns it on at every start); D-Bus starts it when a profile's Android starts, and the program stops it (`android rest`) when no profile's Android runs. Albatross stops the profile's Android a minute after its last Android window has closed (`androidRest` in `Main.qml`), and when Albatross itself ends | The developer's wish: no resources until Google Play is used, and none after. Goal 1: under 500 MB when idle. Android is estimated to take about 1 GB while it runs, **not measured** |
| An owner installs, each profile turns it on | Installing and removing Android is for an owner, with their password, as it changes the system as administrator. Once it is there, a profile that is not restricted turns Google Play on for itself (`Prefs.android`) without a password; a profile whose owner installed it has it on at once | One Android on the computer, but each profile's own apps and account |
| One Android per profile | Waydroid keeps each profile's Android in `~/.local/share/waydroid`, and each registers with Google on its own. **Remove**, by an owner, takes away every profile's Android whose folder can be reached; an encrypted profile that is locked is cleaned at its next login (`android forget`). Turning Google Play off keeps the profile's Android | A shared Android would let the family see each other's Google account, messages and app data |
| Registering with Google | Google Play works only on an Android registered with Google, by its GSF number, which Android makes a few minutes after it first starts. Pressing Google Play opens **Register Google Play** (`RegisterSheet.qml`) instead of Google Play until it is registered, in three steps that lead on: **1** Albatross starts Android and reads the number as administrator from a copy of Android's database (`android device-id`, only the profile's own), with a circle going round the logo while it waits, and goes on by itself when the number comes; **2** the number with **Copy** beside it, and **Open Google's page**, which copies it too and opens the page in Firefox; **3** **Done** keeps the number (`Prefs.androidRegistered`), stops Android and opens Google Play in it afresh (`Android.openAfresh`), so that it asks Google anew. **Later** asks again the next time. When Android has another number, as after it was installed again, it asks anew. It is not in Settings: Google Play's window there only says whether it is registered | The developer tried it: Google Play opened on an Android that was not registered and said only "Something went wrong". After that, the developer wanted it guided from Google Play itself, step by step, and not from Settings. Only Google offers the page: the one exception to guiding everything inside Albatross. Nobody has to type or find the number. A profile that pressed Done without registering is not asked again; see `later.md` |
| In the ring | Each Android app that Android shows in its launcher gets an icon in the ring, as an app from Flathub; Google Play is among the small icons around Apps, as Steam. Installing has a faint Google Play in the ring with the percent: the program first (up to 15 %), then the download | The same as the other stores |
| The firewall | Android asks this computer for its address and names on its own network (`waydroid0`); the firewall lets that in. Android's traffic goes through this computer, but what comes from outside reaches Android only as answers (`chain forward`). Security Control's outgoing rules do not stop Android's traffic, which is forwarded and not sent by this computer | Without it, Android had no network. Nothing outside should reach Android's apps |
| Sizes | About 1.5 GB to download and 4 GB on the computer, written in as Steam's: **estimated, not measured** | Asking Waydroid's servers would contact them before the owner has said yes |
| What does not work | Apps that check that they run on a certified phone (Play Integrity): BankID, Swish, most banking apps and some games. Said before installing | Google does not let Android on a computer pass that check |
| Called Google Play | Windows, notices and errors say that Google Play is installed, removed and registered, never Android. "Android apps" is only what it contains | The developer's wish: it is Google Play the user installs, whatever is done behind it |
| The picture | Google Play's own logo, everywhere it is shown, as Steam, Flathub and the chats have theirs. Google's trademark, used only to point to Google Play | The developer's wish. The first picture, a phone on green, was not recognised. To be looked at again before Albatross is given to the public |
| Only on x86 | On ARM, Google Play is shown greyed with "Not on this computer", as Steam is, and the program will not install it. Changed the same day: it was allowed on arm64 | Tried in the ARM virtual machine (2027-01-01): registering worked, but Google's sign-in never did. Its page's main script (www.gstatic.com) was fetched in half a second, yet the page's renderer in Android's own WebView (AOSP 153, in the ARM64-only image) never got it, so the page never finished loading, and Google gave up after 90 seconds ("Something went wrong"). Not the network, the memory or the firewall: all were checked. Waydroid's issue #1919 reports the same on ARM64, fixed with Google's WebView, which comes only from Google Play. The target is x86 |
| Android's own desktop | Android shows its desktop in a window called `Waydroid` when it starts. labwc puts it away at once (`rc.xml`), and Albatross does not list it among the open windows | The developer found it confusing: it is Google Play that is used |
| Google's Assistant turned off | Each time a profile's Android has started, the Google app (`com.google.android.googlequicksearchbox`) is turned off in it (`android quiet`, `pm disable-user`), only in the profile's own Android while it runs | It opened by itself in the virtual machine and asked for sign-in; it is not Google Play, and takes memory |
| Nvidia | When Android would draw with Nvidia's graphics (the first render node is Nvidia's), it draws without the graphics card (`ro.hardware.gralloc=default`, `ro.hardware.egl=swiftshader`), set when installing | Waydroid cannot use Nvidia's drivers. Not tried: no such computer is at hand |
| A profile removes its own | A profile that is not an owner has **Remove** under Turn off: its own Android, with its apps and Google account, goes (`android clear`, once Android has stopped), and Google Play stays on the computer for the others | Before, only an owner could take anything away, and then everyone's |
| Too little memory | Before installing, a computer with less than 4 GB (3.5 GB as Linux counts it) is told that Google Play is slow with less and that signing in can fail | In the virtual machine with 2 GB, Android ran out of memory and stopped its own services |

Tried in the ARM virtual machine before it was limited to x86 (2027-01-01): installing from the backports, the download, the number and registering worked; signing in did not (see Only on x86). Not tried on Linux: anything on the x86 test computer, with keys, a finger and the controller; that the backports give Waydroid without more; Waydroid's download and its percent (`[Downloading]` read from its output); that each app comes in a window of its own and what the window calls itself (taken to be `waydroid.` and the package name); that the firewall lets Android's address and names through; that Android stops and the service with it; the number and registering; a locked encrypted profile; the memory.

## 2027-01-01: The guides finished

`HelpButton.qml`, `ShortcutsSheet.qml`, `GuideSheet.qml`, `GettingStarted.qml`, `FirstSteps.qml`, `WhatsNew.qml`, `Welcome.qml`, `shortcuts.js`, `guide.js`, `news.js`, `Main.qml`, `Prefs.qml`. What was left of later.md 52.

| What | How | Why |
| --- | --- | --- |
| The ? | In Settings too, and shows only what the app has. "(Later)" is gone | A choice that does nothing is in the way |
| Keyboard shortcuts | The app's own keys first, then those that work everywhere. The controller's buttons only while one is connected, with its own signs | A keyboard user is not led to press X |
| User guide | Twelve short chapters inside Albatross (`guide.js`), opened at the app one is in, under its ? (Settings too). Not under Settings, About, where it would be the same twice | Works without the network, and nothing is fetched |
| Pictures in the guide | Each part of the guide has a small moving picture beside a few words (`GuideShow.qml`): Esc held while the circle closes, Space opening the search, a hold and a drag, Alt+Tab and so on. Drawn in QML from the icons Albatross already has, no video. They move only while the guide is open and stand still with Reduce motion | The developer's wish: the tours were clear because they show where to press, while the guide was only text. Drawn pictures cost nothing to download or store, and stay right when the look changes |
| Tours | Emails seven steps, Files and folders eight, Settings six | The same `Tour.qml` as the others |
| Welcome in Emails and in Files and folders | The app's icon, name and three words drawn over one of Albatross's backgrounds | The developer has not painted pictures for these. A painted one can replace it |
| Getting started | In Squid and Emails: a list that ticks itself as each thing is done for real (`Prefs.startedSteps`), and leads to what can be opened | Shows what is left, without anything to tick off |
| Welcome to Albatross | After a profile's first login: network, language and time, accessibility, background, the home screen. What is set already is left out, a restricted profile is not asked for what it may not change, and Skip or Esc leaves the rest. Not again from Settings, About: it is for the first login | The network and regional settings are chosen in their own places, so it steps aside and goes on afterwards |
| What's new | Once after an update, when `news.js` has something for the new version. Not for a new profile. Before updating, **Details** by Albatross under Settings, About, Updates shows what is new in the version offered (`News.since` from the version that runs); without news for it, there is no Details | Written by hand, for the user. A version without news shows nothing. The developer's wish (2027-01-01): it belongs where a new version is offered, and Help under About went away |

Each new version with something to tell gets an entry in `news.js`. The first is for 0.8.4.4.

Tried only in the tests on the Mac.

## 2027-01-01: Accessibility: text size, contrast, transparency and motion

`AccessibilityChoices.qml`, `SettingsView.qml`, `Login.qml`, `Theme.qml`, `Prefs.qml`, `src/screens.cpp`. From later.md 53.

| What | How | Why |
| --- | --- | --- |
| Text size | The scale of the screen, 100, 115, 130 or 150 %, at once. Only the steps that leave at least 1000 by 560 points | Everything gets larger, Firefox and downloaded programs too. Scaling only Albatross's text would have meant changing hundreds of sizes, and left the other programs small |
| Not on the home screen or the login screen | Both are drawn to fill the screen whatever its scale, so text size does not change them, and it is not offered at login | It would do nothing there |
| High contrast | Darker text, clearer edges and stronger colours in `Theme`; takes Reduce transparency with it | One place for the colours |
| Reduce transparency | Solid surfaces (`Theme.glass`), and the blur behind the glass is not drawn | Also lighter on the graphics |
| Reduce motion | Times go through `Theme.ms`, which gives 0; moving pictures stand still, and the film at login is left out. The circle while holding, and the ring that turns while something loads, stay | Those two say that something is happening |
| WCAG 2.2 AA | A test measures the theme's colour pairs: at least 4.5:1 for text and 3:1 for the ring of focus, and 3:1 for edges with High contrast | So that a later change of colour cannot break it unseen. It measures the pairs listed, not every text over a picture |
| At login | The button opens the same three switches, and is reached with the keys and the controller: Down from the last profile | It was empty, and only for the mouse |
| No screen reader yet | Orca, speech-dispatcher and espeak are held off | The developer's choice: they seem to take much room. To be measured against the 500 MB first |

Downloaded programs follow text size, but not the other three.

Not tried on Linux: the scale with labwc, with one and two screens, and that the strip and the windows follow. The choices at login were still there after a restart in the virtual machine (2027-01-01).

## 2027-01-01: Measured in the virtual machine

The arm64 virtual machine with 4 GB, Albatross from `main` after 0.8.4.4, signed in as the developer, with `/usr/libexec/albatross/memory` and, for root's programs, PSS from `/proc`. A first reading: the test computer is x86 and has a real graphics card, and that is what counts for goals.md.

| What | Measured | What it means |
| --- | --- | --- |
| Idle, two minutes after signing in | All programs 477 MB, of which Albatross 163, greetd 97, labwc 62, the WhatsApp helper 30, the portal 18 | greetd was the surprise (below) |
| Inks, an empty document | Albatross 202 MB | |
| Inks, written in with Swedish and English | Albatross 225 MB | Spell check takes 23 MB for the two (later.md 47) |
| VLC, an X program | Xwayland 48 MB while it is open; gone when it closed | Xwayland only when needed (later.md 18) |
| Firefox on a news site with many ads | 681 MB with uBlock Origin, 1016 MB without | uBlock saves about 335 MB there (later.md 29) |
| Settings and Files, one screen | Albatross 258 MB; 289 MB with each in a window of its own | The windows cost 31 MB (later.md 38) |
| The choices at the sign-in screen | Still there after a restart | later.md 53 |
| Twelve tabs in Firefox with Inks and Cells, the machine set to 2 GB | With swappiness 100: 1487 MB in zram, packed to 408 MB, 163 MB free; with 60: 1217 MB, 245 MB free, half the swapping. Nothing ended; both smooth | 100 stays until the test computer has been tried (later.md 18) |

| Decided | How | Why |
| --- | --- | --- |
| Small stacks in greetd | `LimitSTACK=1M:infinity` for greetd (`greetd-service.conf`); the session and the login screen set the usual 8 MB back (`ulimit -S -s` in `session` and `greeter`) | greetd locks all its memory (`mlockall`, so that passwords never reach the swap; it stops if it cannot). pam_fscrypt, written in Go, starts threads in it, and each thread's whole stack was then kept in memory. The process that holds a session took 96 MB, for every profile, encrypted or not; with 1 MB stacks 55 MB. What is left is mostly a table Go sets aside (32 MB), kept for the same reason; it goes only if pam_fscrypt is not in greetd, which is how encrypted profiles are opened |

## 2027-01-02: A keyring for the passwords apps save

Found in the virtual machine after installing Claude and ChatGPT: Claude could not keep its sign-in ("Electron safeStorage encryption is not available on this system"), as there was no keyring. `distro/package/package.cmake`, `shell/src/keyring.cpp`, `shell/system/profiles.cpp`

| What | How | Why |
| --- | --- | --- |
| GNOME Keyring comes with Albatross | `gnome-keyring` and `libpam-gnome-keyring` are needed by the package. greetd's PAM already asks for it (`pam_gnome_keyring.so` in `/etc/pam.d/greetd`), so it is opened with the profile's password at sign-in | The developer's choice. Apps built on Electron or Chromium (Claude, ChatGPT, VS Code, Slack, Discord, browsers) and GTK apps keep their sign-ins there; without it some cannot keep one at all and others keep theirs unencrypted. It makes no network connection. Some MB on the disk and in memory; it brings GTK 4, loaded only if it has to ask for a password |
| The keyring's password follows the profile's | When a profile changes its own password, Albatross gives the login keyring the new one over its bus (`ChangeWithMasterPassword`), having both. If that fails, it is written to the journal, and the keyring asks for the old password the next time | `chpasswd`, as root, does not have the old password, which the keyring needs. Without this the keyring would not open by itself after a change, and apps would ask for a password nobody expects |
| A new password from an owner removes the keyring | `profiles reset` removes `~/.local/share/keyrings` as the profile itself (`runuser`), never as root. The window says "Apps ask <name> to sign in again." | It is locked with the forgotten password and cannot be opened. Removed as the profile, so that a link in its folders cannot lead root to remove something else |

| Chromium told which keyring | `GNOME_DESKTOP_SESSION_ID=this-is-deprecated` in `environment.sh` | Apps built on Chromium (Electron) choose GNOME Keyring only on a desktop they know, and "Albatross" is not one: Claude then warned that its secrets were kept unencrypted. GNOME sets this variable for older programs, and Chromium still reads it. Calling the desktop GNOME in `XDG_CURRENT_DESKTOP` would also change which portals are used and how GTK apps behave |

Tried in the virtual machine (2027-01-02): the first sign-in after installing makes `login.keyring`, but it cannot be used until the next sign-in, a known fault in GNOME Keyring (GNOME issue 151, Debian bug 1035061); from then on Claude keeps its sign-in, and with the variable it gives no warning. On a new computer the keyring is made at the profile's first sign-in, so the fault shows only once, when the first app saves something. Not tried: an own password change with the keyring open.

## 2027-01-02: Another program's window, known and brought forward

| What | How | Why |
| --- | --- | --- |
| Chromium's folder is left out of a window's name | `OtherWindows::update` takes away " (/…)" at the end of an app id | Chromium and the apps built on it add the folder they keep their data in when it is not the usual one: ChatGPT's window is "chatgpt (/home/…/.config/Codex)". Without this Albatross did not know the window was ChatGPT's, and showed a plain picture for it in the list of open apps |
| An app that is open already is brought forward | Pressing a Flathub or Debian app whose window is there brings that window in front (`OtherWindows.activateApp`), as for Cloud games | Started again, such an app takes as long as the first time before it hands over to the window it has: seen with Claude in the virtual machine |

## 2027-01-02: Claude and ChatGPT in Albatross

The developer wanted the AI assistants to feel part of Albatross without an API: no keys, no account that Albatross keeps, and nothing sent by Albatross itself.

| Decided | How | Why |
| --- | --- | --- |
| An AI button by the bird | A round, animated picture (the developer's) in the arc over the half circle, between the volume and Settings, in the same white rim as the others; the six are spread 26 degrees apart (`CornerButtons.qml`). It moves while pointed at or highlighted, and stands still at its first picture otherwise and with Reduce motion. `AnimatedImage` with `cache: false`, so its 16 pictures are not all kept | The developer's sketch. Reached like the other buttons by the half circle: keys, finger and controller |
| Two boxes, then the app and Ask | `AssistantSheet.qml`: Claude and ChatGPT as boxes; a box leads to "Install the app", which has to come, and "Ask … in Albatross", which can be turned off, with a small moving picture of Ask (`GuideShow`, "ask") and what the company collects; the owner's password last, in a step of its own. The same window from **Settings, AI assistants** | The developer's flow; the password last as for the other installations |
| The makers' own apt sources | `/usr/libexec/albatross/assistants` adds the source under the name, key path and contents that the maker's package itself uses (`claude-desktop.list`, `chatgpt.sources`), so the package takes it over without a second one; with the keys shipped in `distro/package/keys` (Claude's fingerprint `31DD DE24 DDFA B679 F42D 7BD2 BAA9 29FF 1A7E CACE`, ChatGPT's `3BFA 0E4A E8B8 CC16 A2D9 BA68 4A3B 4A56 6C46 60E4`). Only that list is fetched. An app already installed, by hand or otherwise, is left as it is, and a source already there is not added again | Two sources for the same address with different keys stop `apt` altogether. The apps are the makers' own builds, updated with Debian's updates. Debian's own packages still come from Debian (`albatross.pref`) |
| Ask hands over, nothing more | `Assistants.link`: Claude `claude://claude.ai/new?q=…`, ChatGPT `codex://threads/new?prompt=…`, started as the app's own command (`Packages.openLink`). In Search a row "Ask Claude" under what is found here; in Inks a button by On Deck, with ready choices (More formal, Shorter, Simpler, Fix spelling, Translate to English) or a question of one's own. The open window comes in front | Tried in the virtual machine: both links write the question in and wait, whether the app is running or not. ChatGPT's web address (`chatgpt.com/?q=`) opened the app's browser of its own, signed out, and sent the question at once |
| The answer put back in Inks | While asking, the column at the left (in place of the table of contents) shows what was asked about; when something new is copied and that text is still there as it was, it shows the answer there with "Put in place" (`AskPanel.qml`). The answer is read as the app copies it, HTML or else Markdown, and put in with its lists, bold, italic, links and colours, in the font and size of the text it replaces; a quote without its marks, grey as the app shows it, and an empty line between paragraphs (`Document::putAnswer`) | Without an API the answer lives in the app; copying it is one step, and Inks does the rest |
| Web links to Firefox | `/etc/xdg/mimeapps.list` makes Firefox the default for web pages and takes ChatGPT's app away from web links, spreadsheets and Office documents | ChatGPT's package says it opens all of these, and became the browser for every link another program opened. `xdg-open` still ignores what is taken away for the documents (later.md) |
| No API | Not built | It would need a key or an account that Albatross keeps, and every question would be a connection from Albatross itself |

What Anthropic and OpenAI collect (`collectors.js`) was read from their privacy policies on 2027-01-02.

## 2027-01-02: One look for guides and help

`AlbatrossGuide.qml`, `src/roundpicture.cpp`, `src/frost.cpp`, `Tour.qml`, `FirstSteps.qml`, `WhatsNew.qml`, `GettingStarted.qml`, `AboutSheet.qml`, `GuideSheet.qml`, `ShortcutsSheet.qml`, `ServiceTabs.qml`. From the developer's "Guide & Help Kit". The words, the logo and the colours stay as they were.

| Decided | How | Why |
| --- | --- | --- |
| One window for them all | `AlbatrossGuide.qml` has the frame, title, words, picture, progress, buttons and cross. The tours, Welcome to Albatross, What's new, Getting started, About, the user guide and the keyboard shortcuts are made of it, each with only what is its own inside | The kit: one shared component, not one for each kind |
| Where the picture is | `layout`: "panorama" above the words, "left" beside them, "centered" for a symbol in the middle, or "plain". A tour's step that lights nothing has a picture of nature with its small pictures on it | Variety within one look. The pictures are Albatross's own backgrounds, read at the size they are shown in |
| Measures | Corners 16, inside 24, soft transitions of 160 to 220 ms, dots beside "1 of 8". As wide as its kind needs, and as high as its words | The kit's, as starting points |
| Frosted glass | What is behind is pictured once, 320 pixels wide, as the guide opens, and blurred by `Frost` as for the open apps; the page's colour at 80% over it. Worked out again only while the card moves. The picture is let go when it closes | The developer's wish. No graphics effects, so nothing new is needed and it costs nothing while it stands still |
| Turned off with Reduce transparency | Solid at once, also a guide that is open, and nothing is pictured. High contrast does the same. The setting now says "Solid surfaces in place of frosted glass." | One choice for all that is seen through, not one for each |
| The cross | Closes only the guide. Reached with the keys where there are no buttons; otherwise End tour, Skip or Done do the same. Holding Esc or the albatross is still the only way out of an app | CLAUDE.md, principle 2 |
| The painted welcome pictures stay | `Welcome.qml` is unchanged | The developer's pictures, and the kit's "immersive" layout |
| Not done | "Try it yourself" and "Resume guide" from the kit. Warnings, confirmations and password windows keep `Sheet.qml` | Functions, not looks; and not guides |

Tried only in the tests on the Mac.

## 2027-01-02: Several files at once, and a list that stays

Replaces the decision of 2026-12-17 that only Ctrl and a click marks several files.

| What | How | Why |
| --- | --- | --- |
| A circle before every file | A press on it marks the file; after that a press anywhere on a file or folder marks it too. A large folder has its circle under the pointer, and always while several are chosen; its menu has **Select** | The developer needs to remove and move several. The circles are seen without knowing any key, and work with a finger |
| **Select several**, beside the choice of view | Begins it with nothing marked, and ends it. **Select all** and **Select none** are shown meanwhile | With a controller, which has only the arrows, Enter and Esc |
| Keys | Space marks a file (before: went to Open, as Enter still does), Shift with the arrows or a click marks a row of them, Ctrl+A all, Esc none | As in other systems |
| **Remove forever** in the trash is in the preview | Under the chosen file, or the name of the chosen folder. Put back and Empty are still above the list | The developer's wish: one sees what it is that goes for good |
| The list stays where it is | `list.hold` and `list.restore` in `FileManager.qml`; the trash and On Deck with `keepPlace` | Qt's `FolderListModel` takes away every row and puts them all back when a file comes or goes, so the list went to its top. Now it stays, on the next file, also when another program adds or removes one |

Not done: several at once in the trash and on cloud drives. Not tried on Linux.
