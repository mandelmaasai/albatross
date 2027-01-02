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
    - **Xwayland only when an X program needs it.** Seen in the virtual machine (2027-01-01): not running after signing in, started with VLC (48 MB, `-terminate 10`), gone again once VLC was closed. Left: the same on the test computer.
    - **The swap settings** (`vm.swappiness` 100, `vm.page-cluster` 0, from 2026-12-25), which are what zram is usually given. Check that zram is there (`zramctl`), then open much at once (Firefox with 10 to 15 tabs, Inks, Cells) and watch `vmstat 1` (si and so) and `/usr/libexec/albatross/memory "many tabs"`, and whether anything was ended (`ls /run/albatross-earlyoom`). Do the same with `sudo sysctl vm.swappiness=60`, Debian's own, which holds until a restart, and compare how slow it feels and what is ended. In the virtual machine with 2 GB (2027-01-01), twelve tabs in Firefox with Inks and Cells: with 100, 1487 MB in zram (408 MB packed), 163 MB free, 3.8 GB swapped in and 5.8 GB out during the test; with 60, 1217 MB (319 MB packed), 245 MB free, 1.5 GB in and 3.1 GB out. Nothing was ended and both felt smooth, so 100 stays for now; the test computer's slower processor may feel the extra packing.
29. **uBlock Origin in Cloud games.** Its memory was measured in the virtual machine (2027-01-01, decisions.md "Measured in the virtual machine"): it saves about 335 MB on a page with many ads. Left: check on the test computer that Cloud games works with it.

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

      Albatross keeps at most three apps open (`mostOpen` in `Main.qml`), so with five two were asleep: the five measure three open apps, not five. Extended, Albatross takes 90 to 160 MB more, and the computer 250 to 400 MB more, but the second screen is part of that, not only the windows; labwc stays at 70 MB. The windows are therefore kept for extended screens, and not used with one. A first measurement at 18:04, right after logging in, gave Albatross 442 MB and is left out. The windows alone, on one screen, were measured in the virtual machine (2027-01-01): Albatross 289 MB with Settings and Files in windows of their own, 258 MB without, so 31 MB. Left: the same on the test computer, and without a graphics card (`QT_QUICK_BACKEND=software`). Before, in the ARM virtual machine (2026-12-28): Albatross 195 MB with only the home screen, 202 MB with Settings and Files.
    - **Tabs and how many are open**: each document of Inks and Cells counts as one of the three open apps, so at most three tabs (decisions.md, "Tabs with one screen, and no breadcrumb"). Measure one and three open documents; then decide whether one app's documents should count as one, with one card in the list of open apps.
    - **The portal's Open and Save** is still drawn in the main window; it belongs over the program that asked.
    - **A computer without a built-in screen**: the home screen is on the first by name, not yet the lowest or the one furthest to the left.
    - **A screen pulled out**: labwc moves its windows to the one left, and the views go back into the main window. Try it on the test computer.
    - **Tried only in the tests**: everything above, on Linux with labwc, with the keyboard, a finger and a controller.

## 2026-12-29: The keyboard on the screen that can be touched

46. **Only one of the screens may take touch.** The keyboard on the screen comes on the screen of the window that is written in (decisions.md, "After trying 0.8.3.5 on the stick"). With a touch screen and one that is not, as a laptop's own and a monitor, the developer (2026-12-29) may want the window on the monitor and the keyboard where the finger is. Suggestion: when a field is pressed by a finger, show the keyboard on the screen that was touched; asked by a key or the controller, on the window's screen. Left as it is for now.

## 2026-12-29: What is left of Regional settings, spell check and the gear

