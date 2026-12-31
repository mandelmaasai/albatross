# Later

Work that has been found but not done. Each item says what, where and a suggestion. When one is done, it moves to [decisions.md](decisions.md) and is taken away here. Nothing here has been measured: see [goals.md](goals.md).

## 2026-12-23: Security and performance

A review of the code. The base is sound: the root helpers never run anything through a shell, updates are signed, Flathub apps are shut in and `albatross-keys` is locked down well. The largest gaps are in **software installed afterwards** and in **what is not updated by itself**.

Done on 2026-12-25, in 0.8.2.7 (decisions.md): the Debian store, where only owners get services; updates for Flathub; the serial number through hostnamed; networks for restricted profiles; hardening flags for the root programs; new passwords by Debian's rules, with a bar and Security Center (was 3); Debian's packages before other sources (was 4); a firewall (was 6); updates by themselves (was 1); the screen off and locked when not used (was 2). After 0.8.2.7, not yet released: Security Center became Security Control, a list of what to do, with the firewall's own rules (ports in and out, each change with the owner's password) and a privacy summary. Also after 0.8.2.7: one `pw-dump --monitor` instead of one every other second (was 12); a small index of AppStream's data and a kept list of what is installed (was 13); the Firefox check at the lowest priority, a minute after Firefox starts (was 14); a notice when a program is ended because the memory is full, and settings for the swap in memory (was 15); a memory limit for the WhatsApp helper (was 16); uBlock Origin (was 17); no `perl` (was 19) and no `xfonts-base` (was 20); AppStream's icons in one size, for pictures in the Debian store (was 21); Bluetooth devices that show numbers to compare or type (was 5); Trust this network, for a saved Wi-Fi (was 26); the small ones: the size of a profile picture (was 7), the login screen's memory limit (was 8), `--proto-redir` (was 9), Actions pinned to commits (was 10), privacy.md on encryption (was 11); the privacy lists checked against the policies (was 27); a row for the screen lock in Security Control (was 28). Also all that is copied, through `wlr-data-control`, so that Copy in Inks reaches Firefox too (was 25), and choosing text with a double tap and handles, and with Select on the keyboard on the screen (was 24). Each item below has a number of its own in this file; a number that is done is not used again.

### Software the user adds

| Way | Today | Suggestion |
|---|---|---|
| Flathub | Shut in well: only `~/Albatross`, no bus; updated with the rest | Perhaps `--subset=verified` for the family |
| The Debian store | Runs as root; only owners get what has no window | Enough |
| Own .deb or apt source | The owner, in the terminal; the source stays, but cannot replace Debian's own packages (pin) | Enough. Its own programs are still trusted as root |
| AppImage or script | Only from the terminal; Files runs no programs | Enough. But what runs as the user can read `accounts.json` and the WhatsApp keys: say so in privacy.md |

### Performance, with the same experience

18. **Measure first.** Done on 2026-12-29: `Acquire::GzipIndexes` on the test computer from the USB stick, packed 71 MB and 0.60 s for a search, unpacked 169 MB and 0.59 s; it stays (decisions.md). Left, both on the test computer:
    - **Xwayland only when an X program needs it.** Nothing in Albatross starts it, and labwc starts it lazily, but that has not been seen. Right after signing in, `pgrep -a Xwayland` should show nothing; with an X program open, such as drawio, it should show Xwayland; after closing it, note whether Xwayland stays.
    - **The swap settings** (`vm.swappiness` 100, `vm.page-cluster` 0, from 2026-12-25), which are what zram is usually given. Check that zram is there (`zramctl`), then open much at once (Firefox with 10 to 15 tabs, Inks, Cells) and watch `vmstat 1` (si and so) and `/usr/libexec/albatross/memory "many tabs"`, and whether anything was ended (`ls /run/albatross-earlyoom`). Do the same with `sudo sysctl vm.swappiness=60`, Debian's own, which holds until a restart, and compare how slow it feels and what is ended.
29. **Measure the memory after uBlock Origin** (2026-12-25): it takes some memory in Firefox, and should save more on pages with ads. Check also that Cloud games works with it.

The ring's animation and the other timers are fine: they stop when nothing is shown.

### What could leave Debian and Albatross

