# shell

The Albatross interface, written in Qt 6 / QML with some C++. It is a prototype: **Web**, **Diggy** (files), **Inks** (the word processor), **Cells** (a simple spreadsheet), **Emails**, **On Deck** (what there is to do, in a table with due dates, status and sections), **Squid** (chats), **Apps** (from Flathub or Debian, turned on in Settings, Linux only) and **Settings** work, **Tick Tock** shows the time in its icon. Each app installed from Flathub has an icon of its own among them and opens in a window of its own.

## Running on the Mac

Qt is needed once, and Go for WhatsApp's own view:

```bash
arch -arm64 /opt/homebrew/bin/brew install qt go
```

Then, from the root of the repository:

```bash
./run.sh        # build and start
./run.sh test   # build and run the tests
```

Quit with Cmd+Q.

At the first start you create your profile: a name and a password. It takes over the documents, settings and linked services that are already there. Later you log in at the start, and sign out, or lock the screen, from the power button on the home screen or by holding Esc there. The first profile is an owner. An owner adds the others, up to 5, under **Settings, Profile**, with their own password, and presses one there to choose what it may do (**Owner**, **User** or **Restricted user**) or to remove it. Each has its own documents, settings, accounts and chats.

Installed on Linux, each profile is a user of the system (see `distro/README.md`). On the Mac and from a build folder it is a stand-in: the password closes Albatross, not the files. If you forget it, remove `~/.config/albatross/profiles.json` and the profiles are made anew. The first one gets the same files back; the files of the others stay in `~/.local/share/albatross-profiles` but have to be moved by hand.

## Documents

Diggy and Inks only see the folder `~/Albatross`. It is created empty the first time. Put pictures there to insert them into a document.

Inks saves **DOCX**, or plain **TXT** with no formatting. Cells saves **XLSX**, which keeps the formatting of cells, or **CSV**. The kind of file and the name are changed in the window that the pencil after the name opens, where what would be lost is said before Save. A DOCX or XLSX made by another program is not written over: changes are saved in a copy. From such files, what Inks and Cells cannot show is left out of the copy, such as the layout of tables, charts and all sheets but the first. Older HTML documents stay HTML.

Email accounts and cloud drives need a sign-in that is set up once; see [docs/accounts.md](../docs/accounts.md). The tests use stand-in servers. Google Drive, Outlook, OneDrive and Dropbox have been tried with real accounts.

What is deleted goes to the trash, `~/Albatross/.trash`, and is no longer among the recent documents. Diggy shows the trash below the folders: **Restore** puts a thing back where it was, **Delete forever** and **Empty trash** ask first.

## Controls

In every app, hold Esc, or hold down the albatross button, until the circle around it is closed (0.8 seconds). Letting go earlier cancels. Dialogs and menus close at once with Esc, and the function window of Cells also has a Close button.

