# What goes into the package besides the programs, and what it needs: included by
# shell/CMakeLists.txt on Linux. "cpack" in the build folder then makes
# albatross_<version>_<architecture>.deb.

set(files ${CMAKE_CURRENT_LIST_DIR})

install(PROGRAMS ${files}/greeter ${files}/session ${files}/update
        ${files}/packages ${files}/volume ${files}/switch ${files}/memory ${files}/firewall
        ${files}/ended ${files}/firmware ${files}/android ${files}/assistants
        DESTINATION libexec/albatross)
install(FILES ${files}/environment.sh DESTINATION libexec/albatross)
install(FILES ${files}/greetd-service.conf
        DESTINATION lib/systemd/system/greetd.service.d RENAME albatross.conf)
# An encrypted profile is locked for good when the last of its programs has ended.
install(FILES ${files}/lock.conf
        DESTINATION lib/systemd/system/user-runtime-dir@.service.d RENAME albatross.conf)
# Esc over other programs (shell/system/keys.c).
install(FILES ${files}/albatross-keys.socket ${files}/albatross-keys.service
        DESTINATION lib/systemd/system)
install(FILES ${files}/../config/includes.chroot/etc/firefox/policies/policies.json
        DESTINATION share/albatross RENAME firefox-policies.json)
install(FILES ${files}/release-signers DESTINATION share/albatross)
# The keys of the apt sources of Claude and ChatGPT, which an owner can install
# (assistants): the same as the makers' own packages bring.
install(FILES ${files}/keys/claude-desktop.asc ${files}/keys/chatgpt.gpg
        DESTINATION share/albatross/keys)
# Web links open in Firefox, whatever app says it can open them too.
install(FILES ${files}/mimeapps.list DESTINATION /etc/xdg)
# The licence of the typeface built into the program, which has to go with it.
install(FILES ${files}/../../shell/fonts/OFL.txt
        DESTINATION share/albatross RENAME poppins-OFL.txt)
install(FILES ${files}/../../shell/fonts/OFL-Noto.txt
        DESTINATION share/albatross RENAME noto-OFL.txt)
# apt and dpkg take less of the disk. The ISO has the same files from the start.
set(includes ${files}/../config/includes.chroot_before_packages/etc)
install(FILES ${includes}/apt/apt.conf.d/90albatross DESTINATION /etc/apt/apt.conf.d)
install(FILES ${includes}/dpkg/dpkg.cfg.d/albatross DESTINATION /etc/dpkg/dpkg.cfg.d)
# Pictures for the Debian store, in one size. Only with the package, which needs
# appstream, where the sizes are defined.
install(FILES ${files}/appstream-icons.conf DESTINATION /etc/apt/apt.conf.d
        RENAME 91albatross-icons)
# Debian's own packages always come from Debian, not from another apt source.
install(FILES ${files}/debian-first.pref DESTINATION /etc/apt/preferences.d RENAME albatross.pref)
# What comes in from the network unasked is refused.
install(FILES ${files}/firewall.nft DESTINATION share/albatross)
install(FILES ${files}/albatross-firewall.service DESTINATION lib/systemd/system)
# NetworkManager tells the firewall which network each device is on, for the
# networks an owner trusts.
install(PROGRAMS ${files}/network-dispatcher DESTINATION lib/NetworkManager/dispatcher.d
        RENAME 50-albatross-firewall)
# The updates that are installed by themselves, once a day.
install(FILES ${files}/albatross-automatic.service ${files}/albatross-automatic.timer
        DESTINATION lib/systemd/system)
# A log that stays small.
install(FILES ${files}/journal.conf DESTINATION lib/systemd/journald.conf.d RENAME albatross.conf)
# Swap in compressed memory, and a program ended before the memory runs out
# (decisions.md, 2026-12-25).
install(FILES ${files}/zram.conf DESTINATION lib/systemd/zram-generator.conf.d RENAME albatross.conf)
install(FILES ${files}/swap.conf DESTINATION lib/sysctl.d RENAME 90-albatross-swap.conf)
install(FILES ${files}/earlyoom.conf DESTINATION lib/systemd/system/earlyoom.service.d RENAME albatross.conf)
# The serial number under About in Settings, which else only root can read.
install(FILES ${files}/network.rules DESTINATION share/polkit-1/rules.d RENAME 50-albatross.rules)
# The usual layout for an Xbox controller over Bluetooth (shell/system/pad.c).
install(FILES ${files}/albatross-pad@.service DESTINATION lib/systemd/system)
install(FILES ${files}/pad.rules DESTINATION lib/udev/rules.d RENAME 65-albatross-pad.rules)
# Bluetooth under Settings for every profile, through bluetoothctl.
install(FILES ${files}/bluetooth.conf DESTINATION share/dbus-1/system.d RENAME albatross-bluetooth.conf)
# Open and Save for programs from Flathub is answered by Albatross, not by GTK.
install(FILES ${files}/portal/albatross.portal DESTINATION share/xdg-desktop-portal/portals)
install(FILES ${files}/portal/albatross-portals.conf DESTINATION share/xdg-desktop-portal)
install(FILES ${files}/rc.xml DESTINATION /etc/albatross/labwc)
install(FILES ${files}/greetd.toml DESTINATION /etc/albatross)
install(FILES ${files}/grub.cfg DESTINATION /etc/default/grub.d RENAME albatross.cfg)
# sudo refuses a file that others can write to, and this is what it wants.
install(FILES ${files}/sudoers DESTINATION /etc/sudoers.d RENAME albatross
        PERMISSIONS OWNER_READ GROUP_READ)

