# shell

The Albatross interface, written in Qt 6 / QML with some C++. It is a prototype: **Web**, **Diggy** (files), **Inks** (the word processor), **Squid** (chats) and **Settings** work, **Tick Tock** shows the time in its icon, and the other apps only show a placeholder.

## Running on the Mac

Qt is needed once:

```bash
arch -arm64 /opt/homebrew/bin/brew install qt
```

Then, from the root of the repository:

```bash
./run.sh        # build and start
./run.sh test   # build and run the tests
```

Quit with Cmd+Q.

## Documents

Diggy and Inks only see the folder `~/Albatross`. It is created empty the first time. Put pictures there to insert them into a document.

## Controls

In every app, hold Esc, or hold down the albatross button, until the circle around it is closed (1.3 seconds). Letting go earlier cancels. Dialogs and menus close at once with Esc.

| Where | Keyboard | Mouse |
|---|---|---|
| Home screen | Arrows or Tab to move, Enter to open | Point and click |
| Web | Cmd+L address bar, Enter to go | Back, address bar |
| Diggy | Tab between buttons, tree and list; arrows to move; Enter to open; Backspace to go up | Click |
| Settings | Up and Down between topics, Right into the choices, Left back, Enter to choose | Click |
| Squid | Tab between the chat tabs, Enter to show one | Click a tab |
| Inks | Cmd+S save, Cmd+B, Cmd+I, Cmd+U; Shift+Tab from the text to the toolbar | Toolbar |

Once you have clicked inside a web page, the keys go to the page.

There is no gamepad support yet, and touch is untried.

## Contents

- `Main.qml` window, home screen and the opening of apps
- `Ring.qml` the ring of apps, with clock and date
- `HomeButton.qml` the albatross button and its circle
- `Browser.qml` web page with address bar (prototype on Mac only)
- `FileManager.qml` Diggy
- `Editor.qml` Inks, with `ToolButton.qml`, `Choice.qml`, `Sheet.qml` and `ImagePicker.qml`
- `BarButton.qml` button for bars and dialogs
- `SettingsView.qml` Settings, with `Toggle.qml` and `Options.qml`; `Prefs.qml` what is chosen
- `Squid.qml` chats, with `ChatView.qml` (prototype on Mac only) and `chats.js`
- `apps.js` which apps are shown, `address.js` what the address bar does with text
- `src/` C++: startup, folders and documents
- `tests/` tests of the interface
- `images/` icons, bird and background
