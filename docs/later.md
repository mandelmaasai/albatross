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

18. **Measure first:** `Acquire::GzipIndexes` saves disk but makes apt's searches slower. Check also that Xwayland only starts when an X program needs it: nothing in Albatross starts it, and labwc starts it lazily, but that has not been seen. Swap settings (`vm.swappiness` 100, `vm.page-cluster` 0, from 2026-12-25) are what zram is usually given, not measured here either.
29. **Measure the memory after uBlock Origin** (2026-12-25): it takes some memory in Firefox, and should save more on pages with ads. Check also that Cloud games works with it.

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

### Suggested order

- Security: try the Bluetooth codes and Trust this network on the test computer (decisions.md, "Not tried on Linux").
- Measure in the virtual machine and on the test computer before anything is claimed in goals.md.
