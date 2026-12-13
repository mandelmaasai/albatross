# distro

Package lists, defaults and configuration for live-build. No ISO can be built yet.

`package/` holds what makes Debian into Albatross: the login screen at start, no boot menu, and what Albatross may do as administrator. It all goes into one package, `albatross_<version>_<architecture>.deb`, together with the programs.

## Releasing a version

**Once, before the first signed version,** on the developer's computer:

```bash
distro/release/keys.sh
git add distro/package/release-signers
git commit -m "Keys for signing versions"
git push
```

It makes two keys in `~/.albatross-keys` and asks for a passphrase for each. Keep a copy of the folder somewhere safe, and move `reserve` away from the computer. If both are lost, no installed Albatross can be updated.

**For each version,** commit and push as usual. When what is on `main` is to be a version:

```bash
git tag v0.2
git push origin v0.2
```

GitHub builds and tests it for x86-64 and ARM, installs the package as a check, and puts both packages under [Releases](https://github.com/mandelmaasai/albatross/releases). Version numbers have to grow.

Installed computers hear nothing of it until it is signed. When GitHub is done:

```bash
distro/release/publish.sh 0.2 "What is new, in one line"
```

It fetches the packages, signs their checksums with your key, and pushes `release/latest` and its signature. From then on **Check for updates** finds it. A version cannot be called back from those who have installed it: release a new one instead.

To install one by hand, in the virtual machine (`arm64`; an ordinary computer takes `amd64`):

```bash
wget https://github.com/mandelmaasai/albatross/releases/download/v0.2/albatross_0.2_arm64.deb
sudo apt-get install ./albatross_0.2_arm64.deb
sudo reboot
```

Installing by hand checks no signature. It is needed once: a version without the button cannot update itself.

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
- **Something is wrong on the screen:** log in over SSH or on another console (Ctrl+Alt+F2), and look at `sudo journalctl -t albatross`.
- **Back to the text console:** `sudo systemctl disable greetd && sudo reboot`.
- What `install.sh` builds is version `0.0.0~dev`, and any released version replaces it.
- **Only try it, without installing:** `distro/vm/setup.sh`, then `labwc -s "$PWD/build/albatross"`, with `WLR_RENDERER=pixman QT_QUICK_BACKEND=software` in front.

**Tried:** `install.sh` in its first form, and logging in. **Not tried:** the package. Note here what does not work.

## The browser

Firefox ESR with DuckDuckGo as search engine and start page. DuckDuckGo's own browser does not exist for Linux.

The settings are in `config/includes.chroot/etc/firefox/policies/policies.json`.

**Not tried:** check in a virtual machine that `about:policies` shows the settings. The Debian package has in the past read from another folder than expected ([bug 979821](https://bugs.debian.org/cgi-bin/bugreport.cgi?bug=979821)).
