# Later

Work that has been found but not done. Each item says what, where and a suggestion. When one is done, it moves to [decisions.md](decisions.md) and is taken away here. Nothing here has been measured: see [goals.md](goals.md).

## 2026-12-23: Security and performance

A review of the code. The base is sound: the root helpers never run anything through a shell, updates are signed, Flathub apps are shut in and `albatross-keys` is locked down well. The largest gaps are in **software installed afterwards** and in **what is not updated by itself**.

### Security: first

1. **The Debian store can install network services, and a plain "User" may do it.** The filter in [packages](../distro/package/packages) (lines 61–77) leaves out libraries, but not the sections `net` and `admin`, so `openssh-server`, `samba` or `tor` can be installed. They run as root and listen on the network. The role User may not open the terminal but may install them ([sudoers](../distro/package/sudoers), lines 37–38).
   - Only allow packages with a desktop app in the AppStream data, which is fetched already.
   - Let only owners install and remove Debian packages.
   - A User can today also remove apps the owner installed.
2. **Flathub apps are never updated.** Nothing calls `flatpak update`, so a browser or game from Flathub keeps its old holes. Suggestion: `flatpak update --user --noninteractive` in the same flow as Check for updates (needs no root), followed by `flatpak uninstall --unused`.
3. **Debian's security updates are only installed when somebody presses Install.** For the family that means never, also for Linux and OpenSSL. Suggestion: look at most once a day, with a notice on the home screen. A step further: install security updates in the background at low priority. Either goes in [privacy.md](privacy.md).
4. **The computer is not locked when the lid is closed.** logind puts it to sleep, but it wakes without the login screen, and the screen never turns off when nobody uses it. Suggestion: the login screen after sleep (a switch in Settings), and the screen off after some minutes, which also saves the battery on old laptops.
5. **The serial number can be read by every program, Flathub apps too.** [serial.conf](../distro/package/serial.conf) (line 3) makes `product_serial` readable by all, and Flatpak shows `/sys/class` inside the sandbox: a unique machine ID to follow somebody with, against principle 3. Suggestion: read it through hostname1 (`GetHardwareSerial`) with a polkit rule, only when This computer is opened, or drop the line.

### Security: second

6. **Restricted profiles can change every network** ([network.rules](../distro/package/network.rules), line 6): with `settings.modify.system` they can, say, change the DNS for all profiles. Give restricted only `network-control` and `wifi.scan`.
7. **No hardening flags when the root programs are built.** cpack is used, not dpkg-buildpackage, so Debian's default flags are not there. Add `-D_FORTIFY_SOURCE=3 -fstack-protector-strong -fstack-clash-protection -Wl,-z,relro,-z,now`, at least for `profiles`, `albatross-keys` and `albatross-pad`.
8. **A password of 4 characters is weak with encryption.** A stolen disk with a 4-digit password is opened in hours. Ask for a longer one, or warn, when encryption is turned on.
9. **Other sources of packages can take the place of Debian's own.** Programs like Spotify add their own apt source, which can then replace any Debian package, and Install upgrades from it as root. Suggestion: an apt pin giving `o=Debian` priority 600, so Debian always wins for its own packages. Try it first.
10. **Bluetooth devices that show a code cannot be paired.** A phone or another computer shows the same six numbers on both screens to compare, and some keyboards show numbers to type on them; old headsets ask for a PIN, often 0000. The numbers are what makes sure that nobody nearby has come in between. Today Albatross stops and says "asks for a code. Albatross cannot do that yet." ([bluetooth.cpp](../shell/src/bluetooth.cpp), `pairing()`). Suggestion: show the numbers in the pairing window, large, with "Yes, the same" and "No" for comparing, or "Type these numbers on the keyboard, then press Enter". Both must work with touch and a controller. For a PIN, try 0000 once. Never answer yes to numbers by itself.
11. **No firewall.** Albatross itself does not listen, but apps do: Spotify (port 57621), Steam, KDE Connect. One nftables rule that refuses what comes in costs almost nothing, but can stop casting and Steam streaming; write down the trade-off.

### Security: small

