# Releasing a new version

How a change gets from the code to the computers that run Albatross.

## In short

```bash
git add -A
git commit -m "What changed"
git push                                   # wait until Actions is green
git tag v0.5
git push origin v0.5                       # wait until Actions is green
distro/release/publish.sh 0.5 "What is new"
```

Then, on each computer: **Settings, About, Check for updates, Install, Restart**.

All commands on this page are run **on the Mac, in the project folder**, unless something else is said.

## How it works

1. Pushing a **tag** such as `v0.5` makes GitHub build, test and package that version for x86-64 (`amd64`) and ARM (`arm64`), and put both packages under [Releases](https://github.com/mandelmaasai/albatross/releases).
2. Installed computers ignore them until the version is **signed**. `publish.sh` signs it with a key that only you have, and pushes `release/latest` and `release/latest.sig` to `main`.
3. **Check for updates** reads those two files, checks the signature against the keys that came with the installed version, and offers the new one if its number is higher.
4. The same button also fetches Debian's lists and offers Debian's updates, Firefox among them. They are signed by Debian, not by you, and come whether or not there is a new Albatross. **Install** installs Albatross first and Debian's updates after it.

## Step by step

### 1. Make the change and try it

```bash
./run.sh          # build and start on the Mac
./run.sh test     # run the tests
```

If the change concerns Linux (the network, sound, logging in, the package), also try it in the virtual machine, see [Trying a change without releasing it](#trying-a-change-without-releasing-it).

If the change makes a new network connection, add it to [privacy.md](privacy.md). Record new decisions in [decisions.md](decisions.md).

### 2. Commit and push

```bash
git status                  # what has changed
git add -A
git commit -m "What changed"
git push
```

If you worked on a branch, merge it into `main` first. Versions are made from `main`.

Open [Actions](https://github.com/mandelmaasai/albatross/actions) on GitHub and wait until the run is green. It builds and tests on Debian, which the Mac cannot do.

### 3. Mark the version

Choose a number higher than the last one. `git tag` lists those that exist.

```bash
git tag v0.5
git push origin v0.5
```

A new run starts under Actions. Wait until **Debian 13, amd64**, **Debian 13, arm64** and **Release** are all green.

### 4. Sign it

```bash
distro/release/publish.sh 0.5 "What is new, in one line"
```

It asks for the passphrase of your `release` key; nothing shows while you type. Further lines of news can be given as more texts in quotes.

It ends with `Version 0.5 is out.` From then on, installed computers can find it. **A version cannot be called back** from those who have installed it. If something is wrong with it, fix it and release the next number.

### 5. Update a computer

In Albatross:

1. **Settings, About, Check for updates.**
2. Type your password and press **Install**. A restricted profile cannot do this. Do not turn the computer off meanwhile.
3. Press **Restart** on the power button. Logging out is not enough if the version brings new services.

**About** then shows the new number.

## Trying a change without releasing it

This builds the code as it is on the Mac and installs it in the virtual machine. Committing is not needed.

On the Mac (`USER@ADDRESS` is your user and the machine's address, which `hostname -I` shows in the machine):

```bash
distro/vm/sync.sh USER@ADDRESS
```

Run it on the Mac, never in the machine. The script refuses to run anywhere else, because there it would copy the machine's home folder into itself until the disk is full. The machine needs about 3 GB free, which `df -h /` shows; `install.sh` checks it.

In the SSH window:

```bash
cd ~/albatross
distro/vm/install.sh
```

When it ends with `Installed. Restart with: sudo reboot`:

```bash
sudo reboot
```

About then shows `0.0.0~dev`. Every released version counts as newer, so **Check for updates** offers the latest release, and installing it replaces what you were trying.

## Installing by hand

For a new computer, or one whose Albatross cannot update itself. It checks no signature. On the computer (`arm64` is the virtual machine on the Mac, an ordinary computer takes `amd64`):

```bash
wget https://github.com/mandelmaasai/albatross/releases/download/v0.5/albatross_0.5_arm64.deb
sudo apt-get install ./albatross_0.5_arm64.deb
sudo reboot
```

## When something goes wrong

### A run is red under Actions

Open the run, then the red job, then the red step, and search for `FAIL!`, `error:` or `CMake Error`. `exit code 8` means that a test failed.

If the same code has passed before, the test may be one that fails now and then: press **Re-run failed jobs**, and fix the test later. If the code is at fault, fix it, commit, push, and use a new version number.

### publish.sh stops

| Message | What to do |
|---|---|
| `There is no key in …` | The keys are not on this computer. Copy them back to `~/.albatross-keys`, or see [Signing keys](#signing-keys) |
| `Switch to the branch main first.` | `git switch main` |
| `There is no tag v… here.` | Do step 3, or `git fetch --tags` |
| `Push or pull first: …` | `git pull`, then `git push` |
| `Version … does not hold your public key.` | The version was marked before the key was committed. Mark a new number |
| `… is not under Releases.` | GitHub has not finished, or the run failed |
| `incorrect passphrase` | Try again, or see [Signing keys](#signing-keys) |

If it has committed `Release …` but could not push, run `git push`.

### Check for updates says something else than expected

| Message | Meaning and what to do |
|---|---|
| `You have the latest version.` | The version is not signed yet (step 4), or GitHub has not passed it on: wait a few minutes |
| `The signature does not match. Nothing was installed.` | The computer does not trust the key that signed. This happens after the keys have been replaced: install once by hand |
| `GitHub could not be reached.` | Check the network |
| `That version has no package for this computer.` | The signed file lacks this architecture. Release a new number |
| `The package is not the one that was signed.` | The package on GitHub was changed after signing. Release a new number |
| `The installation did not work.` | On the computer: `sudo journalctl -u albatross-update -n 50` |

## Signing keys

There are two, made by `distro/release/keys.sh`:

| File | Use |
|---|---|
| `~/.albatross-keys/release` | Signs every version |
| `~/.albatross-keys/reserve` | If `release` is lost |

Their public halves are in `distro/package/release-signers`, which goes into every package. **Keep both passphrases in a password manager and a copy of the folder somewhere safe.** A passphrase cannot be recovered. Never put the files or the passphrases in the project.

To try a passphrase, which prints the public key if it is right:

```bash
ssh-keygen -y -f ~/.albatross-keys/release
```

### release is lost, reserve works

Nothing has to be installed by hand. Sign with `reserve` like this:

```bash
mkdir -p ~/.albatross-keys/use-reserve
ln -sf ../reserve ~/.albatross-keys/use-reserve/release
ln -sf ../reserve.pub ~/.albatross-keys/use-reserve/release.pub
ALBATROSS_KEYS=~/.albatross-keys/use-reserve distro/release/publish.sh 0.5 "What is new"
```

To get a new everyday key, make it and put it in the place of the old one:

```bash
mv ~/.albatross-keys/release ~/.albatross-keys/release.lost
mv ~/.albatross-keys/release.pub ~/.albatross-keys/release.lost.pub
ssh-keygen -t ed25519 -C albatross-release -f ~/.albatross-keys/release
sed -i '' '/ albatross-release$/d' distro/package/release-signers
printf 'albatross namespaces="albatross-release" %s\n' "$(cat ~/.albatross-keys/release.pub)" >> distro/package/release-signers
```

Commit and tag as usual, and sign **that** version with `reserve`, which is what the installed computers trust. From the version after it, use the new `release` key.

### Both are lost

Installed computers can then not be updated with the button.

```bash
mv ~/.albatross-keys ~/.albatross-keys.old
sed -i '' '/^albatross /d' distro/package/release-signers
distro/release/keys.sh
git add distro/package/release-signers
git commit -m "New keys for signing versions"
git push
```

Release a new version number, and on every computer install it once [by hand](#installing-by-hand). After that the button works again.