47. **Spell check, not finished** (decisions.md, "Regional settings, with spell check" and "Spell check in Cells, Emails and Firefox"). Cells, Emails, Firefox, a restricted profile and the word being written were done on 2026-12-30. Left:
    - **The memory**, measured in the virtual machine (2027-01-01): Albatross 202 MB with an empty document in Inks, 225 MB once something was written with Swedish and English in use, so 23 MB for the two (14 MB on the Mac). Left: the same on the test computer.
    - **Try on the test computer**: the wavy lines in Inks, Cells and a mail; Spelling with keys, a finger and the controller; a right-click and a long press; a word being written left unmarked until the cursor leaves it; downloading a language (German) with the password; a restricted profile choosing among the languages on the computer.
    - **Firefox**: whether Debian's Firefox ESR finds the dictionaries (right-click in a text field, Languages: Swedish and English ticked), whether a word added in Inks is right in Firefox after it starts again, and the other way round. Firefox may still choose a page's own language over the ones in use.
    - **Emails**: a replacement from Spelling is two steps to undo, not one as in Inks.

50. **Try the new order of cells for a function on the test computer**, and why dragging did not mark there before.

## 2026-12-30: Guides, help and Accessibility

52. **The guides** are built (decisions.md, "The guides finished"). Left:
    - **Try them on the test computer** with keys, a finger and the controller: Welcome to Albatross after a new profile's first login, with the way to Wi-Fi and Regional settings and back; the tours of Emails, Files and folders and Settings; Getting started; the shortcuts with a controller connected.
    - **Painted welcome pictures** for Emails and for Files and folders, if the developer wants them. Until then the icon and the name are drawn over a background.
    - **Their new look** (decisions.md, "One look for guides and help"): see the frosted glass on the test computer, that a tour's card moves evenly from one thing to the next, and how it looks with Reduce transparency.
    - **What's new**: write in `news.js` what each version brings.
53. **Accessibility** has text size, high contrast, and less transparency and motion (decisions.md, "Accessibility: text size, contrast, transparency and motion"). Left:
    - **Try text size on the test computer**, with one and two screens: that the strip, the windows and Firefox follow, and that it is the same after a restart.
    - **A screen reader** (Orca with speech-dispatcher and espeak) is held off. Measure first what it takes on the disk and in memory, off and on, against the 500 MB when idle. Qt has the names (`Accessible.name`), which the new buttons already give.
    - **Other programs** do not follow High contrast and Reduce motion. Firefox and GTK programs can be told.
54. **Try the accounts in the apps on the test computer**: adding and removing a chat, an email account and a cloud drive from the gear, with keys, finger and controller; WhatsApp's linking and unlinking from there. Also the signature window in Emails, from the gear and from Signature in a mail, and the welcome with its moving picture in the empty Squid and Emails.

## 2026-12-31: Scrolling

55. **There is no common way to scroll.** The mouse wheel and two fingers on a touchpad work, but no one has decided how scrolling should work everywhere. Two things are missing:
    - **The controller.** The left stick and the D-pad become the arrow keys (`shell/src/gamepad.cpp`), so a list only moves when the highlight moves through it. A long text, a page in Inks or a picture that has no highlight cannot be scrolled with a controller. The right stick is not used. Suggestion: the right stick scrolls whatever is under the highlight, faster the further it is pushed, and the shoulder buttons move a page.
    - **Nothing shows that a list is scrolled.** No list shows where in it one is, except Files and folders with `ScrollHandle.qml`. Suggestion: one handle for every list and text that is longer than its room. It shows while scrolling and fades after a moment, but stays for the mouse to drag, as in `ScrollHandle.qml`. With Reduce motion on (53), it comes and goes without fading.

    Write the decision in decisions.md and try it on the test computer with the mouse, the touchpad, a finger and the controller.

## 2027-01-01: Google Play

