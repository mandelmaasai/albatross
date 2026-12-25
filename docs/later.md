# Later

Work that has been found but not done. Each item says what, where and a suggestion. When one is done, it moves to [decisions.md](decisions.md) and is taken away here. Nothing here has been measured: see [goals.md](goals.md).

## 2026-12-23: Security and performance

A review of the code. The base is sound: the root helpers never run anything through a shell, updates are signed, Flathub apps are shut in and `albatross-keys` is locked down well. The largest gaps are in **software installed afterwards** and in **what is not updated by itself**.

Done on 2026-12-25 (decisions.md): the Debian store, where only owners get services; updates for Flathub; the serial number through hostnamed; networks for restricted profiles; hardening flags for the root programs; new passwords by Debian's rules, with a bar and Security Center (was 3); Debian's packages before other sources (was 4); a firewall (was 6). Each item below has a number of its own in this file; a number that is done is not used again.

### Security: first

1. **Debian's security updates are only installed when somebody presses Install.** For the family that means never, also for Linux and OpenSSL. Suggestion: look at most once a day, with a notice on the home screen. A step further: install security updates in the background at low priority. Either goes in [privacy.md](privacy.md).
2. **The computer is not locked when the lid is closed.** logind puts it to sleep, but it wakes without the login screen, and the screen never turns off when nobody uses it. Suggestion: the login screen after sleep (a switch in Settings), and the screen off after some minutes, which also saves the battery on old laptops.

### Security: second

5. **Bluetooth devices that show a code cannot be paired.** A phone or another computer shows the same six numbers on both screens to compare, and some keyboards show numbers to type on them; old headsets ask for a PIN, often 0000. The numbers are what makes sure that nobody nearby has come in between. Today Albatross stops and says "asks for a code. Albatross cannot do that yet." ([bluetooth.cpp](../shell/src/bluetooth.cpp), `pairing()`). Suggestion: show the numbers in the pairing window, large, with "Yes, the same" and "No" for comparing, or "Type these numbers on the keyboard, then press Enter". Both must work with touch and a controller. For a PIN, try 0000 once. Never answer yes to numbers by itself.

### Security: the firewall at home

26. **Networks to trust, past the firewall.** The firewall refuses everything that comes in unasked, also at home, so Steam Remote Play to this computer, KDE Connect, finding printers and other computers by name (mDNS) and games over the local network do not work. Suggestion: "Trust this network" for a saved Wi-Fi in Settings, which lets in what comes from the same network there, shown in Security Center. Only when somebody misses it.

### Security: small

7. [profiles.cpp](../shell/system/profiles.cpp) (line 631): `avatar` reads all of stdin as root before the size is checked. Read at most 256 KB.
8. [greetd-service.conf](../distro/package/greetd-service.conf) (line 10): the login screen inherits `LimitMEMLOCK=infinity`. Give `greeter` the same `ulimit -l 8192` as `session`.
9. `curl` lacks `--proto-redir =https` ([update](../distro/package/update), line 71; [build.sh](../distro/iso/build.sh), line 93). The signature protects the content, but a redirect to http would show what is fetched.
10. The GitHub Actions are pinned to tags (`@v4`), not to commits.
11. [privacy.md](privacy.md) says "None of this is encrypted by Albatross", which is no longer true with fscrypt.

### Software the user adds

| Way | Today | Suggestion |
|---|---|---|
| Flathub | Shut in well: only `~/Albatross`, no bus; updated with the rest | Perhaps `--subset=verified` for the family |
| The Debian store | Runs as root; only owners get what has no window | Enough |
| Own .deb or apt source | The owner, in the terminal; the source stays, but cannot replace Debian's own packages (pin) | Enough. Its own programs are still trusted as root |
| AppImage or script | Only from the terminal; Files runs no programs | Enough. But what runs as the user can read `accounts.json` and the WhatsApp keys: say so in privacy.md |

### Performance, with the same experience

12. **`pw-dump` is started every other second while another program is in front**, that is nearly all the time in Firefox ([sound.cpp](../shell/src/sound.cpp), line 35; [Main.qml](../shell/Main.qml), lines 152–157). Use one `pw-dump --monitor`, or PipeWire's own API.
13. **Each search in the Debian store unpacks all the AppStream data and reads it with awk** ([packages](../distro/package/packages), `add_pictures`, and for a profile that is not an owner also `only_windows`): tens of MB, seconds on an old processor. Use `appstreamcli search`, which has a cache, or make a small index after each `apt-get update`. The same for `packages list`: keep the answer until `/var/lib/dpkg/status` changes.
14. **apt in the background competes with what the user waits for.** The check for a new Firefox runs just as Firefox starts ([update](../distro/package/update), line 219). Run apt through `systemd-run -p Nice=19 -p IOSchedulingClass=idle -p CPUWeight=idle`, and wait a minute before checking.
15. **When earlyoom ends a program, nobody is told** ([earlyoom.conf](../distro/package/earlyoom.conf)): a tab or an app is just gone. Albatross could read it from the journal and post a notice. And `vm.swappiness` and `vm.page-cluster` for the swap in memory ([zram.conf](../distro/package/zram.conf)), once it has been measured.
16. **`GOMEMLIMIT`** (say 64 MiB) for the WhatsApp helper, which runs all the time when Show new messages is on.
17. **uBlock Origin from Debian** (`webext-ublock-origin-firefox`). Ads are what takes most of the processor on old computers. Its lists are fetched over the internet: privacy.md.
18. **Measure first:** `Acquire::GzipIndexes` saves disk but makes apt's searches slower. Check also that Xwayland only starts when an X program needs it.

The ring's animation and the other timers are fine: they stop when nothing is shown.

### What could leave Debian and Albatross

19. **`perl`** ([package.cmake](../distro/package/package.cmake), among the needs) is only for `deluser --remove-home`. `userdel -r` and `gpasswd -d` (in `passwd`) do the same. Perhaps 40–60 MB, not measured.
20. **`xfonts-base`** (also there) is old X fonts that today's programs do not use.
21. **AppStream icons:** fetch one size, say 64×64, and turn off apt's hidpi targets. Less to fetch and to keep at each update of the lists.
22. **Firmware:** the installer could later remove firmware for hardware the computer does not have, often over 100 MB.
23. **`openssh-client`** is only for `ssh-keygen -Y verify`. It can be replaced, but it is a decision about the release keys: low priority.

Nothing heavy in Albatross itself: QML is loaded when needed, and the pictures are small.

### Suggested order

- Debian's security updates by themselves (1).
- Performance: `pw-dump` (12) and the store's search (13).
- The lock after sleep and the screen turning off (2). Then it can have a row in Security Center, as the firewall has.
- Measure in the virtual machine and on the test computer before anything is claimed in goals.md.

## 2026-12-24: Choosing text with touch and a controller

Copy, Paste and On Deck are in a row above the keys of the keyboard on the screen, and what another program copied is kept when it closes (decisions.md, 2026-12-25). But Copy and On Deck only come when something is chosen, and **choosing text with touch and a controller works badly**: Qt Quick chooses with the mouse, while a finger only moves the cursor.

24. **Choosing text.** Suggestion: a double tap for a word, with handles to drag, and for the controller a key on the keyboard on the screen that makes the arrows choose, as Shift and the arrows do. Try first what Qt gives (`selectByMouse`, touch handles). It must work with one highlight at a time.

25. **All that is copied.** What another program copied is only seen by Albatross when Albatross has the keys afterwards. A small program on `wlr-data-control`, as `wl-clip-persist`, would see all of it, if that turns out to be needed.
