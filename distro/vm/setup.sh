#!/bin/sh
# For trying Albatross in a virtual machine with Debian 13: installs what is
# needed and builds it. Run it as the ordinary user; it asks for sudo itself.
set -e

root=$(cd "$(dirname "$0")/../.." && pwd)
. /etc/os-release
if [ "$VERSION_CODENAME" != trixie ]; then
    echo "This is made for Debian 13 (trixie)." >&2
    exit 1
fi

# trixie-backports has a Go that is new enough. Only Go is taken from there.
echo "deb http://deb.debian.org/debian trixie-backports main" |
    sudo tee /etc/apt/sources.list.d/trixie-backports.list > /dev/null
sudo apt-get update
# The window manager and the browser, on top of what the build needs.
sudo apt-get install -y $(grep -v '^#' "$root/distro/build-packages.list") \
    labwc xwayland firefox-esr xdg-utils

# The browser with DuckDuckGo, as the finished system will have it.
sudo mkdir -p /etc/firefox/policies
sudo cp "$root/distro/config/includes.chroot/etc/firefox/policies/policies.json" \
    /etc/firefox/policies/policies.json

cmake -S "$root/shell" -B "$root/build" "$@"
# Two at a time: more does not fit in 2 GB of memory.
cmake --build "$root/build" --parallel 2 -- --keep-going

echo
echo "Built. From a text console, not inside another desktop, start it with:"
echo "  labwc -s $root/build/albatross"
echo "F11 fills the screen. The tests: ctest --test-dir $root/build --output-on-failure"
