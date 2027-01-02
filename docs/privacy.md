# Privacy

## The promise

Albatross sends no telemetry, usage statistics or anything like it.

## Network connections

Everything the system itself connects to is listed here, with its purpose and how to turn it off. Programs that the user starts and uses, such as web pages in the browser, are not included.

No system has been built yet, so the list shows what is expected.

| Connection | Purpose | Can be turned off |
|---|---|---|
| Debian package servers | Updates, Firefox among them, apps from Debian if turned on, and spell check languages beyond Swedish and English when one is added under **Settings, Regional settings** | Apps: yes, off until turned on. Updates: when asked for, and when Firefox starts unless that is turned off under **Settings, About** |
| Search suggestions from DuckDuckGo (`duckduckgo.com/ac/`), or from Google (`suggestqueries.google.com`) if that is chosen | Searches on the internet to choose from in the search box on the home screen. What is typed there is sent, also if it is the name of one's own file, when two letters or more are typed and one pauses. No cookies are sent or kept, and the program names itself only "Albatross". DuckDuckGo, or Google, sees the network address | Yes: **Settings, Search**. On from the start, with DuckDuckGo |
| Debian's time servers (`0.debian.pool.ntp.org` to `3.debian.pool.ntp.org`), through `systemd-timesyncd` | The right time on the clock | Yes: **Settings, Regional settings**, "Set the time by itself". On from the start |
| Firefox background connections | Among other things protection from harmful sites and certificate checks | not investigated |
| Mozilla's update service and Cisco (`ciscobinary.openh264.org`), from Firefox | Fetches the OpenH264 video codec, which live video in web pages needs, among them Xbox games over the internet. Fetched once per profile, a minute or two after Firefox first starts, and then looked for now and then | Yes: in Firefox, `about:addons`, Plugins, OpenH264. On from the start |
| uBlock Origin in Firefox (Debian's `webext-ublock-origin-firefox`), from its filter lists' sites: among them `ublockorigin.github.io`, `cdn.jsdelivr.net`, `easylist.to` and `pgl.yoyo.org`; the full list is in its settings, Filter lists | Fetches newer lists of ads, trackers and harmful sites to block, every few days for each list, starting from the lists it comes with. Nothing about what is browsed is sent; the sites see the network address. Not measured | Yes: in Firefox, `about:addons`, uBlock Origin: its updates under its settings, or the whole add-on. On from the start |

Firefox's start page is DuckDuckGo, so the browser connects there when opened.

Turning off telemetry in Firefox does not stop all background connections. Which ones remain must be measured. Mozilla's suggestions in the address bar, its tips and messages, and its AI chat are turned off in `policies.json`.

Firefox sends no crash reports to Mozilla. Debian's Firefox ESR can send them, and when it crashes it asks with the box ticked. Albatross turns that off for every Firefox in the session (`MOZ_CRASHREPORTER_DISABLE=1` in `environment.sh`), and locks off the sending of reports in `policies.json`. Firefox then just closes when it crashes, and opens its tabs again at the next start.

Connections the other way, from other computers to this one, are refused unless this computer asked first: a firewall of Albatross's own (`albatross-firewall.service`), which an owner runs from Security Control in Settings. Albatross itself waits for none; it stops programs added afterwards, such as Spotify, Steam and KDE Connect, from being reached from the network, unless an owner lets their port in there. An owner can also stop a port going out, and turn the firewall off. Under Wi-Fi an owner can **trust** a saved network: while the computer is on it, every device on that network can reach this computer, on any port; the networks trusted are listed in `/etc/albatross/trusted-networks`. NetworkManager tells the firewall which network the computer is on, on the computer itself.

Chats, mail and cloud drives are all off until added. A service that is used connects to the company behind it, which can collect data about its users. Albatross does not control that.

### Spell check

Inks, Cells and Emails check the spelling on the computer itself, with Hunspell and Debian's dictionaries: no text is sent anywhere. Firefox is set to use the same dictionaries, which it also reads on the computer. Swedish and English come with Albatross. Another language is downloaded from Debian's package servers when it is added under Settings, Regional settings, with the profile's password, as an app from Debian is; the servers see the network address and which language is fetched. A restricted profile chooses only among the languages on the computer and downloads none. The words one adds are kept in the profile's folder (`~/.config/albatross/words`), and also in Firefox's own list in the profile (`persdict.dat`), so that a word added in one is right in the other.

### The time

`systemd-timesyncd` asks one of Debian's time servers for the time when the computer has a network, and then now and then. Only the time is asked for (NTP); the server, which is run by volunteers in the NTP Pool, sees the computer's network address. A clock that is wrong breaks secure web pages and the codes from the phone, so it is on from the start. Turned off under Settings, Regional settings, the clock is set by hand there and nothing is sent. The servers are Debian's choice, built into its `systemd-timesyncd`; **which ones it really contacts has not been measured**.

### Networks

The network is handled by Debian's NetworkManager. It asks the network it joins for an address, as every computer does, and looking for wireless networks happens by radio, without connecting anywhere. It does not call out to see whether the internet can be reached: the Debian package that turns that on, `network-manager-config-connectivity-debian`, is not installed. This has not been measured.

### Bluetooth

Bluetooth (Debian's BlueZ) connects to nothing on the internet. The radio looks for devices nearby only while Search is open under Settings, Bluetooth, for at most half a minute, and while a device chosen there is being paired; what is found is shown and kept on the computer. Paired devices may connect by themselves when they are turned on. Bluetooth can be turned off there. Not measured.

### Updates of Albatross, Debian and Firefox

When **Check for updates** or **Install** is pressed under Settings, About; once a day by itself for what is on under **Automatic updates** there (System, which is Albatross and Debian, and Firefox; both from the start, chosen by an owner), from `albatross-automatic.timer`, a quarter of an hour after the computer started at the earliest and never from the USB stick; and when Firefox is started, unless Firefox is not ticked. Nothing about the computer or the user is sent. GitHub and Debian see the computer's network address and the time, and Debian what is fetched.

| Connects to | When |
|---|---|
| raw.githubusercontent.com | Check for updates, and again before installing: the number of the latest version and its signature |
| github.com, and the download address it gives (under githubusercontent.com) | Install: the new version |
| Debian package servers (deb.debian.org and security.debian.org, as the computer's own `apt` is set up) | Check for updates, and again before installing: Debian's lists of packages. Install: what the new version needs, and Debian's updates. When Firefox starts: the lists, if they are more than an hour old. Updating Firefox: the new Firefox. Once a day by itself, if ticked: the same as Install |

Firefox's own updater is not used: Firefox ESR comes from Debian, which sends Mozilla's fixes as its own security updates. How long after Mozilla they come has not been measured.

### Apps from Flathub

Off until Flathub is set up under Settings, Apps, App stores. Setting it up contacts nothing, and nor does looking at what is installed, opening an app or removing one. The work is done by `flatpak`, installed for the profile that is logged in. Flathub and those who carry its downloads see the computer's network address and what is fetched.

| Connects to | When |
|---|---|
| dl.flathub.org | The first search or installation: how to reach Flathub and check its signatures. A search, when the catalogue is more than a day old: the catalogue with icons, which is then searched on the computer, so the words are not sent. Install: the app and what it needs. **Check for updates** under Settings, About, only when the profile has apps from Flathub: which of them have new versions; the list of what Flathub has is fetched and compared on the computer. **Install** there: the new versions. Once a day while Albatross runs, if **Apps** is on under Automatic updates (on from the start, for each profile): which have new versions, and those versions |
| The maker's own download address | Install, for the few apps that Flathub may not hand out itself |

An installed app is made by someone else and makes its own connections, which Albatross does not control. This list has not been checked against the traffic.

Before an app is installed or opened, Albatross limits what it reaches: of the user's files only `~/Albatross`, and no talking to other programs on the computer's message buses. This keeps a well-behaved app away from accounts, chats and settings. It is not a promise against an app that is made to get out.

### Steam

Only on x86. Off until Steam is pressed under Settings, Apps, App stores, then Next and Install in the window that follows. Looking at that window contacts nothing. Steam is then installed from Flathub, as any app from there, and can be used without Flathub being set up.

| Connects to | When |
|---|---|
| dl.flathub.org | Adding Steam: how to reach Flathub, the Steam package and what it needs |
| Valve's servers (among them steampowered.com, steamcommunity.com and steamcontent.com) | Whenever Steam is running: it fetches its own program the first time, and then sign-in, the shop, games, chat and updates |

Steam is a closed program made by Valve. Valve sees the computer's network address and what is done in Steam, which needs an account with Valve. Albatross does not control what it sends, and the list above has not been checked against the traffic. The limits on apps from Flathub apply to it too.

### Cloud games

Off until set up under Settings, Apps, App stores. Set up, Cloud games is under Apps on the home screen. Albatross itself sends nothing; pressed, it opens Microsoft's page in Firefox, with a profile of its own.

| Connects to | When |
|---|---|
| Microsoft (among them `www.xbox.com`, its sign-in at `login.live.com` and its game servers) | Whenever Cloud games is open: the page, signing in, and the games, as video over the internet |
| Mozilla's update service and Cisco (`ciscobinary.openh264.org`), from Firefox | The video codec, if it could not be copied from the ordinary browser. As in the table above |

Microsoft sees the computer's network address, the Microsoft account and what is played. Albatross does not control what the page sends, and this list has not been checked against the traffic. Microsoft's question about optional cookies is answered with "Reject all" by Firefox itself, so only the cookies the page needs are kept. Signing in is kept only in Cloud games's own profile (`~/.local/share/albatross/cloud-games`), not in the ordinary browser. Turning Cloud games off, in its window under Settings, Apps, removes it.

### Google Play (Android)

Off until an owner installs Android under Settings, Apps, App stores, Google Play: Next, Next and the owner's password. Looking at those windows contacts nothing. Android is then Waydroid, from Debian's backports, with an Android (LineageOS) that has Google's apps. Each profile turns Google Play on for itself, and has its own Android, with its own apps and Google account, in `~/.local/share/waydroid`. Android runs only while one of its apps is open, and a minute after the last one has closed it is stopped.

| Connects to | When |
|---|---|
| Debian package servers (deb.debian.org), its backports | Installing: Debian's lists, backports among them, and Waydroid with what it needs. Afterwards, with Debian's updates: newer versions of Waydroid from the backports |
| Waydroid's list of Android versions (`ota.waydro.id`), and the download addresses it names (at the time of writing sourceforge.net and its mirrors; not checked) | Installing: which Android is the latest, and Android itself, about 1.5 GB. Waydroid checks each file against the list |
| Google's servers (many, among them `play.googleapis.com`, `android.clients.google.com` and `www.gstatic.com`), and what the Android apps themselves connect to | Whenever the profile's Android runs: Google Play, Google's services in Android, signing in, and the apps |
| `www.google.com/android/uncertified`, in Firefox | Registering: the page where the number of the profile's Android is linked to a Google account. Only Google offers it |

Google sees the computer's network address, the Google account, the apps downloaded and used, and a number for each profile's Android, which registering links to the Google account that registers it. Albatross does not control what Android and Google's services send, and this list has not been checked against the traffic. The apps are not shut in by Albatross's rules for apps: they are shut in by Android, and reach only what Android lets them. Android's traffic goes out through this computer; nothing from outside can reach Android except answers to what it asked for (the firewall, `chain forward`), and the outgoing rules in Security Control do not apply to it. Turning Google Play off hides it for the profile and keeps its Android. An owner's **Remove** takes Android off the computer, with every profile's Android whose folder can be reached; an encrypted profile that is locked loses its own at its next login.

### Claude and ChatGPT

Off until an owner installs one under the AI button by the bird on the home screen, or under **Settings, AI assistants**: the assistant, Next, and the owner's password. Looking at those windows contacts nothing. The app comes from its maker's own apt source, through `/usr/libexec/albatross/assistants`, which adds the source with the key that comes with Albatross (`/usr/share/albatross/keys`), the same as the maker's own package brings. An app that is already there, however it came, is not installed again, and a source that is there is not added twice.

| Connects to | When |
|---|---|
| Anthropic's apt source (`downloads.claude.ai`) | Installing Claude: its list and the app, about 700 MB on the computer. Afterwards, with Debian's updates: newer versions of the app |
| OpenAI's apt source (`persistent.oaistatic.com`) | Installing ChatGPT: its list and the app, about 1.6 GB on the computer. Afterwards, with Debian's updates: newer versions of the app |
| Anthropic's and OpenAI's servers, and what the apps themselves connect to | Whenever the app runs: signing in, the chats and what the app does. Albatross does not control it |

**Ask** (on by default when the app is installed, and off under the same window) sends nothing itself: from Search, or with text chosen in Inks, it starts the app with the question written in (`claude://claude.ai/new?q=…`, `codex://threads/new?prompt=…`), and the app waits for it to be sent there. Nothing is read from the app. Inks only notices the next text that is copied, in any program, to offer to put it in place of the text that was asked about; it keeps nothing of it.

What the companies keep, as their privacy policies said on 2027-01-02, is told before installing and in the privacy summary of Security Control: the account, the chats and what is uploaded, the chats used to train their AI unless that is turned off in the app's settings, and the device and network address; for ChatGPT also what it remembers between chats, where that is on. Removing the app takes it off the computer for everyone, with its apt source and key; the chats stay in the account at the company.

The apps are not shut in and reach every file of the profile that runs them. ChatGPT's app says that it opens web pages, spreadsheets and Office documents; Albatross sends web links to Firefox all the same (`/etc/xdg/mimeapps.list`).

### Apps from Debian

Off until Debian packages is set up under Settings, Apps, App stores. Setting it up contacts nothing, and nor does searching (which reads the lists already on the computer), looking at what is installed (also what was installed by hand) or opening an app. The work is done by `apt` as administrator, through `/usr/libexec/albatross/packages`, for a profile that is not restricted, with its password.

| Connects to | When |
|---|---|
| Debian package servers (deb.debian.org and security.debian.org, as the computer's own `apt` is set up) | **Update lists**, and installing, which first updates the lists if they are more than 12 hours old. Install: the app and what it needs |

With the package `appstream` installed, `apt` also fetches AppStream's data when it updates the lists: a list of the apps (`dep11`) and their icons, in one size (64×64, about 7 MB for main; Albatross turns that size on, `/etc/apt/apt.conf.d/91albatross-icons`). They come from the same Debian servers as the lists, so there is no new connection. Albatross only reads them, to show a picture with each search result. This has not been measured on a running system, and `appstream` brings no timer of its own that calls out; that is to be checked.

Debian and those who carry its downloads see the computer's network address and what is fetched. Albatross adds no other source of packages. Somebody who installs by hand may have added one, and some programs add their own when they are installed (Spotify does): **Update lists** and installing then contact that source too, as `apt` does, and it stays when the program is removed with Albatross. Such a source cannot put its own version of one of Debian's packages in its place: Debian's own come first (`/etc/apt/preferences.d/albatross.pref`). An installed Debian app is not shut in and makes its own connections, which Albatross does not control.

### The window for Open and Save

When a program from Flathub asks to open or save a file, Albatross shows its own window for it. It is only on the computer: it reads the folder that is shown, talks to `xdg-desktop-portal` on the computer's own message bus, and connects to nothing.

### Show in folder

When another program, such as Firefox, asks to show a file in its folder, Albatross opens Files and folders there. The program asks on the computer's own message bus (as `org.freedesktop.FileManager1`); nothing is connected to.

### Albatross's own views

These speak directly with the company's servers, always encrypted, and fetch no advertisements or tracking scripts. Requests only name the program as "Albatross".

| Service | Connects to | When |
|---|---|---|
| Gmail | imap.gmail.com, smtp.gmail.com | When an account is added and while Emails is open. Also every 5 minutes, to look for new mail and for starred mail to put on deck (imap.gmail.com). With the account's notices turned off under Settings, Notices, it still looks, for the starred mail, but tells nothing |
| iCloud Mail | imap.mail.me.com, smtp.mail.me.com (Apple) | The same (imap.mail.me.com for new mail) |
| Yahoo Mail | imap.mail.yahoo.com, smtp.mail.yahoo.com | The same (imap.mail.yahoo.com for new mail) |
| Outlook | graph.microsoft.com, login.microsoftonline.com, and outlook.office.com for a file of 3 MB or more that is sent with a mail (to the address Microsoft gives for it) | The same (graph.microsoft.com for new mail) |
| OneDrive | graph.microsoft.com, login.microsoftonline.com, and the download address Microsoft gives for a file | While Files and folders shows it, and until a changed file has been sent |
| Google Drive | www.googleapis.com, oauth2.googleapis.com | The same |
| Dropbox | api.dropboxapi.com, content.dropboxapi.com | The same |

Signing in to Outlook, the cloud drives and Google happens on the company's own page in the computer's browser. While signing in there, Albatross also listens on this computer only (127.0.0.1) for the browser to come back, and for ten minutes after that, for the button on the last page that leads back to Albatross.

For Gmail, iCloud Mail and Yahoo Mail, a button opens the page where an app password is made, in the browser: myaccount.google.com, account.apple.com or login.yahoo.com. It is only opened when the button is pressed.

Looking for new mail only lists the newest mail in the inbox and the starred or flagged mail, as Emails does when it is opened, and marks nothing as read. The notice it gives is shown only on this computer. Taking a starred or flagged mail off On Deck takes the star or flag away at the service too.

Mail is shown with its formatting and the pictures that come in it (for Outlook they are fetched from graph.microsoft.com with the mail). Pictures and other things that a mail points to elsewhere on the net are never fetched, so a sender cannot see that a mail was opened. Links in a mail cannot be followed yet.

A file from a cloud drive that is attached to a mail is fetched from the drive when it is chosen, as when it is opened in Files and folders.

### WhatsApp's view of its own

A helper program, `albatross-courier`, connects for it as a device linked to the phone, encrypted all the way as WhatsApp's own programs are. It is only there if Albatross was built with Go; without it the web page is shown.

| Connects to | When |
|---|---|
| web.whatsapp.com (Meta) | While linking. Once linked: from the start of Albatross if "Show new messages on the home screen" is on, otherwise while Squid is open |
| Download and upload addresses that WhatsApp names, normally under whatsapp.net | When the phone sends the chat history, after linking; when a picture comes into view in an open chat; when a GIF is opened; when a picture is sent |

Meta learns that a device called Albatross is linked, with the phone number, the network address and when it is connected. A chat that is opened here is marked as read, also for the sender unless read receipts are turned off in WhatsApp. Albatross does not say that the user is online or typing. Films, sound and other files in messages are not fetched, and nor are pictures to be seen only once. A picture that is sent is first redrawn, so that nothing the camera noted goes with it, such as where it was taken.

### Web pages

| Chat | Connects to |
|---|---|
| WhatsApp | web.whatsapp.com (Meta) |
| Messenger | facebook.com (Meta) |
| Telegram | web.telegram.org |
| Discord | discord.com |
| Slack | slack.com |
| Google Messages | messages.google.com |
| Element | app.element.io, and the Matrix server of the account |

"Show new messages on the home screen" is **on** by default: the chats that are on then connect when Albatross starts and stay connected, so that the number on Squid is right. It can be turned off in Settings.

Cloud drives shown as web pages connect only when opened:

| Service | Connects to |
|---|---|
| OneDrive | onedrive.live.com (Microsoft) |
| Google Drive | drive.google.com |
| Dropbox | www.dropbox.com |
| Proton Drive | account.proton.me |

The pages themselves load further things from their companies and their suppliers.

## Kept on the computer

None of this is sent anywhere else.

Each profile has these under its own home folder.

When Albatross is installed on Linux, each profile is a user of the system: the name is in `/etc/passwd`, the hashed password in `/etc/shadow`, and the home folder is closed to the other users. A profile can be encrypted under **Settings, Profile** (fscrypt, locked with its password; a new profile is encrypted unless that is unticked). Then its home folder is locked whenever it is not signed in, also for an administrator and for anyone who takes the disk; while it is signed in, an administrator can still reach it. Without it, an administrator, or anyone who takes the disk, can read it. What lies outside the home folders, such as the journal and the list of profiles below, is not encrypted: encrypting the whole disk is not built yet. What Albatross and the programs started from it report is written to the system's journal on the computer. The terminal's shell keeps what is typed in `~/.bash_history`.

The rest of this is about the prototype, where a profile's password keeps others from opening it in Albatross, but not from reading the files on the computer. What one signs in to on web pages inside Albatross is kept by macOS in `~/Library` of the Mac's user, under the name of the program. The first profile runs as `albatross`, and each of the others as `albatross-` and part of its identity, so their logins are kept apart but, like the files, are not protected from one another.

| Where | What |
|---|---|
| `~/.config/albatross/profiles.json` of the first profile | The names of the profiles, and a salted hash of each password. Never the password itself. In the prototype also the secret behind the code from the phone, and the codes written down |
| `~/.local/share/albatross-profiles` of the first profile | The home folders of the other profiles |
| `~/.config/albatross/accounts.json` | App passwords for mail with their addresses, sign-in tokens and the IDs of registered apps. Only the user can read the file |
| `~/.local/share/albatross` | WhatsApp: the keys of the link (`whatsapp.db`), the chats with their messages (`messages.db`), and the pictures and GIFs that have been looked at or sent (`media`, at most about 300 MB). Anyone who gets these files can read the messages and use the link. Only the user can read them |
| `~/.config/albatross/ondeck.ini` | On Deck: names and places of marked files; subjects of marked mail; the text of marked chat messages and whom the chat is with |
| `~/Albatross/.cloud` | A file from a cloud drive while it is being worked on |
| `~/Albatross/Not uploaded` | A changed file that could not be sent back |
| A folder in `/tmp` | A copy of a file from a cloud drive that is attached to a mail, until the mail is sent or given up, or Albatross stops. It is gone after a restart |
| `~/.config/albatross/settings.ini` | Among the settings, the signature for mail |

The keys typed are not kept or sent. To let Esc held close another program, a small helper (`albatross-keys`) reads the keyboards, as the window manager does, and tells Albatross only when Esc is pressed and let go. Every other key is thrown away at once. It runs as a user of its own, without network and without anything it may write to.

Albatross sees everything that is copied, in any program, through the window manager. What another program copied, text, formatted text, a picture or files copied, up to 16 MB, is kept by Albatross in memory while it runs, so that it can still be pasted after that program has closed. It is never written to the disk or sent anywhere, is replaced by the next thing copied, and is forgotten at sign-out. What a password manager marks as secret is not kept.

An Xbox controller over Bluetooth is passed through a small helper (`albatross-pad`) that gives it the usual layout of a controller. It reads only that controller, keeps nothing and has no network.

The passwords and sign-ins that apps save, such as Claude's or a browser's from Flathub, are kept by GNOME Keyring in `~/.local/share/keyrings`, encrypted with the profile's password and opened when it signs in. It connects to nothing. While the profile is signed in, any program it runs can ask it for them; apps from Flathub only if they were given that. When the password is changed, the keyring's is changed with it; when an owner gives a profile a new password, the profile's keyring is removed, as nobody can open it.

The passwords of wireless networks are kept by NetworkManager in `/etc/NetworkManager/system-connections`, which only root can read. A network saved by one profile is there for all of them.

For a profile that signs in with a code from the phone, the installed Albatross keeps the secret and the unused codes in `/var/lib/albatross/totp`, which only root can read. The code makes no network connection: the phone and the computer only count the time, and the QR picture is made on the computer.

Signing out of a cloud drive removes its tokens, and removing an email account removes its password or tokens. Mail itself is not stored. Unlinking WhatsApp removes the keys, the chats, the messages and their pictures. Disappearing messages are removed when their time is up.

## Verification

Before every release we listen to the network traffic of a freshly installed, untouched machine and compare it with this list. Preinstalled programs are included.
