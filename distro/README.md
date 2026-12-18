# distro

Package lists, defaults and configuration for live-build. No ISO can be built yet.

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

## The browser

Firefox ESR with DuckDuckGo as search engine and start page. DuckDuckGo's own browser does not exist for Linux.

The settings are in `config/includes.chroot/etc/firefox/policies/policies.json`.

**Not tried:** check in a virtual machine that `about:policies` shows the settings. The Debian package has in the past read from another folder than expected ([bug 979821](https://bugs.debian.org/cgi-bin/bugreport.cgi?bug=979821)).