- [profiles.cpp](../shell/system/profiles.cpp) (line 631): `avatar` reads all of stdin as root before the size is checked. Read at most 256 KB.
- [greetd-service.conf](../distro/package/greetd-service.conf) (line 10): the login screen inherits `LimitMEMLOCK=infinity`. Give `greeter` the same `ulimit -l 8192` as `session`.
- `curl` lacks `--proto-redir =https` ([update](../distro/package/update), line 71; [build.sh](../distro/iso/build.sh), line 93). The signature protects the content, but a redirect to http would show what is fetched.
- The GitHub Actions are pinned to tags (`@v4`), not to commits.
- [privacy.md](privacy.md) says "None of this is encrypted by Albatross", which is no longer true with fscrypt.

### Software the user adds

| Way | Today | Suggestion |
|---|---|---|
| Flathub | Shut in well: only `~/Albatross`, no bus | Updates (2). Perhaps `--subset=verified` for the family |
| The Debian store | Runs as root, the filter too wide | 1 |
| Own .deb or apt source | The owner, in the terminal; the source stays | 9 |
| AppImage or script | Only from the terminal; Files runs no programs | Enough. But what runs as the user can read `accounts.json` and the WhatsApp keys: say so in privacy.md |

### Performance, with the same experience

1. **`pw-dump` is started every other second while another program is in front**, that is nearly all the time in Firefox ([sound.cpp](../shell/src/sound.cpp), line 35; [Main.qml](../shell/Main.qml), lines 152–157). Use one `pw-dump --monitor`, or PipeWire's own API.
2. **Each search in the Debian store unpacks all the AppStream data and reads it with awk** ([packages](../distro/package/packages), lines 82–147): tens of MB, seconds on an old processor. Use `appstreamcli search`, which has a cache, or make a small index after each `apt-get update`. The same for `packages list`: keep the answer until `/var/lib/dpkg/status` changes.
3. **apt in the background competes with what the user waits for.** The check for a new Firefox runs just as Firefox starts ([update](../distro/package/update), line 219). Run apt through `systemd-run -p Nice=19 -p IOSchedulingClass=idle -p CPUWeight=idle`, and wait a minute before checking.
4. **zram** (`systemd-zram-generator`) is likely the largest gain with 2 GB and Firefox. It never writes memory to the disk, which suits fscrypt.
5. **`GOMEMLIMIT`** (say 64 MiB) for the WhatsApp helper, which runs all the time when Show new messages is on.
6. **uBlock Origin from Debian** (`webext-ublock-origin-firefox`). Ads are what takes most of the processor on old computers. Its lists are fetched over the internet: privacy.md.
7. **Measure first:** `Acquire::GzipIndexes` saves disk but makes apt's searches slower. Check also that Xwayland only starts when an X program needs it.

The ring's animation and the other timers are fine: they stop when nothing is shown.

### What could leave Debian and Albatross

- **`perl`** ([package.cmake](../distro/package/package.cmake), line 69) is only for `deluser --remove-home`. `userdel -r` and `gpasswd -d` (in `passwd`) do the same. Perhaps 40–60 MB, not measured.
- **`xfonts-base`** (line 99) is old X fonts that today's programs do not use.
- **AppStream icons:** fetch one size, say 64×64, and turn off apt's hidpi targets. Less to fetch and to keep at each update of the lists.
- **Firmware:** the installer could later remove firmware for hardware the computer does not have, often over 100 MB.
- **`openssh-client`** is only for `ssh-keygen -Y verify`. It can be replaced, but it is a decision about the release keys: low priority.

Nothing heavy in Albatross itself: QML is loaded when needed, and the pictures are small.

### Suggested order

1. Quick and cheap: 1 (the Debian store), 5 (the serial number), 6 (the network rule) and the hardening flags.
2. Updates for Flathub and Debian.
3. Performance: `pw-dump` and the store's search, then zram.
4. The lock after sleep and the screen turning off.
5. Measure in the virtual machine and on the test computer before anything is claimed in goals.md.

## 2026-12-23: Old Linux kernels fill the disk

An installed Albatross is given a new Linux by Debian's updates, but the old ones are never removed: nothing runs `apt-get autoremove`. Each takes 300–400 MB, so a computer used for some years can lose several GB. Not a problem on the USB stick, where nothing is kept.

