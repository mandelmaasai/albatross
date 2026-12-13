#!/bin/sh
# Turns a Debian 13 in a virtual machine into Albatross: builds it, installs it,
# and starts it instead of the text console, with no boot menu. Run it as the
# ordinary user, who becomes the first profile; it asks for sudo itself. Run it
# again after a change. To go back: sudo systemctl disable greetd
set -e

root=$(cd "$(dirname "$0")/../.." && pwd)
files=$root/distro/config/includes.chroot
user=$(id -un)
if [ "$user" = root ]; then
    echo "Run this as your own user, not as root." >&2
    exit 1
fi

# The tests are not installed, and building them takes long.
"$root/distro/vm/setup.sh" -DBUILD_TESTING=OFF
sudo apt-get install -y greetd sudo polkitd dbus-user-session libpam-systemd

sudo cmake --install "$root/build" --prefix /usr

put() { sudo install -D -m "$1" "$files$2" "$2"; }
put 644 /usr/libexec/albatross/environment.sh
put 755 /usr/libexec/albatross/greeter
put 755 /usr/libexec/albatross/session
put 644 /etc/albatross/labwc/rc.xml
put 644 /etc/greetd/config.toml
put 644 /etc/default/grub.d/albatross.cfg
# A mistake in this file would stop sudo, so it is checked first.
sudo visudo -cf "$files/etc/sudoers.d/albatross"
put 440 /etc/sudoers.d/albatross

# Profiles are the members of this group.
sudo groupadd -f albatross
sudo gpasswd -a "$user" albatross

# A virtual machine has no graphics card to draw with.
if systemd-detect-virt --quiet --vm; then
    printf 'WLR_RENDERER=pixman\nQT_QUICK_BACKEND=software\n' |
        sudo tee /etc/albatross/environment > /dev/null
fi

sudo update-grub
sudo systemctl enable greetd
sudo systemctl set-default graphical.target

echo
echo "Installed. Restart with: sudo reboot"
echo "Albatross then asks who is using it. Log in as $user, with the same password."
