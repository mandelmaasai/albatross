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
| Mail is called Robin Email. Each service (Gmail, Outlook, Proton Mail, iCloud Mail, Yahoo Mail) is a tab with its own web mail, as the chats are in Squid | Gmail and Outlook have since got a view of their own, see below; the others are still web mail |
| On Deck takes the place of Photos in the ring. It lists what is marked to be dealt with: files and folders from Diggy, mail and chats through a button in Robin Email and Squid, and notes of one's own. A blue number on its icon tells how many are left | One picture of what needs doing |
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
| Sign-ins use OAuth, except Gmail, which uses an app password. Users register their own app with each company | Albatross never sees those passwords. A registration of Albatross's own is needed before others than the developer can use it easily |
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
| The power button unfolds Log out, Restart and Shut down around it, and each of them has to be held. Holding the power button itself logs out | The same hold as for closing an app, so that nothing is turned off by mistake |
| Restart and shut down use `systemctl` | It is in Debian already, and asks no administrator's password of the person at the computer |
| Icons are moved by holding and dragging, or by holding Enter and using the arrows. One put on another changes places with it. The places are kept per profile, and Settings puts the ring back | Every way of steering can do it, and no icon can hide another |
| Enter and Space open an icon when the key is let go | Holding the key has to be told apart from pressing it |
| Clicking On Deck shows the six latest things on it around the icon, and All | One click to the thing itself, like the recent documents of Inks |


- **Cloud services and stores:** Chrome, Play Store, Google Drive and OneDrive (in the sketch) are not preinstalled. Users add what they want. Play Store would also need a heavy Android layer on Linux.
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
| A small program without Qt (`shell/system/profiles.cpp`) is all that runs as administrator. sudo lets the login screen create profiles with it, and a profile change its own password | A profile that is logged in cannot make users, and what runs as administrator is short enough to read |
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

Holding Esc does not work inside other programs. Neither the memory nor the strip on a real screen has been tried.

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
- Should Albatross register its own app with Microsoft, Google and Dropbox?

- How should the web pages in Squid, Robin Email and Diggy work on Linux? The tabs on the Mac use Apple's web engine. Carrying an engine on Linux is heavy, and separate Firefox windows would not be tabs inside Squid.
- How much memory do the chats need? WhatsApp in particular may be heavy on a 2 GB computer.

- Which old computer will be used for testing?
- Is there a gamepad to test with?