Suggestion: after each update ([update](../distro/package/update)), remove what nothing needs any more, as `apt-get autoremove` does. Debian itself keeps the Linux that runs and the one before it, to fall back on. `distro/vm/space.sh` already shows what it would take.

What is handled already: downloaded packages are not kept (`APT::Keep-Downloaded-Packages "false"`), the journal is at most 50 MB, and a Flathub app that is removed takes what only it used with it (`--unused`).

## 2026-12-24: Copy and paste

Today copy and paste go through Qt and Wayland: Ctrl+C, Ctrl+X and Ctrl+V in fields, Inks (formatted text, `Document::paste`) and Cells (cells as lines with tabs), Ctrl+Shift+C and V in the terminal. They work between Albatross and other programs such as Firefox. Two things are missing.

### Copy and paste with touch and a controller

Albatross's own fields have no way to copy or paste without a keyboard, against principle 2. Firefox has its own menu on a long press.

The developer's design: when something is chosen, a small menu shows **Copy**, **Paste** and **On Deck**. Pressing beside it or typing on makes it go away. It belongs to the **keyboard on the screen**, as it is for those who use touch; with a real keyboard it is Ctrl+C and Ctrl+V as before. No Cut: what is chosen is taken away with the backspace key after Copy.

- **Paste** is also there with nothing chosen, when something has been copied and the cursor is in a field, for example in an empty search box. **Copy** and **On Deck** only when something is chosen. On Deck goes the way of "+ On Deck" in Inks (`DeckSheet.qml`), with the chosen text as the suggestion.
- Where: either a **row at the top of the keyboard on the screen**, as the row of suggestions on a phone, or a small menu by what is chosen. Suggested: the row. It is reached with a controller by going up from the keys, with one highlight; it never covers the text, and there is no menu that has to go away. A menu by the text is nearer the finger, but harder with a controller. To be decided when it is built.
- **Choosing text with touch and a controller comes first**, and works badly today: Qt Quick chooses with the mouse, while a finger only moves the cursor. Perhaps a double tap for a word, with handles to drag, and for the controller a key on the keyboard on the screen that makes the arrows choose, as Shift and the arrows do. Try first what Qt gives (`selectByMouse`, touch handles).

### What is copied is lost when its program closes

In Wayland what is copied stays in the program it was copied from. When that program closes, it is gone, and Albatross closes the app left alone the longest when a fourth is opened (decisions.md). Copy a text in Firefox, open three other apps, and it can no longer be pasted.

Suggestion: Albatross takes over what is copied when the program it came from closes, only text and pictures, only in memory, never on the disk, and forgets it at sign-out. No new library: Qt's clipboard can hold it. It must be said in [privacy.md](privacy.md) that Albatross then keeps the last thing copied while it runs.

## 2026-12-24: X and Y in games that use SDL

`albatross-pad` gives an Xbox controller over Bluetooth X as `BTN_WEST` and Y as `BTN_NORTH`, so that they are right in Firefox (decisions.md). SDL, without a line of its own for the controller, reads `BTN_X` as X, so a game on the computer that uses SDL gets them the wrong way round. Albatross itself uses only A, B and the middle button.

Suggestion: give SDL a line for the new controller in the session's environment (`SDL_GAMECONTROLLERCONFIG` in [environment.sh](../distro/package/environment.sh)), which SDL 2 and 3 read in every program started from Albatross, Flathub's too. The new controller is `030000005e040000120b000001000000` (USB, 045e:0b12, version 1); its buttons in SDL's order are A, B, BTN_X (now Y), BTN_Y (now X), LB, RB, View, Menu, Xbox, the sticks and Share, so roughly `a:b0,b:b1,x:b3,y:b2,leftshoulder:b4,rightshoulder:b5,back:b6,start:b7,guide:b8,leftstick:b9,rightstick:b10,misc1:b11,leftx:a0,lefty:a1,lefttrigger:a2,rightx:a3,righty:a4,righttrigger:a5,dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8`. **Try it with a real game first**: a wrong line would also make A and B wrong in Albatross, which reads the controller through SDL.
