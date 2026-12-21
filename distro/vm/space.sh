#!/bin/sh
# Shows what takes room on the computer, and which of it is only cache, leftovers or
# files that nothing uses. It changes nothing: it only reads. Run it in the machine,
# as the user that uses Albatross (it asks for the password for what only root may read):
#   sh distro/vm/space.sh
# The numbers are in MB.

# What only root may read is read as root. Asked for once, here, so that a missing
# password or a missing sudo is said and not hidden.
if [ "$(id -u)" -eq 0 ]; then
    root() { "$@"; }
elif command -v sudo > /dev/null 2>&1; then
    echo "Asking for your password, to read what only root may read."
    sudo -v || { echo "sudo did not accept it. Run this as root instead: su -, then sh $0" >&2; exit 1; }
    root() { sudo "$@"; }
else
    echo "sudo is not installed. Run this as root instead: su -, then sh $0" >&2
    exit 1
fi

mb() {
    # Size of each given path in MB, the largest first; what is not there is left out.
    for path in "$@"; do
        [ -e "$path" ] && root du -sxm "$path" 2> /dev/null
    done | sort -rn | head -${TOP:-12}
}

echo "== The whole disk"
df -m / | tail -1

echo
echo "== The biggest folders at the top"
root du -xm -d 1 / 2> /dev/null | sort -rn | head -12

echo
echo "== Under /usr and /var"
root du -xm -d 1 /usr /var 2> /dev/null | sort -rn | sed -n 1,16p

echo
echo "== Caches and leftovers of the system (they can be made again, or are not used)"
mb /var/cache/apt /var/lib/apt/lists /var/cache/debconf /var/cache/fontconfig \
   /var/log /var/log/journal /tmp /var/tmp /var/crash /var/lib/systemd/coredump \
   /var/cache/man /var/cache/ldconfig /var/backups /var/lib/flatpak

echo
echo "== Text for other languages, handbooks and manuals (rarely used)"
mb /usr/share/doc /usr/share/man /usr/share/locale /usr/share/info /usr/share/i18n \
   /usr/share/zoneinfo /usr/share/icons /usr/share/fonts /usr/lib/locale

echo
echo "== Kernels and boot files (an old kernel can be taken away)"
ls /boot 2> /dev/null | grep -E '^vmlinuz|^initrd' || true
mb /boot /lib/modules /usr/lib/firmware

echo
echo "== In your home folder (what is cache is made again when needed)"
mb "$HOME/.cache" "$HOME/.local/share" "$HOME/.var" "$HOME/.config" "$HOME/Albatross" \
   "$HOME/.local/share/flatpak" "$HOME/.local/share/Trash" "$HOME/albatross" \
   "$HOME/.mozilla" "$HOME/.cache/mozilla" "$HOME/.cache/thumbnails"

echo
echo "== The data of each Flathub app that is kept in the home folder (.var/app)"
if [ -d "$HOME/.var/app" ]; then
    for dir in "$HOME"/.var/app/*; do
        [ -d "$dir" ] || continue
        printf '%s MB  %s\n' "$(du -sm "$dir" 2> /dev/null | cut -f 1)" "$(basename "$dir")"
        for part in cache data config; do
            [ -d "$dir/$part" ] && printf '      %s MB  %s\n' "$(du -sm "$dir/$part" 2> /dev/null | cut -f 1)" "$part"
        done
    done | head -40
else
    echo "(none)"
fi

echo
echo "== Flathub: what is installed, and what nothing needs (runtimes left behind)"
if command -v flatpak > /dev/null 2>&1; then
    flatpak list --user --columns=application,size,origin 2> /dev/null | head -30
    echo "-- Not used by any app (these would be removed by: flatpak uninstall --user --unused):"
    flatpak uninstall --user --unused --assumeno 2>&1 | grep -E '^ *[0-9]+\.' | head -20 || true
else
    echo "(flatpak is not installed)"
fi

echo
echo "== Debian: the packages that nothing needs any more (apt-get autoremove would take them)"
apt-get --simulate autoremove 2> /dev/null | grep '^Remv' | awk '{print $2}' | tr '\n' ' '
echo
echo
echo "== Debian: the largest packages (MB)"
dpkg-query -W -f='${Installed-Size}\t${Package}\n' 2> /dev/null | sort -rn | head -25 |
    awk -F '\t' '{ printf "%d MB  %s\n", $1 / 1024, $2 }'

echo
echo "== Packages that are only left as settings after a removal (not purged)"
dpkg -l 2> /dev/null | awk '$1 == "rc" { print $2 }' | tr '\n' ' '
echo
