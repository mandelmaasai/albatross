#!/bin/sh
# Makes the two keys that versions of Albatross are signed with, once. Run it on
# the developer's computer. The secret parts stay in ~/.albatross-keys, outside
# the project; the public parts are written to distro/package/release-signers.
set -e

root=$(cd "$(dirname "$0")/../.." && pwd)
keys=${ALBATROSS_KEYS:-$HOME/.albatross-keys}
signers=$root/distro/package/release-signers

if [ -e "$keys/release" ] || [ -e "$keys/reserve" ]; then
    echo "There are already keys in $keys. They are not written over." >&2
    exit 1
fi
mkdir -p "$keys"
chmod 700 "$keys"

for name in release reserve; do
    echo
    echo "The $name key. Give it a passphrase, and keep it somewhere safe."
    ssh-keygen -q -t ed25519 -C "albatross-$name" -f "$keys/$name"
    printf 'albatross namespaces="albatross-release" %s\n' "$(cat "$keys/$name.pub")" >> "$signers"
done

echo
echo "Made. Now:"
echo "  1. Copy the folder $keys to somewhere safe, and move 'reserve' away from this computer."
echo "     If both are lost, no installed Albatross can be updated."
echo "  2. Commit distro/package/release-signers. It holds only the public parts."