58. **Google Play through Waydroid** (decisions.md, "Google Play through Waydroid") is built and tried only in the tests, with stand-ins for Waydroid.
    - **Try it on the x86 test computer** from the stick (on ARM it is greyed; decisions.md, "Only on x86"): Settings, Apps, Google Play, Next, Next and the password. Watch that apt takes Waydroid from the backports without more (`journalctl -u albatross-android`), that the percent moves while Android downloads, and that `systemctl is-enabled waydroid-container` says disabled afterwards.
    - **Open Google Play**, with keys, a finger and the controller: that it comes in a window of its own with the strip above it, what the window calls itself (`waydroid.com.android.vending` is assumed; if not, `appOfWindow` in `Main.qml` does not know it), that Android has a network (the firewall's `waydroid0` rules), and that the apps' pictures can be read (`~/.local/share/waydroid/data/icons`).
    - **Register**: pressing Google Play should open Register Google Play in three steps until it is registered. Check that the circle goes round and step 2 comes by itself within a few minutes, that Copy and Open Google's page put the number where Firefox pastes it from, that Google's page takes it, and that Done stops Android and opens Google Play in it afresh, signed in (the developer saw "Something went wrong" before registering, 2027-01-01). If it still fails after an hour, Google Play's services may need their data cleared. A profile that pressed Done without registering is not asked again, and Register is no longer in Settings: if that happens, a way back is needed, such as asking again when Google Play says the device is not certified.
    - **Stopping**: a minute after the last Android window has closed, `pgrep -a waydroid` and `pgrep -a lxc` should show nothing. Also after logging out with an Android app open.
    - **Measure** with `/usr/libexec/albatross/memory`: idle before and after installing (should be the same), and with Google Play open. Also the room on the disk (`du -sh /var/lib/waydroid ~/.local/share/waydroid`) against the 1.5 GB and 4 GB said before installing.
    - **Remove**, and a second profile: that each has its own Android, that Turn off keeps it, and that an owner's Remove takes them all, a locked encrypted one at its next login.
59. **Android's own updates.** Android is downloaded once and never updated: `waydroid upgrade` (as administrator, with the network) fetches a newer Android with its security fixes. Suggestion: run it with Albatross's updates, under Settings, About, and with the daily ones when they are on, only while no profile's Android runs. Add it to privacy.md (the same servers as installing).
60. **Smaller things for Android**, left after 2027-01-01, when Android's own desktop was hidden, Google's Assistant turned off, Nvidia given software drawing, a profile given Remove for its own, and a warning added for less than 4 GB (decisions.md, "Google Play through Waydroid"). Try those on the test computer: that labwc puts the `Waydroid` window away and the strip does not show it, that the Google app is off after Android starts (`sudo waydroid shell -- pm list packages -d`), and Remove as a profile that is not an owner. Left: files from Files and folders opened in an Android app (Android sees only its own folder), and Android's notices on Albatross's notices (Waydroid does not pass them on).

## 2027-01-02: Claude and ChatGPT

61. **Claude and ChatGPT** (decisions.md, "Claude and ChatGPT in Albatross") are built and tried in the tests; the links that fill in a question were tried in the virtual machine. Try on the test computer: installing each from the AI button and from Settings with the owner's password, that an app installed by hand is seen as installed, Ask from Search and from Inks with keys, finger and controller, and Put in place. Also that the window of an app that is open comes in front when asked again. Left: the keys of the two sources are shipped with Albatross and must be changed if a maker changes theirs; `xdg-open` still offers ChatGPT for spreadsheets and Office documents (GIO does not), since `xdg-utils` ignores what `mimeapps.list` takes away; Ask in Cells and Emails; a very long text is cut at 6000 characters.

## Suggested order

- Security: try the Bluetooth codes and Trust this network on the test computer (decisions.md, "Not tried on Linux").
- Measure in the virtual machine and on the test computer before anything is claimed in goals.md.
- Privacy: check in the virtual machine that Firefox's crash reporter is off (decisions.md, "No crash reports from Firefox").
- Security: try removing Allow all outgoing traffic on the test computer with real nft (decisions.md, "Firewall rules only let through").
- Try Regional settings, spell check (47) and the order of cells for a function (50) on the test computer, measure the memory of spell check, and check that Firefox finds the same dictionaries and words.