| Where | Keyboard | Mouse |
|---|---|---|
| Home screen | Arrows or Tab to move, Enter to open. Hold Enter until the icon lifts, move it with the arrows, Enter puts it down and Esc takes it back. Put on another icon, it asks to make a group; Enter on a group opens its apps in small icons | Point and click. Hold an icon down for a moment, or drag it, to move it; put on another it makes a group; **Settings, Appearance** puts them back in the ring |
| Scrolling | | The page follows the fingers, as on a phone. The other way, as on computers before: **Settings, Devices, Mouse, Scroll the other way** |
| Search (at the top of the home screen) | Space, wherever one is on the home screen, or arrow up from the top icons and Enter. Type, choose with up and down, Enter goes there, Esc closes | Click or touch the box, type, click a result. Below what is on the computer are searches suggested by DuckDuckGo, which open in the browser; under **Settings, Search** one can choose Google instead or turn it off |
| Volume | Left from the icons furthest left gives its button, Enter brings out the rest. Up and Down go to plus and minus, Enter presses (held, it goes on), Left goes to the one that turns the sound off, Esc folds them | Click the button furthest left by the half circle, then plus or minus, or drag the circle on the line between them. The one furthest left turns the sound off and on; while it is off, the button is red |
| Volume in a program that plays sound | The volume keys | Plus, minus or the circle between them, in the strip above it. They are there only while it plays |
| Settings, network, battery and power, around the black half circle | Left from the icons furthest left gives the volume and then these, Down from the lowest the power button; Tab past the last icon gives them all. Arrows go along the arc. Enter opens Settings or Wi-Fi; the battery only shows how things are, and a notice tells when it is at 20, 10 and 5 percent. Enter on the power button brings Lock, Sign out, Restart and Shut down | Click. The power button brings Lock, Sign out, Restart and Shut down |
| Lock, Sign out, Restart and Shut down | Hold Esc on the home screen until the circle around the bird is closed. Lock is highlighted, so Enter then locks. Arrows and Tab choose, Enter does it, Esc closes | Click the power button, then one of the four. A click beside the band closes it |
| The locked screen | Type the password and press Enter | Click the keyboard button in the lower left corner and type on the screen |
| Wi-Fi | Up and Down between networks, Enter connects, or disconnects the one in use; type the password and press Enter; Esc takes back the question. Under the network in use an owner has **Trust this network**, which asks for the password | Click a network, then **Connect**; **Look again** looks for more |
| Keyboard on the screen (turned on under **Settings, Devices, Keyboard**) | While searching: arrow down past the results to the button above the half circle, Enter, then arrows and Enter on the keys; Esc closes it | Click or touch the button, then the keys |
| Volume keys | Raise, lower and silence; the new volume shows in the top right corner for a moment | |
| Web | Cmd+L address bar, Enter to go | Back, address bar |
| Diggy | Tab between the drive tabs, +, tree, buttons, breadcrumb and list; arrows to move; Enter on a folder opens it, on a file goes to **Open** or **Open with…** and the buttons beside them; Right from the list goes to the pencil, **Move…** and **Remove** on the Preview card; Backspace to go up; F2 renames, Delete deletes, Space opens the menu of a folder; the trash is below the last folder in the tree | Click a folder to open it. Click a file to choose it and see it on the Preview card. Open, Open with… and On Deck are above the list; the pencil after the name renames, and Move… and Remove are at the bottom of the card; Ctrl and a click marks several. The three dots beside a folder in the tree rename, move or delete it. Drag onto a folder or a step in the breadcrumb to move; a tab shows a drive, + adds cloud drives |
| Cells | Arrows to move, Shift+arrows to mark several, type or Enter to write in a cell, Tab to the right, Esc takes back, Cmd+Z, Cmd+C, Cmd+V, Cmd+B, Cmd+I, Cmd+U; Shift+F3 for the functions; Shift+Tab from the first column to the toolbar, where the A and the bucket open a grid of colours (arrows, Enter) | Click a cell, click again to write. Drag, Shift+click or pull the dot in the corner to mark several. The toolbar formats what is marked |
| Apps | Arrows between the tabs, the search, the rows and their buttons; Enter presses | Click Install or Remove. An installed app is opened from its icon on the home screen |
| A notice in the corner | Ctrl+Enter goes to what it is about. It never takes the highlight | Click or touch it to go there, the cross to take it away. It stays while the pointer rests on it |
| On Deck on the home screen | Enter shows the six latest things, arrows or Tab between them, Esc closes them | Click On Deck, then a thing to go to it, or All |
| On Deck | Arrows, Enter opens, Space ticks off, Delete takes off the list | Click to open; the circle ticks off, ✕ takes off; + New writes a note |
| Settings | Up and Down between topics, Right into the choices, Left back, Enter to choose | Click |
| Regional settings (in Settings) | **Choose another time zone**: Left and Right between the parts of the world, Up and Down through the places, Enter chooses, Esc closes. **Set the date and time**: Left and Right between the numbers, Up and Down change them, Right past the minutes to **Set the clock** | Press a part of the world, then a place. Press the arrows above and below a number, or hold them |
| Squid | Tab between the tabs and +, Enter to show one, Down into it; arrows in the list of services, Esc closes it | Click a tab or + |
| Emails | Tab between the tabs and Settings, Enter to show one, Down into it | Click a tab or Settings |
| An email account | Arrows in the inbox, Enter reads, Right and Left between Reply, Star (Flag in Outlook) and Remove, Down scrolls the mail | Click a mail, then Reply, Star or Remove; the pen writes a new mail, the arrows in a circle fetch again, the gear opens Settings |
| An email account (the gear in Emails, Manage accounts) | Enter on the three dots, then Up and Down between Rename, Sign in again and Remove | Click the three dots |
| The gear and the ? in an app's top bar | Tab or Right to them, Down or Enter opens the list, Up and Down along it, Esc closes | Click or touch them |
| Writing a mail | Tab from the text to the files, then Attach, Signature, Discard and Send; Left and Right between those buttons; Enter or Delete on a file takes it out of the mail. In Attach: arrows, Enter opens a folder or chooses a file, Left or Backspace goes up, Right to Attach | The clip for files, Signature for the signature, ✕ takes a file out |
| WhatsApp | Arrows in the chats, Enter opens; type and Enter to send; Left to the emojis and Picture; Up to the messages, Enter puts one on deck, or opens a picture or GIF | Click a chat; click a message for + On Deck, or a picture to see it; 🙂 for emojis, Picture to send one |
| A cloud drive | Arrows, Enter opens a folder or goes to **Open**, Space chooses a folder, Backspace goes up | Click a folder to open it, a file to choose it; the three dots choose a folder |
| Inks on the home screen | Enter shows the recent documents, arrows or Tab between them, Esc closes them | Click Inks, then a document or New |
| Inks | Saves by itself; Cmd+B, Cmd+I, Cmd+U; Ctrl+Alt+0 to 4 chooses Normal or Title 1 to 4 (also in the list first in the toolbar); Shift+Tab from the text to the toolbar; Tab from the text to the Table of contents, where Up and Down choose and Enter goes to the title; the table button adds a table, where typing, Enter, Tab and Shift+F3 work as in Cells, and bold, italic, underline, font, size and placing in the toolbar (also Ctrl+B, I and U) apply to the marked cells, Tab after the last cell leaves it, and the arrows on the handle in its buttons move it (left and right across, up and down past a paragraph), Alt and left or right make a column narrower or wider, and the corner or Size changes the rows and columns; a picture is chosen with a click and moved with the arrows or its handle; Backspace after a table or picture, or Delete before it, chooses it; the A and the bucket give the letters and the cells a colour; the brush in the toolbar takes the look of the cursor, and gives it to the text or the cells that are chosen next; one button for placing the text opens a list of Left, Middle, Right and Both sides; chosen text goes to On Deck with its icon or Ctrl+Shift+D | Toolbar. Click a title in the Table of contents to go there |

