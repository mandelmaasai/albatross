# distro

Package lists, defaults and configuration for live-build, which makes the ISO: Albatross on a USB stick (see below). It cannot install itself yet.

`package/` holds what makes Debian into Albatross: the login screen at start, no boot menu, and what Albatross may do as administrator. It all goes into one package, `albatross_<version>_<architecture>.deb`, together with the programs.

## Releasing a version

See [docs/releasing.md](../docs/releasing.md): from a change in the code to the computers that run Albatross, and the signing keys.

`build-packages.list` is what it takes to build on Debian 13. The automated build (`.github/workflows/build.yml`) builds and tests every push on x86-64.

## Trying it in a virtual machine

On the Mac:

1. Install UTM: `arch -arm64 /opt/homebrew/bin/brew install --cask utm`
2. Download the small installation image of Debian 13 for **arm64** from <https://www.debian.org/distrib/netinst>.
3. In UTM: **Create a New Virtual Machine, Virtualize, Linux**, and choose the image. Give it **2048 MB** of memory, as the goal is, and about 20 GB of disk.
4. Install Debian. **Leave the root password empty**, which gives your user `sudo`. At "Software selection", untick the desktop environment and GNOME; keep "standard system utilities".

In the virtual machine, logged in at the text console:

```bash
sudo apt-get install -y git
git clone https://github.com/mandelmaasai/albatross.git
cd albatross
distro/vm/install.sh
sudo reboot
```

It then starts straight into Albatross, with no boot menu. Your Debian user is the first profile, with the same password. More profiles are made on the login screen, and each becomes a Debian user. Shut down and Restart on the power button act on the virtual machine itself.

Without `git`, copy from the Mac instead: `rsync -az --exclude build --exclude .claude ./ USER@ADDRESS:albatross/`.