22. **Firmware:** the program that finds and removes the firmware the computer does not use is there (`distro/package/firmware`, decisions.md 2026-12-30), but nothing calls it yet. The installer runs `/usr/libexec/albatross/firmware remove` on the copied system once it is built, with `/proc`, `/sys` and `/dev` mounted in it. Before that, on the test computer from a new stick: check that `sudo /usr/libexec/albatross/firmware unneeded` keeps the Wi-Fi's, the sound's and the graphics' firmware, and note how much it would save.
23. **`openssh-client`** is only for `ssh-keygen -Y verify`. It can be replaced, but it is a decision about the release keys: low priority.

Nothing heavy in Albatross itself: QML is loaded when needed, and the pictures are small.

## 2026-12-26: Faults found on the test computer

Done on 2026-12-26 (decisions.md): Enter, Copy and Paste on the keyboard over other programs, tried on the test computer (was 30); a queue for apps added while another is (was 31); Bluetooth after start works on the test computer (was 32). 33 was not a fault.

34. **YouTube stops after about 47 seconds on the test computer.** From the USB stick, over Wi-Fi, every film stopped with YouTube's own "Something went wrong", a little sooner or later each time; SVT Play played, and in the virtual machine on the Mac, whose network goes through the Mac, YouTube always did. Not uBlock Origin (a private window), not the video decoding (`media.hardware-video-decoding.enabled` off), not the memory (`/run/albatross-earlyoom` empty) and not the firewall (stopped). With `network.http.http3.enable` off in `about:config` the films played: HTTP/3, over UDP, dies on the way after a while, in the computer's Wi-Fi or the network. Suggestion: try the stick on another network, or by cable, to tell which. If it follows the computer, look at the Wi-Fi driver (`iwlwifi`); if it is common, turn HTTP/3 off in `policies.json` (as a default, so it can be turned on again).

## 2026-12-27: Two screens

37. **What was chosen in Display is not kept**: a screen connected again is mirrored, as the developer wished. If the family uses the same screen every day, Extend could be remembered for that screen (by its make, model and serial number).

## 2026-12-29: What is left of every app in a window of its own

38. **What is left of every app in a window of its own** (decisions.md, "Each app in a window of its own" and "Inks and Cells in windows of their own, with tabs"):
    - **The memory, measured** on the test computer from the USB stick with 0.8.3.5.1 (2026-12-29, `/usr/libexec/albatross/memory`, 7763 MB in it), the apps opened from the ring and measured in the terminal about half a minute after: the terminal alone, then with Settings and Files, then also with Squid and the App Store. Albatross, all yours and the computer in MB:

      | Open | One screen | Two screens, extended (each app in its own window) |
      | --- | --- | --- |
      | 1 app | 167, 279, 1076 | 305, 418, 1322 |
      | 3 apps | 275, 387, 1182 | 367, 480, 1505 |
      | 5 apps | 264, 376, 1167 | 425, 537, 1569 |

      Albatross keeps at most three apps open (`mostOpen` in `Main.qml`), so with five two were asleep: the five measure three open apps, not five. Extended, Albatross takes 90 to 160 MB more, and the computer 250 to 400 MB more, but the second screen is part of that, not only the windows; labwc stays at 70 MB. The windows are therefore kept for extended screens, and not used with one. A first measurement at 18:04, right after logging in, gave Albatross 442 MB and is left out. Left: the windows alone, on one screen (`touch ~/.config/albatross/app-windows`, log in again), to tell what they cost apart from the second screen; and without a graphics card (`QT_QUICK_BACKEND=software`). Before, in the ARM virtual machine (2026-12-28): Albatross 195 MB with only the home screen, 202 MB with Settings and Files.
    - **Tabs and how many are open**: each document of Inks and Cells counts as one of the three open apps, so at most three tabs (decisions.md, "Tabs with one screen, and no breadcrumb"). Measure one and three open documents; then decide whether one app's documents should count as one, with one card in the list of open apps.
    - **The portal's Open and Save** is still drawn in the main window; it belongs over the program that asked.
    - **A computer without a built-in screen**: the home screen is on the first by name, not yet the lowest or the one furthest to the left.
    - **A screen pulled out**: labwc moves its windows to the one left, and the views go back into the main window. Try it on the test computer.
    - **Tried only in the tests**: everything above, on Linux with labwc, with the keyboard, a finger and a controller.

