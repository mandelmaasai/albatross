#!/bin/sh
# Makes an ISO of Albatross with live-build: a system that starts from a USB stick,
# or in a virtual machine, without touching the computer's disk. Run it in the
# Debian 13 virtual machine (distro/README.md), as the ordinary user; it asks for
# sudo itself.
#
#   distro/iso/build.sh arm64            for a virtual machine on the Mac, with
#                                        Albatross built from the code here
#   distro/iso/build.sh amd64            for an x86 computer, with the latest
#                                        version of Albatross under Releases
#   distro/iso/build.sh ARCH FILE.deb    with that package of Albatross
#
# The ISO ends up in ~/albatross-iso. An x86 ISO is made on ARM by running x86's
# programs through emulation (qemu), which takes much longer: an hour or more.
# Downloaded packages are kept in ~/albatross-iso, so the next time goes faster.
set -e

root=$(cd "$(dirname "$0")/../.." && pwd)
here=$(dpkg --print-architecture)
architecture=${1:-$here}
from=${2:-}
out=$HOME/albatross-iso
work=$out/work-$architecture
manifest_address=https://raw.githubusercontent.com/mandelmaasai/albatross/main/release
packages_address=https://github.com/mandelmaasai/albatross/releases/download

fail() {
    echo "$1" >&2
    exit 1
}

[ "$(id -u)" != 0 ] || fail "Run this as your own user, not as root."
. /etc/os-release
[ "$VERSION_CODENAME" = trixie ] || fail "This is made for Debian 13 (trixie)."
case $architecture in
amd64 | arm64) ;;
*) fail "Use: distro/iso/build.sh amd64, or distro/iso/build.sh arm64" ;;
esac
if [ -z "$from" ]; then
    if [ "$architecture" = "$here" ]; then
        from=code
    else
        from=release
    fi
fi
if [ "$from" = code ] && [ "$architecture" != "$here" ]; then
    fail "Albatross for $architecture cannot be built from the code on $here. Leave out \"code\" to take the latest version under Releases."
fi

mkdir -p "$out"

# live-build, grub-mkfont for the letters of the boot menu, and for another
# architecture what runs its programs.
tools="live-build grub-common"
if [ "$architecture" != "$here" ]; then
    tools="$tools qemu-user-binfmt"
fi
sudo apt-get install -y $tools
if [ "$architecture" != "$here" ]; then
    case $architecture in
    amd64) emulated=x86_64 ;;
    arm64) emulated=aarch64 ;;
    esac
    # F: the kernel holds on to the emulator, so it also works inside the ISO's
    # system as it is being built, where the emulator is not.
    rules=/proc/sys/fs/binfmt_misc/qemu-$emulated
    grep -qx enabled "$rules" 2> /dev/null ||
        fail "Programs for $architecture cannot be run here: $rules is missing."
    grep -q '^flags:.*F' "$rules" ||
        fail "The emulator for $architecture is not set up to work inside the ISO's system (no F in $rules)."
fi

# Room. The system being built takes about 2 GB, its packed copy and the ISO under
# 1 GB each, and the downloaded packages under 1 GB. If there is not enough, what
# is not needed is cleared, step by step, the least costly first, until there is.
needed=6
case $architecture in
amd64) other=arm64 ;;
arm64) other=amd64 ;;
esac
free_gb() {
    df -Pk "$out" | awk 'NR == 2 { print int($4 / 1048576) }'
}
enough() {
    [ "$(free_gb)" -ge "$needed" ]
}
# A folder live-build has worked in is cleared with lb clean, which first lets go
# of what it mounted from this system (/proc, /dev) if a build was stopped. Only
# then may anything in it be removed, or this system's own files would go too.
clear_work() {
    [ -d "$1" ] || return 0
    (cd "$1" && sudo lb clean > /dev/null 2>&1) || true
    if findmnt -rno TARGET | grep -q "^$1/"; then
        fail "Something is still mounted in $1. Restart the machine and run this again."
    fi
}
if ! enough; then
    echo "Only $(free_gb) GB is free, and this needs about $needed GB. Clearing what is not needed."
    # Debian's downloaded packages, the log beyond 50 MB, what is left of builds
    # that were stopped (the downloaded packages are kept), and the ISO of this
    # kind that the new one replaces.
    sudo apt-get clean
    sudo journalctl --vacuum-size=50M > /dev/null 2>&1 || true
    clear_work "$out/work-$architecture"
    clear_work "$out/work-$other"
    rm -rf "$out/package-$other"
    for iso in "$out"/albatross-*-"$architecture".iso; do
        [ -e "$iso" ] || continue
        echo "Removing $(basename "$iso"), which the new one replaces."
        rm -f "$iso"
    done
fi
if ! enough && [ -d "$out/work-$other" ]; then
    # The packages downloaded for the other kind: they are fetched again when it
    # is built next.
    echo "Removing the packages downloaded for $other."
    clear_work "$out/work-$other"
    sudo rm -rf "$out/work-$other"
fi
if ! enough && [ "$from" != code ] && [ -d "$root/build" ]; then
    # Albatross as built from the code here, which this ISO does not use. It is
    # built again by distro/vm/install.sh or the next arm64 ISO.
    echo "Removing $root/build, which this ISO does not use."
    rm -rf "$root/build"
