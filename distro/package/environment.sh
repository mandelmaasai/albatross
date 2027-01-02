# Shared by the login screen and the sessions. Read, not run.

# The keyboard chosen when Debian was installed.
if [ -r /etc/default/keyboard ]; then
    . /etc/default/keyboard
    export XKB_DEFAULT_LAYOUT="${XKBLAYOUT:-}" XKB_DEFAULT_MODEL="${XKBMODEL:-}"
    export XKB_DEFAULT_VARIANT="${XKBVARIANT:-}" XKB_DEFAULT_OPTIONS="${XKBOPTIONS:-}"
fi
# What this particular computer needs, such as drawing without a graphics card.
if [ -r /etc/albatross/environment ]; then
    set -a
    . /etc/albatross/environment
    set +a
fi
export ALBATROSS_SYSTEM=1 XDG_CURRENT_DESKTOP=Albatross
# No crash reports to Mozilla: Debian's Firefox ESR can send them, and asks with
# the box ticked. Turned off here so it holds however Firefox is started.
export MOZ_CRASHREPORTER_DISABLE=1
# Apps built on Chromium, such as Claude, ChatGPT and VS Code, keep their secrets in
# GNOME Keyring only on a desktop they know; "Albatross" is not one, and then they
# keep them unencrypted. GNOME sets this for older programs, which is what Chromium
# still looks for, and it changes little else (XDG_CURRENT_DESKTOP would change more).
export GNOME_DESKTOP_SESSION_ID=this-is-deprecated
