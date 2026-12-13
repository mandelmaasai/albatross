#!/bin/sh
# Makes a version that GitHub has built known to every installed Albatross: signs
# the checksums of its packages with the key that only the developer has, and
# pushes the file and the signature.
#
#   distro/release/publish.sh 0.3 "What is new, in one line"
set -e

root=$(cd "$(dirname "$0")/../.." && pwd)
keys=${ALBATROSS_KEYS:-$HOME/.albatross-keys}
address=${ALBATROSS_PACKAGES_ADDRESS:-https://github.com/mandelmaasai/albatross/releases/download}
version=${1#v}
shift || true

fail() {
    echo "$1" >&2
    exit 1
}

echo "$version" | grep -Eqx '[0-9]+(\.[0-9]+)*' ||
    fail 'Use: distro/release/publish.sh 0.3 "What is new"'
[ -f "$keys/release" ] || fail "There is no key in $keys. Make one with distro/release/keys.sh."
cd "$root"
[ "$(git rev-parse --abbrev-ref HEAD)" = main ] || fail "Switch to the branch main first."
git rev-parse -q --verify "refs/tags/v$version" > /dev/null ||
    fail "There is no tag v$version here."
# Only the file about the version is to be pushed.
git fetch -q origin main
[ "$(git rev-parse HEAD)" = "$(git rev-parse origin/main)" ] ||
    fail "Push or pull first: main here and on GitHub are not the same."
# The key that the version itself trusts, or its users could not check this.
git show "v$version:distro/package/release-signers" | grep -qF "$(cut -d ' ' -f 2 "$keys/release.pub")" ||
    fail "Version $version does not hold your public key. Commit release-signers, then tag."

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
printf 'albatross 1\nversion %s\n' "$version" > "$work/latest"
for note in "$@"; do
    printf 'note %s\n' "$note" >> "$work/latest"
done
for architecture in amd64 arm64; do
    package=albatross_${version}_$architecture.deb
    echo "Fetching $package"
    curl --silent --show-error --fail --location --output "$work/$package" \
        "$address/v$version/$package" ||
        fail "$package is not under Releases. Has GitHub finished building?"
    checksum=$(shasum -a 256 "$work/$package" | cut -d ' ' -f 1)
    printf 'file %s %s\n' "$checksum" "$package" >> "$work/latest"
done

echo "Signing. The passphrase of your key:"
ssh-keygen -q -Y sign -f "$keys/release" -n albatross-release "$work/latest"
mkdir -p release
cp "$work/latest" "$work/latest.sig" release/
git add release/latest release/latest.sig
git commit -q -m "Release $version" -- release/latest release/latest.sig
git push -q origin main
echo "Version $version is out."
