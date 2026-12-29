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
45. **No lists of Debian's source code.** The stick's `/etc/apt/sources.list` has a `deb-src` line for each of `trixie`, `trixie-security` and `trixie-updates` (seen with `grep -rn deb-src /etc/apt/`), so every `apt-get update` fetches the lists of Debian's source code as well: 14.5 MB of the 50 MB fetched (`trixie/main Sources`, `trixie-security/main Sources`), seen on the test computer 2026-12-29. Running from the stick they are kept in memory; installed, on the disk. They are only for building packages oneself (`apt-get source`, `apt-get build-dep`), which nothing in Albatross does and nobody in the family needs. Suggestion: `--apt-source-archives false` in `lb config` (`distro/iso/build.sh`), which leaves the `deb-src` lines out of the stick's sources, and so of an installed computer's, which gets the stick's system. No risk to what Albatross does: installing, updating and the stores use only the lists of packages. A developer who wants the source adds the lines again. Measure the lists and an update before and after.

The ring's animation and the other timers are fine: they stop when nothing is shown.

### What could leave Debian and Albatross

22. **Firmware:** the installer could later remove firmware for hardware the computer does not have, often over 100 MB.
23. **`openssh-client`** is only for `ssh-keygen -Y verify`. It can be replaced, but it is a decision about the release keys: low priority.

Nothing heavy in Albatross itself: QML is loaded when needed, and the pictures are small.

## 2026-12-26: Faults found on the test computer

Done on 2026-12-26 (decisions.md): Enter, Copy and Paste on the keyboard over other programs, tried on the test computer (was 30); a queue for apps added while another is (was 31); Bluetooth after start works on the test computer (was 32). 33 was not a fault.

34. **YouTube stops after about 47 seconds on the test computer.** From the USB stick, over Wi-Fi, every film stopped with YouTube's own "Something went wrong", a little sooner or later each time; SVT Play played, and in the virtual machine on the Mac, whose network goes through the Mac, YouTube always did. Not uBlock Origin (a private window), not the video decoding (`media.hardware-video-decoding.enabled` off), not the memory (`/run/albatross-earlyoom` empty) and not the firewall (stopped). With `network.http.http3.enable` off in `about:config` the films played: HTTP/3, over UDP, dies on the way after a while, in the computer's Wi-Fi or the network. Suggestion: try the stick on another network, or by cable, to tell which. If it follows the computer, look at the Wi-Fi driver (`iwlwifi`); if it is common, turn HTTP/3 off in `policies.json` (as a default, so it can be turned on again).

## 2026-12-27: Two screens

35. **The keyboard on the screen and the notices are on the screen Albatross is on**, also when one writes in a program on the other (decisions.md, "An external screen"). Suggestion: put the keyboard's window on the screen of the window in front (`OtherWindows.frontOn` knows it).
36. **The list of open apps comes on the screen Albatross is on**, also when it is asked for from the strip on the other. Suggestion: move Albatross there first, or show the list in a window of its own on that screen.
37. **What was chosen in Display is not kept**: a screen connected again is mirrored, as the developer wished. If the family uses the same screen every day, Extend could be remembered for that screen (by its make, model and serial number).

## 2026-12-28: Every app in a window of its own

38. **Every app of Albatross's own can be moved to any screen, as on a Mac or a PC**: Inks, Cells, Diggy, On Deck, Settings, Emails, Squid, Apps, the terminal, everything that opens. The home screen stays on the built-in screen; another screen shows the background, without icons or the half circle, until an app is moved there. The developer's wish (2026-12-28), to be done **after** the faults found with the external screen in 0.8.3.3 and 0.8.3.4 have been tried out. It goes against an earlier decision (decisions.md, "Switch screen": "a window per app would cost memory and much rebuilding"), which is to be replaced when this is done.

### How it is today

- **One window.** `Main.qml` (about 2,800 lines) is a single `Window`: the home screen, and over it each app as a `Loader` (`browserLoader`, `filesLoader`, `settingsLoader`, `appsLoader`, the Wi-Fi, On Deck, the terminal, `mailLoader`, `squidLoader`, `portalLoader`). The one shown is `shownKey`; the others stay loaded but hidden. Moving an app moves the whole window, home screen and all.
- **The apps are loosely tied to it, which is what makes this possible.** Each app is a file of its own that speaks through signals (`homeClicked`, `leave`, `arrive`); only `FileManager.qml` and `SettingsView.qml` look at their window, in a few places (`Window.activeFocusItem`). No app reaches into `Main` by its id.
- **Diggy, Inks and Cells are one view** (`FileManager.qml`, `filesLoader`): a document of Inks or Cells counts as its app (`isDocument`, `documentPathOf`), but they share one item.
- **What is shared lives in `Main`:** the list of open apps and the apps asleep (`sessions`, `trim`, `wake`, at most a few open), their pictures (`thumbs`, `grabToImage`), the keyboard on the screen (`autoTyping` inside the window, `KeyboardWindow` over other programs), notices (`NoticeWindow`), the power menu, the lock (`LockWindow`), the game controller (`Gamepad`) and Esc held (`EscapeKey`), the strip over other programs (`WindowStrip`) and the background on other screens (`BackdropWindow`).
- **Albatross tells its own window from other programs by its app id**, `albatross` (`OtherWindows::own`, `QGuiApplication::setDesktopFileName` in `main.cpp`). On Wayland Qt gives every window of a program the same app id.
- **Moving between screens** already works for any window: Switch screen brings it to the front and presses F21–F24 on Albatross's own small keyboard, and labwc's `MoveToOutput` does the rest (`waylandwindows.cpp`, `rc.xml`). That does not need to change.

