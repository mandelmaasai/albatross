# Albatross

A Linux-based operating system with its own interface: a ring of app icons around a bird logo. The sketch is in `design/home-screen-sketch.png`.

## Three principles

Every change must satisfy all three.

1. **Light on resources.** It should give new life to computers about 10 years old. It runs with 2 GB RAM and uses less than 500 MB when idle. Weigh every new dependency against that budget.
2. **Easy to use.** Every function must be reachable with keyboard and mouse, with touch and with a gamepad. This holds for Albatross's own interface; programs that the user downloads need not work with touch or a gamepad. Only one thing is highlighted at a time. Every app has the albatross button (`shell/HomeButton.qml`) in the top left: to go back, hold it or hold Esc for 0.8 seconds while a circle closes around it; letting go cancels.
3. **Privacy.** No telemetry or anything like it. Every network connection the system makes must be listed in `docs/privacy.md`.

## Users

In this order: the developer, then family, then the public if it turns out well. Build for the first step now; an installer, broad hardware support and translations come later.

## Technology

- Base: Debian stable, 64-bit x86 only
- Window management: labwc (Wayland)
- Interface: Qt 6 / QML, with C++ for what QML cannot do
- WhatsApp: a helper program in Go (`shell/courier/`), because the library only exists there
- Gamepad: SDL
- Browser: Firefox ESR with DuckDuckGo, configured in `distro/`
- ISO build: live-build, run in the Debian virtual machine (`distro/iso/build.sh`)

The reasons are in `docs/decisions.md`. Record new and changed decisions there.

## Development

- `./run.sh` builds and starts the interface, `./run.sh test` runs the tests.
- MacBook with M1 Pro (ARM). The target is x86, so nothing built on the Mac runs on the test computer.
- The Mac also has an old Intel Homebrew in `/usr/local`. Qt is in `/opt/homebrew`.
- Linux is tested in a virtual machine (UTM) with ARM Debian.
- The ISO is built in the virtual machine (x86 through emulation) and tried from USB on an old computer.

## Folders

- `shell/` the interface
- `distro/` package lists, defaults and ISO build
- `design/` sketches and icons
- `docs/` goals, decisions, the privacy promise and what is left for later (`later.md`)
- `.github/workflows/` automated builds

## Ways of working

- Small steps. One branch for the work, not one per thing: no new branch is made unless the developer asks. Several sessions can share the folder, and a branch switch or a commit in one changes the files of the others.
- Work on `main`. A version is made from `main`, and `main` must always build: wait for a green build in GitHub before making one.
- Commit and push only when the developer asks.
- Everything in the repository and the interface is in English. The developer writes in Swedish, so reply in Swedish.
- **Interface language is clear and concise, not childish.** Write to the user and say *what* something is and what it means for them, not *how* it works under the hood, unless that touches privacy. Short and pithy beats long and simplified; established terms are fine (account, subscription, download). "Remove", not "Delete"; "Put back", not "Restore"; "Computer", not "Hard drive"; "Empty", not "Empty trash". Example: "Your sign-off, ready to add to any email." and "Saved automatically.", not "What you end your email with. Press Signature when you write an email, and it is put there." A button that takes something away is reddish (`danger` in `BarButton`). Where something that collects data is set up, say so under **Privacy**: "<company> collects the following:" and a list. This goes for buttons, messages, errors and help texts.
- Do not claim that a goal in `docs/goals.md` is met until it has been measured.