## 2026-12-29: The keyboard on the screen that can be touched

46. **Only one of the screens may take touch.** The keyboard on the screen comes on the screen of the window that is written in (decisions.md, "After trying 0.8.3.5 on the stick"). With a touch screen and one that is not, as a laptop's own and a monitor, the developer (2026-12-29) may want the window on the monitor and the keyboard where the finger is. Suggestion: when a field is pressed by a finger, show the keyboard on the screen that was touched; asked by a key or the controller, on the window's screen. Left as it is for now.

## 2026-12-29: What is left of Regional settings, spell check and the gear

47. **Spell check, not finished** (decisions.md, "Regional settings, with spell check" and "Spell check in Cells, Emails and Firefox"). Cells, Emails, Firefox, a restricted profile and the word being written were done on 2026-12-30. Left:
    - **Measure the memory** in the virtual machine and on the test computer (`/usr/libexec/albatross/memory`): Albatross after start with nothing written (no dictionary should be read), then with Inks open and one and two languages in use. On the Mac, Hunspell took 9.2 MB for Debian 13's `sv_SE`, 4.5 MB for `en_US` and 14 MB for both; Linux may differ.
    - **Try on the test computer**: the wavy lines in Inks, Cells and a mail; Spelling with keys, a finger and the controller; a right-click and a long press; a word being written left unmarked until the cursor leaves it; downloading a language (German) with the password; a restricted profile choosing among the languages on the computer.
    - **Firefox**: whether Debian's Firefox ESR finds the dictionaries (right-click in a text field, Languages: Swedish and English ticked), whether a word added in Inks is right in Firefox after it starts again, and the other way round. Firefox may still choose a page's own language over the ones in use.
    - **Emails**: a replacement from Spelling is two steps to undo, not one as in Inks.

50. **Try the new order of cells for a function on the test computer**, and why dragging did not mark there before.

## 2026-12-30: Guides, help and Accessibility

52. **The guides** (decisions.md, "Accounts in the apps, help and Accessibility"). The ? is there, with every choice "(Later)" except About in Squid, Emails, Inks, Cells and On Deck and Take a tour in On Deck, Inks, Cells and Squid (decisions.md, "A tour of On Deck" and "Tours and a welcome picture in Inks and Cells"). Inks, Cells, On Deck and Squid have their **Welcome** picture; the other apps not yet. From the developer's concept, in this order: **Keyboard shortcuts** (the keys of the app, with the controller's buttons only while a controller is connected and with its own signs, A/B/X/Y or ✕/○/△/□, from `Gamepad.connected`, so that a keyboard user is not led to press X); **About** the app; **Welcome to [app]** the first time an app is opened, at most three things, Skip for now; **Take a tour** in the other apps (Emails, Files and folders, Settings), with `Tour.qml`: what is shown is lit, and nothing has to be set up or pressed for real; **Getting started**, a checklist for Squid and Emails that ticks itself; **User guide**, which comes with the system and works without the network; **Welcome to Albatross** after the first login (network, regional settings, accessibility, look, the home screen), which skips what is set already and can always be left for later; **What's new** after an update. What has been seen is kept per profile. The texts are written to the rules for language in CLAUDE.md, not as slogans.
53. **Accessibility** has a topic in Settings and a button on the login screen, both empty. Start with what costs little: Reduce motion (the animations go through `Theme`), text size or scaling, Reduce transparency, high contrast, and checking the colours against WCAG 2.2 AA (4.5:1 for text, 3:1 for large text). The login button must then be reached with the keys and the controller too. A screen reader (Orca with speech-dispatcher and espeak) is weighed against the 500 MB when idle; Qt has the names (`Accessible.name`), which the new buttons already give.
54. **Try the accounts in the apps on the test computer**: adding and removing a chat, an email account and a cloud drive from the gear, with keys, finger and controller; WhatsApp's linking and unlinking from there. Also the signature window in Emails, from the gear and from Signature in a mail, and the welcome with its moving picture in the empty Squid and Emails.

## 2026-12-31: Scrolling

