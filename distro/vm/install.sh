#!/bin/sh
# Turns a Debian 13 in a virtual machine into Albatross from the code at hand:
# builds it, makes the package and installs it. Run it as the ordinary user, who
# becomes a profile; it asks for sudo itself. Run it again after a change.
# To go back: sudo apt-get remove albatross && sudo systemctl disable greetd
set -e

root=$(cd "$(dirname "$0")/../.." && pwd)
user=$(id -un)
if [ "$user" = root ]; then
    echo "Run this as your own user, not as root." >&2
    exit 1
fi

# The build and the packages need room. A full disk stops it halfway.
free=$(df -Pk "$root" | awk 'NR == 2 { print int($4 / 1048576) }')
if [ "$free" -lt 3 ]; then
    echo "Only $free GB is free on the disk, and this needs about 3 GB. Free some first: df -h /" >&2
    exit 1
fi

# The tests are not installed, and building them takes long.
"$root/distro/vm/setup.sh" -DBUILD_TESTING=OFF -DCMAKE_INSTALL_PREFIX=/usr

rm -f "$root"/build/albatross_*.deb
# An installation with sudo straight from the build folder leaves a list of the
# files behind that is root's, and cpack cannot write it anew.
rm -f "$root"/build/install_manifest*.txt
(cd "$root/build" && cpack)
# A marked version counts as newer than what is built here.
# Without what Debian only recommends, as the finished system.
sudo apt-get install -y --no-install-recommends --reinstall --allow-downgrades "$root"/build/albatross_*.deb

# Profiles are the members of this group.
sudo gpasswd -a "$user" albatross

echo
echo "Installed. Restart with: sudo reboot"
echo "Albatross then asks who is using it. Log in as $user, with the same password."
