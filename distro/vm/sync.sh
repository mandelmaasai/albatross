#!/bin/sh
# Sends the code as it is now, committed or not, to the virtual machine, where it
# is tried with distro/vm/install.sh. Run it on the Mac, never in the machine:
# there it would copy the machine's home folder into itself until the disk is full.
#   distro/vm/sync.sh USER@ADDRESS
set -e

if [ "$(uname -s)" != Darwin ]; then
    echo "Run this on the Mac, not in the virtual machine." >&2
    exit 1
fi
root=$(cd "$(dirname "$0")/../.." && pwd)
if [ ! -f "$root/CLAUDE.md" ] || [ ! -d "$root/distro/vm" ]; then
    echo "$root is not the Albatross folder." >&2
    exit 1
fi
target=${1:-$ALBATROSS_VM}
case "$target" in
*@*) ;;
*)
    echo "Say where it goes: distro/vm/sync.sh USER@ADDRESS" >&2
    exit 1
    ;;
esac

# The folder is named in full, so where this is run from does not matter.
rsync -az --exclude build --exclude .claude --exclude .DS_Store "$root/" "$target:albatross/"
echo "Sent. In the machine: cd ~/albatross && distro/vm/install.sh"