### What it would become

- **The home screen is a window of its own, on the built-in screen** (else the lowest, or the one furthest to the left), and never moves. Worth trying: as a layer-shell surface on the bottom layer, like `BackdropWindow`, so that every window lies over it and labwc never moves it; it then needs `KeyboardInteractivityOnDemand` for the keys. Else an ordinary window that Albatross puts back when it is moved.
- **Each open app is a window of its own** (`AppWindow.qml`: a `Window` with the app's `Loader` in it), made when the app is opened and removed when it is closed or falls asleep. Apps asleep keep only their picture, as now, so the most windows at a time is the most open apps.
- **Each window names its app**, so that `OtherWindows` can tell Albatross's apps from other programs, and the list of open apps and Switch screen can find them: by app id if Qt can give one window its own (find out: Qt 6.8 on Debian 13), else by a title of a fixed form (such as "Albatross · Settings").
- **The strip is only over other programs**, as now: Albatross's apps have their own bar with the albatross.
- **The list of open apps, the keyboard on the screen and the notices come on the screen they are wanted on**: the list where it was asked for (was 36), the keyboard where one writes (was 35). Each becomes a window on that screen, or moves there.
- **The game controller and the keys go to the Albatross window in front**, and there is still only one thing highlighted at a time: the window that has the keys has the ring.

### What the developer decided (2026-12-28)

- **Inks and Cells: one window each, with the documents as tabs in it**, not a window per document. Their bar at the top becomes **two rows**: the first has the albatross, the button for the open apps and the app's name (Inks or Cells); the second has the breadcrumb and the document's name, and the tabs when there are several. With tabs, the breadcrumb is not shown.
- **A screen pulled out**: everything on it goes to the built-in screen. **Connected again**, everything stays on the built-in screen; nothing moves back by itself.
- **A computer without a built-in screen**: the home screen is on the lowest screen, or, if they are side by side, the one furthest to the left.

### Suggested steps

1. **Try and measure first** (a day): Settings alone in a window of its own, in a branch only if the developer asks for one. Built in 0.8.3.4.6 behind a switch (decisions.md, "Settings in a window of its own, to try"): `touch ~/.config/albatross/settings-window` and log in again; remove the file to turn it off. Measure the memory with one, three and five apps open, in the virtual machine and on the test computer, also without a graphics card (`QT_QUICK_BACKEND=software`). The measuring tool is ready: `/usr/libexec/albatross/memory "what is open"` prints the memory in use on the computer and each of your programs' share (PSS) in MB. Today's single window, measured in the ARM virtual machine (2 GB) on 2026-12-28: Albatross 195 MB with only the home screen, 202 MB with Settings and Files open as well, so the two apps cost 7 MB together; Firefox beside them 626 MB; the whole computer 606 and 1013 MB. Each window has its own surface to draw on, about 8 MB for each picture of a 1920 × 1080 screen, two or three of them, and with a graphics card a context of its own. If it does not fit the budget in goals.md, stop and think again: perhaps windows only while the screens are extended.
2. **The frame:** `AppWindow.qml`, a list of the windows by app (key → window), bringing one to the front, naming them (the app id or title above), and `OtherWindows` knowing them. The tests' `find()` looks in every window of the engine, not only `m_window`.
3. **Move the apps one at a time**, each in a version of its own and tried: Settings, On Deck, Apps, Wi-Fi, the terminal, Emails, Squid, then Diggy, Inks and Cells (the largest: one view today, which becomes three windows, with tabs and the bar of two rows in Inks and Cells), the portal's Open and Save last (it belongs over the program that asked).
4. **The home screen in its own window**, on the built-in screen; the background on the others as now.
5. **The list of open apps, the keyboard and the notices on the right screen** (35 and 36).
6. **Clean up:** "An app of Albatross's own takes Albatross with it" goes from the code, decisions.md and the help text in Display.

### What to watch

- **Memory** (principle 1): measured in step 1 and again at the end, with the most apps open.
- **Only one thing highlighted** (principle 2) across several windows, with the keyboard, a finger and a controller.
- **Esc held and the albatross button** close the app in its window, not Albatross; Albatross itself never closes (`A-F4` in `rc.xml` already spares it).
- **The tests**: much of `tst_shell.cpp` takes `m_window` for granted, and needs a helper for the window in front.

## 2026-12-28: Firefox's crash reports

39. **Firefox may offer to send crash reports to Mozilla**, and that is not in privacy.md. Measured in the virtual machine on 2026-12-28 with `/usr/libexec/albatross/memory`: Firefox runs a `crashhelper` beside itself. `DisableTelemetry` in `policies.json` does not cover crash reports. Whether Debian's Firefox ESR can send them at all is not known: look in `about:crashes` and under Crash reports in `about:support`. Suggestion: if it can, turn them off where Albatross starts Firefox (`MOZ_CRASHREPORTER_DISABLE=1`, and `browser.crashReports.unsubmittedCheck.autoSubmit2` false) and say in privacy.md that they are off; if it cannot, say that in privacy.md instead.

## 2026-12-28: The developer's design wishes, and outgoing traffic

40. **The list of open apps in a new design**, as in [`design/switcher-sketch.png`](../design/switcher-sketch.png) (the developer's picture, 2026-12-28). "Where do you want to go?" stays as the title, over a large pane of glass with the blurred background behind it. Each app is a light card with its icon and name at the top, and the screen it is on to the right as a small grey label with a picture of a laptop (Built-in) or a screen (External). Under that a picture of the app: the background for Home, the app as it is for one that is open, and its icon large on a light field when there is no picture. At the bottom of each card, apart from Home, **Switch screen** (dark green, with a screen in white) and **Close** (red outline, reddish as `danger`). The card that is highlighted has a green border with a soft glow. Today (`Switcher.qml`) the same parts are there, but laid out otherwise and with "You are here". Suggestion: build it on `Glass` and the Frosty colours (decisions.md, "Nordic Frost"); Switch screen only shown with the screens extended, as now. Take it with 38, where every app gets a card of its own.

41. **The login screen gets the lock screen's password field and arrow button.** On the lock screen (`LockScreen.qml`) the field is 400 × 56, white with rounded corners and a green border, and the arrow is the round glass `ArrowButton` with `onPicture` (picture: [`design/lock-password-field.png`](../design/lock-password-field.png)). On the login screen (`Login.qml`) the field is smaller and the arrow a filled green circle, in a white panel ([`design/login-today.png`](../design/login-today.png)). The developer's wish (2026-12-28): the same field and the same button in both places. Suggestion: one component for the password field and the arrow, used by both, so that they cannot drift apart again; on the white panel of the login screen the arrow needs a look that shows on white (the lock screen's is meant for a picture).

42. **Every firewall rule lets something through, and outgoing traffic is a rule of its own, which can be removed.** Today an incoming rule lets a port in, but an outgoing rule *stops* one (`distro/package/firewall`: "Out: what goes out to that port is stopped"), and the picture says "All let out" or "Let out, except N". One kind of rule allows and the other stops, which is confusing, and there is no way to let out only some things. The developer's decision (2026-12-28): **rules only allow**, in both directions, as firewalld does (ufw and Windows also have rules that stop; Debian itself has no firewall turned on). Suggestion:
    - Incoming as now: everything is stopped, except what a rule lets in.
    - Outgoing: a rule **Everything going out** is in the list from the start, so that nothing changes for anybody who leaves it. An owner can remove it, and then everything going out is stopped (`policy drop` in the output chain), except what a rule lets out.
    - Always let out, rule or not, what the computer needs to work: loopback, answers (`ct state established,related`), DHCP, name lookups (DNS, port 53) and the time (NTP, 123), or the network stops altogether. Albatross's own connections in privacy.md (updates over HTTPS, among others) need port 443: offer "Web (80 and 443)" as the first rule to add.
    - Removing it warns first, as turning the firewall off does: most programs stop reaching the internet until rules are added. Putting it back is one press.
    - Outgoing rules that stop a port go away: only the developer can have any. The `firewall` script leaves them out and Firewall says so once.
    - The test of a rule file (`firewall`, `apply`), the rule window's help text ("Outgoing: programs on this computer can then not reach…" becomes what is let out) and the picture's words ("All let out", "Only what is let out") follow. Tried on the test computer with real nft before it is offered.

43. **Screens shown by two pictures instead of "Built-in" and "External"**, as in [`design/screen-icons-sketch.png`](../design/screen-icons-sketch.png) (the developer's picture, 2026-12-29): a screen with the search box, the icons and the half circle with the bird, which is the one with the home screen, and an empty screen for the other. They take the place of the labels on the cards in the list of open apps (40), of the screens dragged about under Settings, Display, and of the screen names in the corners while arranging; Switch screen shows the two with an arrow between them. What matters to the user is where the home screen is, not which screen is built in, and a computer without a built-in screen, such as one on a desk, then needs no other word (today "Main", `Screens.roleOf`). It fits 38, where the home screen stays on the built-in screen, or the lowest or leftmost one.

    The developer's answers (2026-12-29):
    - **Albatross supports two screens, no more**, so there is never a third picture to tell apart.
    - **The words**: "Home screen" beside the one, and the other screen's own name beside the other, as it presents itself (such as "Samsung"; `Screens.list` has it as the label). Also for screen readers.
    - **Small**, about 20 px for the labels: drawn anew, simpler, with only the half circle at the bottom, without the bird, and a few dots above it. Larger for Display, where each screen is dragged as its picture, in its own proportions.
    - **Switch screen's arrow** points to the screen the app is moved to, and that screen is drawn a little larger than the one it leaves, so that the eye goes where the app goes. The smaller one must still be known at the size of the button.
    - **Mirrored**, both show the home screen.
    - **The texts follow**: "Home screen" and the other's name instead of "Built-in" and "External" everywhere, such as "Only the home screen" and "Only Samsung" in Display, and "New screen: Samsung" when one is connected.
    - Drawn as SVG, both sizes, in the Frosty colours.

## 2026-12-29: Tests that depend on time

44. **Some tests fail now and then on GitHub's amd64 machines, and pull the next ones down with them.** Seen 2026-12-29 on ea23447: arm64 passed and the whole suite passed on the Mac with Qt 6.8.3 offscreen, but on amd64 `theSecurityControlIsForOwners` did not get "Security Control" into view, and six tests after it failed (chats, the search, Inks), most likely because Settings was left open. Two things to do:
    - **`clickTopic` in `tst_shell.cpp`** scrolls the side list of Settings and gives up after 20 tries of 50 ms, one second in all. On a slow machine the list may still be moving or laying itself out. Suggestion: wait for the row to be seen with `QTRY_VERIFY` (five seconds, as elsewhere), set `contentY` again on each try, and find out what moves the row: Security Control is the last topic, and only there for owners.
    - **One failed test leaves the next ones in a wrong state.** There is no `init()` or `cleanup()` in `ShellTest`: each test cleans up after itself, but not when it fails half way. Suggestion: a `cleanup()` that goes home, closes what is open (Settings, sheets, the list of open apps, the search) and turns switches back, so that each test starts from the home screen whatever happened before.
    - **The build takes about 20 minutes, 13 of them the tests** (amd64, 2026-12-29: packages 1 min, build, test and package 19.5 min; arm64 16 min). The developer wants it faster, by these two:
      1. **The tests in four parts at the same time.** All 157 run one after the other in one program (`tst_shell`), while GitHub's machines have four cores. QtTest can run chosen tests, and CTest can run several programs at once: four groups of about equal time, run with `ctest -j4`. Each test has a home folder of its own already, but that they do not disturb each other (files in `$XDG_RUNTIME_DIR`, environment variables) must be tried. Guess: the tests from 13 to 4 or 5 minutes.
      2. **Less waiting.** `closeWithEscape()` holds Esc for 1.2 s and is called 139 times, about 3 minutes; and 363 fixed `qWait` make at least 2 minutes more, more where they are in helpers called often. Suggestion: a shorter hold only in the tests (the 0.8 s of `HomeButton.qml` as a property the tests may lower), and fixed waits turned into waiting for what is to happen (`QTRY_*`), which also makes them less dependent on time. Guess: 3 to 4 minutes less.
      With both, the whole build in perhaps 8 to 10 minutes instead of 20; not measured.
    Until then, a red amd64 build where arm64 is green is tried again once ("Re-run failed jobs") before anything is looked for in the code. Also known from earlier runs: one of the update tests fails at random.

### Suggested order

- Security: try the Bluetooth codes and Trust this network on the test computer (decisions.md, "Not tried on Linux").
- Measure in the virtual machine and on the test computer before anything is claimed in goals.md.
- Tests: steadier tests (44), before the next large piece of work such as 38, so that a red build says something.
- Two screens: first the faults found with 0.8.3.3 and 0.8.3.4 (the strip, the black built-in screen), then 38, which takes 35 and 36 with it.
- Privacy: Firefox's crash reports (39), after the screen faults.
- Design: the list of open apps (40) and the screen pictures (43) with 38; the login screen's password field (41) can come any time.
- Security: rules that only allow, and outgoing traffic as a rule (42), tried on the test computer with real nft.