- **After a change:** run `distro/vm/install.sh` again and restart.
- **With the graphics card** (tried 2026-12-18): shut the machine down and, in UTM, choose **Edit, Display, virtio-gpu-gl-pci (GPU Supported)**. Albatross draws without a graphics card in virtual machines, so also empty the file that says so, and restart: `echo '# Draws with the graphics card.' | sudo tee /etc/albatross/environment`. Do not remove the file, or the next update makes it again.
- **Something is wrong on the screen:** log in over SSH or on another console (Ctrl+Alt+F2), and look at `sudo journalctl -t albatross`.
- **The phone with the sign-in codes is lost**, and the codes written down too: an owner signs in and runs `sudo rm /var/lib/albatross/totp/USER` in the terminal. If that is the only owner, start the computer from a USB stick with Linux and remove the file from its disk (Debian's recovery mode does not let anybody in, as there is no root password).
- **Back to the text console:** `sudo systemctl disable greetd && sudo reboot`.
- What `install.sh` builds is version `0.0.0~dev`, and any released version replaces it.
- **Only try it, without installing:** `distro/vm/setup.sh`, then `labwc -s "$PWD/build/albatross"`, with `WLR_RENDERER=pixman QT_QUICK_BACKEND=software` in front.

**Tried:** `install.sh` in its first form, and logging in. **Not tried:** the package. Note here what does not work.

## Making an ISO

The ISO is built in the Debian virtual machine above, not on GitHub, with `distro/iso/build.sh`. It starts Albatross from a USB stick, or in a virtual machine, without touching the computer's disk. Nothing there is kept after a restart.

In the virtual machine, after `distro/vm/sync.sh` on the Mac:

```bash
cd ~/albatross
distro/iso/build.sh arm64    # for a new virtual machine on the Mac, Albatross from the code here
distro/iso/build.sh amd64    # for an x86 computer, the latest version under Releases
```

- It needs about 6 GB free. If there is less, it clears what is not needed, step by step, until there is: Debian's downloaded packages, the log beyond 50 MB, what is left of stopped builds, and the earlier ISO of the same kind (amd64 or arm64), which the new one replaces; then the packages downloaded for the other kind; then, for amd64, `~/albatross/build`. ISOs of the other kind are never removed: it says which to fetch and remove. The ISO ends up in `~/albatross-iso`, with what went wrong in `~/albatross-iso/work-ARCH/build.log`.
- **arm64** takes about half an hour the first time. **amd64** is made through emulation (qemu), as the virtual machine is ARM, and takes an hour or more. Downloaded packages are kept, so the next time is faster.
- Albatross for amd64 cannot be built from the code on ARM, so it is the latest version under Releases, checked against the signature as an update is. Another package: `distro/iso/build.sh amd64 FILE.deb`.
- What goes in: `config/package-lists` (with firmware for Wi-Fi and graphics on x86), `config/includes.chroot`, `config/hooks/live`, and the package of Albatross.
- **The boot menu** is Albatross's own, in `config/bootloaders`: the logo with the Aurora mark on Winter Night (`splash.svg`, which live-build draws as a picture), **Start Albatross** and **Start Albatross in safe mode**, and the first starts by itself after 3 seconds. `grub-pc` is the menu when the computer starts with UEFI (also in UTM), `isolinux` and `syslinux_common` when it starts the old way (BIOS). They replace live-build's own files of the same names (`/usr/share/live/build/bootloaders`); its other files are still used. The letters are Poppins, which `build.sh` makes into GRUB's kind of font.

**Started from the ISO**, the profile **Guest** is logged in at once. It is the owner, and its password is `live` (`config/includes.chroot/etc/live/config.conf.d/albatross.conf`). Whether to draw without a graphics card is decided as it starts, as in a virtual machine.

**Fetch it to the Mac:** `scp USER@ADDRESS:albatross-iso/albatross-0.8-amd64.iso ~/Downloads/`

**Try it in UTM:** **Create a New Virtual Machine, Virtualize, Linux**, choose the arm64 ISO under **Boot ISO Image**, give it **2048 MB** of memory, and a small disk, which is not used.

**Put it on a USB stick**, on the Mac. Everything on the stick is lost.

```bash
diskutil list external          # find the stick: /dev/diskN, and check its size
diskutil unmountDisk /dev/diskN
sudo dd if=~/Downloads/albatross-0.8-amd64.iso of=/dev/rdiskN bs=4m status=progress
diskutil eject /dev/diskN
```

Then start the computer from the stick: usually a key just after it is turned on (F12, F9, F11 or Esc) brings up a list of what it can start from. If the computer refuses, turn off Secure Boot in its settings.

**Tried** (2026-12-22): the arm64 ISO starts in UTM, after the first choice in the boot menu, into Albatross as Guest. **Not tried:** the amd64 ISO, on a USB stick and on a real computer. Note here what does not work.

## The browser

Firefox ESR with DuckDuckGo as search engine and start page. DuckDuckGo's own browser does not exist for Linux.

The settings are in `config/includes.chroot/etc/firefox/policies/policies.json`. They are Firefox's own way for schools and companies to set it up, and stay when Firefox is updated:

- Few buttons, for a finger: Back, Forward, Reload, Home, zoom (−, the size, +), the address bar and Downloads; the tabs with +; the favourites always shown; the menu. The toolbar is set in `browser.uiCustomization.state` at every start of Firefox, so a profile always has it. The buttons taken away are marked as seen, so that an update does not put them back.
- Larger icons (24 pixels instead of 16), higher tabs and favourites, and no Firefox View, list of tabs, extensions button or buttons that close the window: `shell/firefox/userChrome.css`, which Albatross puts in each Firefox profile (`shell/src/firefoxlook.cpp`) and `toolkit.legacyUserProfileCustomizations.stylesheets` turns on. A brand new Firefox profile has it from its second start. Firefox's touch size (`browser.uidensity` 2) is on as well, but alone it makes a button only 2 pixels larger.
- A shorter menu: no Firefox account, import from other browsers, feedback or desktop background.
- No tips, suggestions or AI from Mozilla.
- No crash reports to Mozilla: `MOZ_CRASHREPORTER_DISABLE=1` for the whole session (`package/environment.sh`), and sending them locked off in the policies.

Debian 13 has Firefox ESR 153. The policies are read from `/etc/firefox/policies/policies.json`; `about:policies` shows them.

**Esc over the browser**, and over every other program: `albatross-keys.socket` and `albatross-keys.service` start the helper `shell/system/keys.c`, which reads the keyboards and tells Albatross only when Esc is pressed and let go. It runs as a user of its own made by systemd, in the group `input`, without network or anything to write to, and only the group `albatross` may open its socket.

**An Xbox controller over Bluetooth** is read by Linux with its right stick on Z and RZ and its triggers on BRAKE and GAS, where Firefox and games look for the triggers and find nothing. `pad.rules` (in udev) finds a controller with that layout, hides it from programs and starts `albatross-pad@.service`, which runs `shell/system/pad.c` for it: that makes a controller of its own with the usual layout (right stick RX and RY, triggers Z and RZ) and moves every press across, until the controller is gone. It runs as root for `/dev/uinput`, but with no powers beyond that, no network and nothing to write to.

**Tried** in the virtual machine: `about:policies` shows the settings, and Esc held closes Firefox. **Not tried:** the toolbar set at every start, and `userChrome.css`.