fi
if ! enough; then
    left=$(ls "$out"/*.iso 2> /dev/null | xargs -n 1 basename 2> /dev/null | tr '\n' ' ' | sed 's/ $//')
    fail "Only $(free_gb) GB is free after clearing, and this needs about $needed GB.${left:+ Fetch these to the Mac and remove them: $left.} Else make the machine's disk larger in UTM. What takes room: sh distro/vm/space.sh"
fi

# The package of Albatross that goes into the ISO.
package_folder=$out/package-$architecture
rm -rf "$package_folder"
mkdir -p "$package_folder"
case $from in
code)
    "$root/distro/vm/setup.sh" -DBUILD_TESTING=OFF -DCMAKE_INSTALL_PREFIX=/usr
    rm -f "$root"/build/albatross_*.deb "$root"/build/install_manifest*.txt
    (cd "$root/build" && cpack)
    cp "$root"/build/albatross_*_"$architecture".deb "$package_folder/"
    ;;
release)
    # As an update is checked (distro/package/update): the file about the latest
    # version must be signed with one of the keys in the code, and the package
    # must have the checksum that the file names.
    curl --silent --show-error --fail --location --proto =https --proto-redir =https \
        --output "$package_folder/latest" "$manifest_address/latest"
    curl --silent --show-error --fail --location --proto =https --proto-redir =https \
        --output "$package_folder/latest.sig" "$manifest_address/latest.sig"
    ssh-keygen -Y verify -f "$root/distro/package/release-signers" -I albatross \
        -n albatross-release -s "$package_folder/latest.sig" < "$package_folder/latest" > /dev/null ||
        fail "The signature of the latest version does not match."
    version=$(sed -n 's/^version //p' "$package_folder/latest" | head -n 1)
    file=albatross_${version}_$architecture.deb
    checksum=$(awk -v file="$file" '$1 == "file" && $3 == file { print $2 }' "$package_folder/latest")
    [ -n "$checksum" ] || fail "Version $version has no package for $architecture."
    echo "Fetching $file"
    curl --silent --show-error --fail --location --proto =https --proto-redir =https \
        --output "$package_folder/$file" "$packages_address/v$version/$file"
    [ "$(sha256sum "$package_folder/$file" | cut -d ' ' -f 1)" = "$checksum" ] ||
        fail "$file is not the one that was signed."
    rm "$package_folder/latest" "$package_folder/latest.sig"
    ;;
*)
    [ -f "$from" ] || fail "There is no file $from."
    cp "$from" "$package_folder/"
    ;;
esac
package=$(ls "$package_folder"/*.deb)
[ "$(dpkg-deb --field "$package" Architecture)" = "$architecture" ] ||
    fail "$(basename "$package") is not for $architecture."
version=$(dpkg-deb --field "$package" Version)

# live-build works as root. What was built last time is cleared, but not the
# downloaded packages (cache).
mkdir -p "$work"
cd "$work"
if [ -d config ]; then
    sudo lb clean
    sudo rm -rf config
fi
# Without what Debian only recommends, as Albatross is installed (decisions.md).
# Firmware only as listed in config/package-lists, not all there is. Without
# Debian's lists of source code (deb-src), which only building packages oneself
# needs: every apt-get update would fetch them too, about 15 MB. The kernel writes
# each firmware file it loads to the log, so that the installer knows which the
# computer uses (distro/package/firmware); only seen with journalctl, not on the
# screen.
sudo lb config \
    --distribution trixie \
    --architecture "$architecture" \
    --archive-areas "main non-free-firmware" \
    --mirror-bootstrap http://deb.debian.org/debian \
    --mirror-binary http://deb.debian.org/debian \
    --apt-recommends false \
    --apt-source-archives false \
    --firmware-chroot false \
    --firmware-binary false \
    --debian-installer none \
    --binary-images iso-hybrid \
    --memtest none \
    --iso-application Albatross \
    --iso-publisher Albatross \
    --iso-volume "Albatross $version" \
    --chroot-squashfs-compression-type zstd \
    --bootappend-live "boot=live components quiet loglevel=3 systemd.show_status=false firmware_class.dyndbg=+p"
# Albatross's own: package lists, files and hooks. Then the package itself. None
# may take the place of one that live-build wrote, such as its list with
# live-boot, without which the ISO does not start.
for file in $(cd "$root/distro/config" && find . -type f ! -name .DS_Store); do
    [ ! -e "config/$file" ] || fail "distro/config/$file has the same name as one of live-build's. Name it otherwise."
done
sudo cp -R "$root/distro/config/." config/
sudo find config -name .DS_Store -delete
# The boot menu (distro/config/bootloaders) in the letters of Albatross. GRUB
# only reads its own kind of font file, made here from Poppins.
for size in 16 20; do
    sudo grub-mkfont --size=$size --output=config/bootloaders/grub-pc/live-theme/poppins-$size.pf2 \
        "$root/shell/fonts/Poppins-Regular.ttf"
done
sudo mkdir -p config/packages.chroot
sudo cp "$package" config/packages.chroot/

echo "Building the ISO. What happens is also written to $work/build.log"
sudo sh -c 'lb build 2>&1 | tee build.log'
built=$(ls "$work"/*.iso 2> /dev/null | head -n 1)
[ -n "$built" ] || fail "No ISO was made. See the end of $work/build.log"
iso=$out/albatross-$version-$architecture.iso
sudo mv "$built" "$iso"
sudo chown "$(id -un):" "$iso"

echo
echo "Made: $iso ($(du -m "$iso" | cut -f 1) MB)"
echo "Fetch it to the Mac from there: scp $(id -un)@$(hostname -I 2> /dev/null | cut -d ' ' -f 1):albatross-iso/$(basename "$iso") ~/Downloads/"