55. **There is no common way to scroll.** The mouse wheel and two fingers on a touchpad work, but no one has decided how scrolling should work everywhere. Two things are missing:
    - **The controller.** The left stick and the D-pad become the arrow keys (`shell/src/gamepad.cpp`), so a list only moves when the highlight moves through it. A long text, a page in Inks or a picture that has no highlight cannot be scrolled with a controller. The right stick is not used. Suggestion: the right stick scrolls whatever is under the highlight, faster the further it is pushed, and the shoulder buttons move a page.
    - **Nothing shows that a list is scrolled.** No list shows where in it one is, except Files and folders with `ScrollHandle.qml`. Suggestion: one handle for every list and text that is longer than its room. It shows while scrolling and fades after a moment, but stays for the mouse to drag, as in `ScrollHandle.qml`. With Reduce motion on (53), it comes and goes without fading.

    Write the decision in decisions.md and try it on the test computer with the mouse, the touchpad, a finger and the controller.

## 2026-12-31: The home screen

56. **Icons that move aside can land on other icons.** When an app such as Inks shows its recent documents in small icons around itself, the icons under them move away (`clearOfFan` in `shell/Ring.qml`). Only those icons move, not the ones beside them, so an icon that moves aside can come to lie on, or too close to, its neighbour. In the plain ring all icons already spread along it. This happens when the icons have been put in places of their own, and in two rows. Seen by the developer in two rows (2026-12-31): Inks opened and Cells moved onto Apps, which stayed where it was, and Terminal came to lie against Firefox. Suggestion: a chain. An icon that is pushed pushes the icons it comes too close to, and they push the next, until each keeps the same distance from the others as from the small icons (`fanClear`, `fanClearBelow`). All move at the same time and come back together when the small ones close. A few passes over all icons are enough for a home screen. Each pass checks every pair, which costs nothing next to the animation. Keep them inside the screen (`allowed`), and if there is no room, move them closer together rather than off the edge. Add a test, in two rows and with arranged icons, that no two icons overlap after Inks opens.

## 2026-12-31: New backgrounds

57. **Six new backgrounds in place of the old ones.** The developer's pictures are in `design/backgrounds/` (PNG, 1672×941): Blue mountains, Misty, Midnight, Sunrise, Aurora and Mystic. They take the place of Aurora, Dawn, Night and Forest under Settings, Background (`SettingsView.qml`); Your picture stays. **Mystic** is the background of a new profile (`Prefs.wallpaper`, now `"aurora"`). To do:
    - Make each a JPEG in `shell/images/` (`background-mystic.jpg` and so on, quality about 85, a few hundred KB each), add them to `CMakeLists.txt` and remove `background-dawn.svg`, `background-night.svg` and `background-forest.svg`. Only the one in use is read, about 6 MB of memory at this size; the ISO grows by about 2 MB.
    - All are photographs now, so `Main.qml` no longer needs to tell `.jpg` from `.svg`, and `sourceSize` and `drawnWidth` (for the drawings) can go. A picture of one's own that is gone falls back to Mystic, not Aurora.
    - **Profiles that exist keep a background close to theirs:** Dawn becomes Sunrise, Night Midnight, Forest Misty, Aurora the new Aurora. A name that is not known becomes Mystic.
    - The login screen (`Login.qml`), `ServiceBanner.qml` and the small pictures in Settings (`SettingsView.qml`, three places) use `background-aurora.jpg`. Decide with the developer whether they become Mystic.
    - Seven choices in the Flow: check that they fit and that the highlight moves through them with keys, a finger and the controller.
    - At 1672×941 the pictures are a little smaller than a 1920×1080 screen and may look soft there; ask the developer for larger ones if so.
    - Tests: a new profile has Mystic, and `wallpaper=dawn` in `settings.ini` becomes Sunrise. Write the decision in decisions.md.

## Suggested order

- Security: try the Bluetooth codes and Trust this network on the test computer (decisions.md, "Not tried on Linux").
- Measure in the virtual machine and on the test computer before anything is claimed in goals.md.
- Two screens: measure the windows alone, on one screen, on the test computer (38).
- Privacy: check in the virtual machine that Firefox's crash reporter is off (decisions.md, "No crash reports from Firefox").
- Security: try removing Allow all outgoing traffic on the test computer with real nft (decisions.md, "Firewall rules only let through").
- Try Regional settings, spell check (47) and the order of cells for a function (50) on the test computer, measure the memory of spell check, and check that Firefox finds the same dictionaries and words.