Once you have clicked inside a web page, the keys go to the page.

There is no gamepad support yet, and touch is untried.

## Contents

- `Main.qml` window, home screen and the opening of apps
- `Theme.qml` the colours of the interface; `fonts/` and `src/fonts.cpp` its typeface, Poppins, and small cuts of Noto for the word "new" (`NewWords.qml`)
- `SearchBox.qml` the search box at the top of the home screen (apps, Settings topics, the names of files in Diggy, and with `src/suggestions.cpp` searches on the internet)
- `Ring.qml` the ring of apps (listed in `apps.js`), the half circle with the name in it, the small icons for recent documents and things on deck, and the turning ring and notes of apps that are open or playing (`src/sound.cpp` asks PipeWire what plays)
- `ArcText.qml` the name, and the date, written in an arc at the top of the circle around the bird
- `CornerButtons.qml` the volume, Settings, network, battery and the power button by the bird, with `src/power.cpp` for restart and shut down. Only on Linux is the computer itself turned off or restarted; on the Mac, Shut down quits Albatross and Restart starts it again
- `PowerMenu.qml` Lock, Sign out, Restart and Shut down on a band over the blurred home screen (`src/frost.cpp` blurs a small picture of it once)
- `LockScreen.qml` the locked screen. Installed on Linux it is in `LockWindow.qml`, a window over every other on each screen that takes all keys (`OtherWindows::placeCover`); on the Mac it covers Albatross's own window. The password is checked by `profiles unlock` (`system/profiles.cpp`). `src/power.cpp` has the computer wait until the screen is locked before it sleeps
- `src/status.cpp` whether there is a network and how the computer is powered
- `WifiView.qml` and `src/wifi.cpp` wireless networks, through NetworkManager's `nmcli`; `WifiPicture.qml` connecting to one, as a picture
- `src/gamepad.cpp` game controllers through SDL: the keyboard of Albatross while it is in front, and the middle button held over other programs (`WindowStrip.qml`); `GamepadPicture.qml` what the buttons do, under Settings, Devices
- `src/bluetooth.cpp` Bluetooth under Settings, through BlueZ's `bluetoothctl`; `BluetoothSheet.qml` the search, where a device is paired
- `src/sound.cpp` the volume, changed by `distro/package/volume`, which both the window manager and Albatross run. `VolumeBar.qml` shows it for a moment when the keys are used, `VolumeTrack.qml` is the line with the circle, and `VolumeControl.qml` that line with minus and plus in the strip over a program that plays sound. On the Mac `run.sh` uses `distro/volume-mac.sh` instead, which changes the volume of the Mac
- `RecentDocuments.qml` asks for those documents
- `Cells.qml` and `src/spreadsheet.cpp` the spreadsheet
- `MailClient.qml`, `src/mailbox.cpp` and `src/mime.cpp` an email account: Gmail, iCloud and Yahoo (IMAP and SMTP) or Outlook (Microsoft Graph). `Mails.qml` is the list of accounts, and `AddMailSheet.qml`, `MailSignIn.qml` and `MailAccountSheet.qml` add, rename, sign in again and remove them, from the gear in Emails. `AttachSheet.qml` chooses files to send, from the computer and the cloud drives
- `CloudView.qml`, `Cloud.qml` and `src/clouddrive.cpp` OneDrive, Google Drive and Dropbox
- `SignIn.qml`, `SigningIn.qml`, `Field.qml` and `src/accounts.cpp` signing in; see `docs/accounts.md`
- `ChatClient.qml`, `WhatsApp.qml` and `src/courier.cpp` WhatsApp. `ChatSheet.qml` turns a chat on, from Add account under the gear in Squid (and links WhatsApp there). `ServiceBanner.qml`, the bubbles going between the services and the app's picture, is at the top of the welcome and of About in Squid and Emails
- `Login.qml`, `ProfileSettings.qml` (one's own, under one's name in Settings), `ProfileList.qml` (Profiles: the others, for an owner), `src/profiles.cpp` profiles; `AddProfileSheet.qml` (name and role, password and encryption, the owner's password) and `ProfileSheet.qml` (role, encryption, removing, then the password) are steps in a window; `RoleChoice.qml` the four roles as boxes, `CheckBox.qml` a box to tick, `LinkButton.qml` a choice that looks like a link and `PictureChoice.qml` a box with a picture and a name to choose (backgrounds, parts of the world). `DiskSheet.qml` encrypting the whole disk under Diggy, not built yet
- `CodeSheet.qml` turning the code from the phone on and off, with `system/totp.h` (the codes) and `src/qrcode.h` (the square for the camera)
- `ScreenKeyboard.qml` the keyboard on the screen, `keyboards.js` the languages, and `src/keyboard.cpp` which tells the window manager. `src/typing.cpp` writes what is pressed on it in a field; with Touch keyboard on (`TouchKeyboardToggle.qml`, in Settings and on the keyboard) it comes by itself, and over other programs it is their input method (`src/waylandtyping.cpp`) in `KeyboardWindow.qml`
- `ChoiceHandles.qml` choosing with a finger: a double tap on a word, and handles to drag. `src/waylandclipboard.cpp` keeps all that is copied, through the window manager
- `src/greetd.cpp` logging in, and `system/profiles.cpp` the program that makes users, when installed
- `src/escapekey.cpp` Esc held over another program's window, which closes it as the strip's button does (`WindowStrip.qml`). It is told of Esc by `system/keys.c`, a small helper that reads the keyboards and says only when Esc is pressed and let go
- `system/pad.c` gives an Xbox controller over Bluetooth the usual layout of a controller, so that its right stick and triggers work in Firefox and games. Started by udev and systemd for each such controller (`distro/package/pad.rules`)
- `src/firefoxlook.cpp` puts `firefox/userChrome.css`, larger buttons and fewer of them, in each Firefox profile
- `StoreBoxes.qml` the four app stores as boxes in Settings, Apps, each with its picture from `images/stores`, and `StoreSheet.qml` the window about each, where it is set up (Steam: Next, then Install)
- `src/cloudgames.cpp` starts Cloud games: Microsoft's page for Xbox games in Firefox with a profile and a window name of its own
- `UpdateSettings.qml` and `src/updater.cpp` Check for updates under Settings, About: Albatross, and Debian's updates with Firefox among them; what is found is shown as a table of name and description, and `UpdateSheet.qml` asks for the password and says what is installed; the work is done by `distro/package/update`. Last in it the switch Automatic updates, and Settings, which opens the window `AutomaticUpdates.qml` (System, Firefox, Apps). `FirefoxSheet.qml` asks whether to update Firefox when a newer one was found as it started
- `TimeZoneSheet.qml`, `TimeSetSheet.qml` and `src/timezones.cpp` the time zone and the clock under Settings, Regional settings, through `timedatectl`. Both are chosen only by pressing, so that the installation can use them too
- `src/spelling.cpp` spell check with Hunspell and the dictionaries in `/usr/share/hunspell`, read the first time a word is checked; `src/marks.cpp` the marks of Search in Inks; the wavy lines are drawn by `Editor.qml` in Inks, by `SpellLines.qml` in a mail and the cell being written in, and by `Cells.qml` in its cells. `src/firefoxlook.cpp` gives Firefox the same languages and words. Without Hunspell Albatross is built without spell check; on the Mac: `arch -arm64 /opt/homebrew/bin/brew install hunspell`. `SpellingPanel.qml` and `SearchPanel.qml` are the columns under the gear in Inks and Cells (Spelling is also beside a mail being written); `SpellLanguageSheet.qml` adds a language under Settings, Regional settings, and `languages.js` lists them. The tests use the small dictionary in `tests/dictionaries`
- `dates.js` writes dates as chosen under Settings, Regional settings
- `TerminalView.qml` and `src/terminal.cpp` the terminal. It needs libvterm; on the Mac: `arch -arm64 /opt/homebrew/bin/brew install libvterm`. In it, hold Esc to close and press it shortly for Esc; copy and paste are Ctrl+Shift+C and V (Command+C and V on the Mac)
- `courier/` the helper that speaks WhatsApp, written in Go. It is built if Go 1.26 or newer is installed; the first build downloads the libraries it uses
- `src/docx.cpp`, `src/xlsx.cpp`, with `src/office.cpp` and `src/zip.cpp`, the DOCX and XLSX files
- `AppBar.qml`, `DocumentBar.qml`, `Breadcrumb.qml` the top bar of Diggy, Inks and Cells
- `HelpButton.qml` the ? at the far right of the top bar of Emails, Diggy, Cells, Inks, On Deck and Squid, with its list in `DropMenu.qml`, which the gears of Emails, Squid and Diggy also use. `AccountsSheet.qml` adds and removes their accounts. `Tour.qml` is Take a tour under the ?, one thing lit at a time with a card beside it, so far in On Deck, Inks, Cells and Squid. `Welcome.qml` is the picture that Inks, Cells, On Deck and Squid greet with when opened (`images/welcome/`, made from `design/welcome/`), with Take a tour and Skip; `AboutSheet.qml` is their About, the same picture without its buttons
- `OnDeck.qml` On Deck, with `Deck.qml` (the list, kept in `~/.config/albatross/ondeck.ini`) and `DeckSheet.qml` (a name for a new task), `TaskSheet.qml` (the window of one task), `DeckLever.qml` (the status lever) and `SortHeader.qml` (column headings)
- `drives.js`, `chats.js`, `mail.js`, `ServiceIcon.qml`, `WebPage.qml` cloud drives, chats and mail
- `ServiceTabs.qml` the tabs of `Squid.qml` (services on the web) and `Emails.qml` (email accounts), with the welcome when there are none and About. `SignatureSheet.qml` the signature, in Emails
- `Glass.qml` and `src/frost.cpp` the blurred circles around the bird and the buttons by it
- `HomeButton.qml` the albatross button and its circle
- `SwitchButton.qml` the button beside it, which asks (through `Switching.qml`) for the list of open apps; `Switcher.qml` is that list, a row of cards, with a reddish Close under each app, and Switch screen when the screens are extended. `Main.qml` keeps the open apps (`sessions`, at most `mostOpen`) and, with `OtherWindows`, the windows of other programs
- `src/screens.cpp` the screens and what they show, set up through `src/waylandscreens.cpp`; `DisplaySettings.qml` is Settings, Display, with `ScreenArrangement.qml` (where the external screen stands), `ScreenNameWindow.qml` (each screen's name in its corner meanwhile) and `BackdropWindow.qml` (the background of a screen Albatross is not on)
- `Browser.qml` web page with address bar (prototype on Mac only)
- `FileManager.qml` Diggy, with `Pane.qml` (its cards), `CreateButton.qml` and `FilePreview.qml` (the chosen file)
- `src/roundicons.cpp` makes the pictures of apps from others round
- `InkTable.qml` a table in Inks, with its own Spreadsheet, and `InkPicture.qml` a picture, each over a paragraph of its own in the text (`src/inkobjects.h`)
- `Login.qml` the login screen, with `images/logo.svg`
- `src/storage.cpp` the sizes behind the pie of the disk in Settings
- `Editor.qml` Inks, with `ToolButton.qml`, `Choice.qml`, `AlignChoice.qml` (the one button for placing the text), `ColorChoice.qml` (a colour for letters or behind a cell, also in Cells), `Tip.qml` (a short word below a button), `Sheet.qml` and `ImagePicker.qml`
- `BarButton.qml` button for bars and dialogs
- `images/services/flathub.svg` the Flathub logo, unchanged, from Flathub's website repository (github.com/flathub-infra/website), licence CC BY-SA 4.0
- `Jobs.qml` what is being added, removed, updated or started, shown by the ring (`ProgressCircle.qml`), a notice and before shutting down (`BusySheet.qml`, `FailedSheet.qml`). How far it has come is read from apt (`src/progress.h`) and, for Flathub, from `system/flatpak-install.c`
- `Software.qml` a store under Apps (Flathub or Debian packages), `InstalledApps.qml` what is installed, under Settings, Apps, and `DebianSheet.qml` the password for Debian's packages; with `src/flathub.cpp`, which runs `flatpak` and limits what the apps reach, and `src/packages.cpp`, which asks `distro/package/packages` for Debian's own apps and for those installed by hand (installing and removing need the profile's password)
- `IconChooser.qml`, `GroupSheet.qml` and `images/glyphs/` the colour and symbol for a group or an app without an icon
- `RenameSheet.qml` the window of the pencil in Inks and Cells: name, kind of file and what a change would lose
- `PortalDialog.qml` and `src/filechooser.*` Open and Save for programs from Flathub, as the portal's FileChooser (see decisions.md, 2026-12-18)
- `src/showinfolder.*` Show in folder from other programs, such as the downloads in Firefox, opens Diggy there (see decisions.md, 2026-12-21)
- `images/services/debian.svg` a package box drawn for Albatross; it is not Debian's logo
- `src/created.cpp` when a file was made
- `Notices.qml` the notices in the corner: a new message in Squid, new mail, an app that is ready, and what went wrong. `NoticeCard.qml` draws one, and `NoticeWindow.qml` shows it over other programs' windows. `MailWatch.qml` looks for new mail in the email accounts every 5 minutes. What may show one is chosen under **Settings, Notices**
- `SettingsView.qml` Settings, with `Toggle.qml` and `Options.qml`; `Prefs.qml` what is chosen
- `apps.js` which apps are shown, `address.js` what the address bar does with text
- `src/` C++: startup, folders and documents
- `tests/` tests of the interface
- `images/` icons, the logo and backgrounds. `bird.svg`, `logo.svg` and `watermark.svg` are made by `design/brand/make.py`