set(CPACK_GENERATOR DEB)
set(CPACK_PACKAGE_NAME albatross)
set(CPACK_PACKAGE_VERSION ${ALBATROSS_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Albatross, a light interface for Debian")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Albatross")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
# The rules above name both /usr and /etc.
set(CPACK_SET_DESTDIR ON)
set(CPACK_INSTALL_PREFIX /usr)
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_STRIP_FILES TRUE)
# The libraries the programs are linked to are found by themselves. Named here
# is what they use otherwise.
if(NOT DEFINED CPACK_DEBIAN_PACKAGE_SHLIBDEPS)
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
endif()
set(needs
    # The QML modules the interface imports.
    qml6-module-qtcore qml6-module-qtqml qml6-module-qtqml-workerscript
    qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-shapes
    qml6-module-qt-labs-folderlistmodel qml6-module-qtmultimedia
    qt6-svg-plugins qt6-wayland
    fonts-dejavu-core fonts-liberation fonts-noto-color-emoji ca-certificates
    # The window manager, the login screen and the browser.
    labwc xwayland greetd firefox-esr xdg-utils
    # Ads are what takes most of the processor in Firefox on an old computer.
    # Debian's uBlock Origin, which Firefox turns on by itself.
    webext-ublock-origin-firefox
    # Albatross makes profiles and turns the computer off through these.
    passwd adduser sudo polkitd systemd dbus-user-session libpam-systemd
    # The code from the phone at sign-in.
    libpam-google-authenticator
    # Where apps keep the passwords they save, locked with the profile's password and
    # opened at sign-in (greetd's PAM asks for it already). Without it some apps, such
    # as Claude, cannot keep a sign-in, and others keep theirs unencrypted.
    gnome-keyring libpam-gnome-keyring
    # The firewall: only the program nft, nothing that keeps running.
    nftables
    # The screen goes dark when nobody uses the computer, and it is locked:
    # swayidle tells, wlopm turns the screen off and on.
    swayidle wlopm
    # New passwords are judged by Debian's rules for passwords (pwquality.conf):
    # pwscore, with its list of common words.
    libpwquality-tools cracklib-runtime
    # The wireless networks, sound and Bluetooth.
    network-manager wpasupplicant pipewire pipewire-pulse pipewire-alsa wireplumber
    bluez
    # Sound in Bluetooth speakers and headphones: PipeWire's part for Bluetooth,
    # which Debian only recommends.
    libspa-0.2-bluetooth
    # Apps from Flathub, and pictures for the apps from Debian (apt then fetches
    # AppStream's data with its lists).
    flatpak appstream xdg-desktop-portal xdg-desktop-portal-gtk
    # For updates: fetching them and checking their signature.
    curl openssh-client
    # Albatross is installed without what Debian only recommends, to be small.
    # These of the recommended are needed, and so are named here.
    # The strip over other programs' windows.
    layer-shell-qt
    # Sound on many computers, and without crackling on slow ones.
    alsa-ucm-conf alsa-topology-conf rtkit
    # The clock, which the code from the phone depends on, and the time zones to
    # choose among under Settings, Regional settings.
    "systemd-timesyncd | time-daemon" libnss-systemd tzdata
    # Spell check in Swedish and English for Inks (src/spelling.h); other
    # languages are downloaded under Settings, Regional settings.
    hunspell-sv hunspell-en-us
    # Encrypting the folder of a profile, locked with its password (Settings,
    # Profile). pam_fscrypt opens it at sign-in.
    fscrypt libpam-fscrypt
    # Ending what a profile left running, so that its folder can be locked.
    procps
    # More room in the memory, and no standstill when it is full.
    systemd-zram-generator earlyoom
    # The right Wi-Fi channels for the country, and Debian's usual protection.
    wireless-regdb apparmor
    # Video is decoded by the graphics card, which spares an old processor.
    va-driver-all
    # What downloaded programs expect to find.
    librsvg2-common desktop-file-utils p11-kit xdg-user-dirs libgtk-3-bin at-spi2-core
    libsasl2-modules libdecor-0-plugin-1-cairo gstreamer1.0-x
    # Tab in the terminal.
    bash-completion)
list(JOIN needs ", " CPACK_DEBIAN_PACKAGE_DEPENDS)
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${files}/postinst;${files}/postrm")
set(CPACK_DEBIAN_PACKAGE_CONTROL_STRICT_PERMISSION TRUE)
include(CPack)
