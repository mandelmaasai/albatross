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

30. **Enter on the keyboard on the screen does nothing in other programs.** In Firefox's address bar Enter does not go to the page. In drawio (from Flathub), Enter while writing text in a diagram makes drawio crash, and the session ends, so the user is signed out. Enter is pressed on Albatross's own small keyboard (`virtual-keyboard`, `src/waylandtyping.cpp`, `Method::enter`), whose keymap has only a few keys. When it is used, the window manager gives the program that keymap instead of the real one. Suggestion: first look at the logs after the crash (`journalctl -b -1`, labwc and Xwayland: drawio likely runs under Xwayland), then try a keymap that is the user's whole layout, or Enter sent as text (`commit_string("\n")`) where the field takes it. Copy and Paste over other programs (2026-12-25) use the same small keyboard, so try them at the same time.

    Found later on 2026-12-26, fixed but not yet tried on Linux: the session ending was Albatross, not drawio. The keyboard's window over other programs changed height as it was shown (the row of Copy and Paste made it 284 high, not 230), which labwc does not allow (`layer_surface has never been configured`), and it ended Albatross and the session; the window now hides before a new height (`KeyboardWindow.qml`). Enter, Copy and Paste: Erase worked but not they, because the small keyboard was never made: `Method::start` stopped once the input method was made, and labwc probably tells the input method before the virtual keyboard (not checked). Erase has a way without it (`delete_surrounding_text`); Enter became a line break as text, which a field of one line drops, and Copy and Paste have none. On the stick: Enter in Firefox's address bar and in drawio, Copy and Paste over Firefox.

31. **Installing a second app from Flathub while one is downloading does nothing.** `Flathub::install` returns at once while another is being installed (`m_working`), and nothing is said. Suggestion: a queue. The second shows **Queued** on its button and as a placeholder on the home screen, and starts by itself when the one before has been installed (or has failed). It can be taken out of the queue before it starts. The same for Debian's store, where the password is asked once for the whole queue.

32. **Bluetooth is sometimes missing after start.** Seen twice on the test computer (Intel Bluetooth, Cannon Lake); a restart brought it back. Settings then says there is no Bluetooth, as `bluetoothctl show` lists no controller. `dmesg` shows that the chip does not answer when the driver starts: `hci0: Reading Intel version command failed (-110)` and `command 0xfc05 tx timeout`. Firmware is there (`firmware-iwlwifi`). Loading the driver again (`modprobe -r btusb && modprobe btusb`) gives the same error, so that does not help. Next time, before restarting, try a USB reset of the chip:

    ```sh
    d=$(dirname $(grep -l 8087 /sys/bus/usb/devices/*/idVendor | head -1))
    echo 0 | sudo tee $d/authorized; sleep 2; echo 1 | sudo tee $d/authorized
    sleep 3; bluetoothctl show
    ```

    Note also whether a restart or turning the computer off and on fixes it. Suggestion: if the reset works, a root helper does it by itself when the chip fails at start. If not, Settings tells the difference between no Bluetooth and Bluetooth that did not start (the chip shows in `lsusb` but no controller), and says "Bluetooth didn't start. Turn the computer off and on again." `rfkill` is not on the stick; it is not needed for this.

### Suggested order

- Security: try the Bluetooth codes and Trust this network on the test computer (decisions.md, "Not tried on Linux").
- Measure in the virtual machine and on the test computer before anything is claimed in goals.md.
