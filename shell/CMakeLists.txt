cmake_minimum_required(VERSION 3.21)
project(albatross LANGUAGES CXX)

# Built to run fast unless something else is asked for. Without a type the
# compiler does not optimise at all, which an old computer notices.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "How the program is built" FORCE)
endif()

# Set by the build of a marked version, from its name (v0.2 gives 0.2).
set(ALBATROSS_VERSION "0.0.0~dev" CACHE STRING "The version of Albatross")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Plain C++: GCC's own additions define words such as "unix" as numbers, which
# the Mac's compiler does not, so that code builds here and not on Linux.
set(CMAKE_CXX_EXTENSIONS OFF)

# 6.8 is the Qt version in Debian stable.
# Network is for mail and cloud drives. Qt Qml uses it too. DBus is for the
# window that opens and saves files for programs from Flathub (the portal).
find_package(Qt6 6.8 REQUIRED COMPONENTS DBus Gui Network Qml Quick)
qt_standard_project_setup(REQUIRES 6.8)
# For the zip files that DOCX and XLSX are. Qt uses zlib too.
find_package(ZLIB REQUIRED)

file(GLOB_RECURSE images CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} images/*.svg images/*.png images/*.jpg images/*.gif)

set_source_files_properties(Theme.qml Prefs.qml Deck.qml Cloud.qml WhatsApp.qml Switching.qml SigningIn.qml Pixels.qml
                            Jobs.qml Notices.qml Mails.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# Poppins, the typeface of the interface, under the licence in fonts/OFL.txt, and
# the word "new" in other scripts, cut from Noto, under fonts/OFL-Noto.txt.
set(fonts fonts/Poppins-Regular.ttf fonts/Poppins-Medium.ttf fonts/Poppins-Bold.ttf
          fonts/AlbatrossNew-LGC.ttf fonts/AlbatrossNew-CJK.ttf fonts/AlbatrossNew-Arabic.ttf
          fonts/AlbatrossNew-Hebrew.ttf fonts/AlbatrossNew-Bengali.ttf fonts/AlbatrossNew-Telugu.ttf)

# For the terminal. Without it Albatross is built without a terminal.
find_path(VTERM_INCLUDE vterm.h HINTS /opt/homebrew/include)
find_library(VTERM_LIBRARY vterm HINTS /opt/homebrew/lib)

# For spell check in Inks (src/spelling.cpp): libhunspell-dev in Debian, hunspell
# from Homebrew on the Mac. Without it Albatross is built without spell check.
# Its own folder only, so that the rest of /opt/homebrew/include (another Qt) is not seen.
find_path(HUNSPELL_INCLUDE hunspell.hxx PATH_SUFFIXES hunspell HINTS /opt/homebrew/include)
find_library(HUNSPELL_LIBRARY NAMES hunspell-1.7 hunspell HINTS /opt/homebrew/lib)

# The interface is a library so that the tests can load the same code.
qt_add_library(albatross_ui STATIC)
# Albatross's own apps at the companies behind mail and cloud drives. GitHub refuses
# Google's "secret" in the code, so the developer has a file of their own, which git
# does not take, and that one is used where it is there.
set(registered_apps registered-apps.json)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/registered-apps.local.json)
    set(registered_apps registered-apps.local.json)
    set_source_files_properties(${registered_apps} PROPERTIES QT_RESOURCE_ALIAS registered-apps.json)
endif()
qt_add_qml_module(albatross_ui
    URI Albatross
    VERSION 1.0
    # Not directly in the build folder: on macOS "Albatross" would collide
    # with the program "albatross".
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml/Albatross
    QML_FILES
        Main.qml
        Theme.qml
        Login.qml
        ProfileSettings.qml
        ProfileList.qml
        SettingsBlock.qml
        SecurityControl.qml
        FirewallPicture.qml
        ComputerPicture.qml
        Globe.qml
        FirewallSheet.qml
        FirewallPasswordSheet.qml
        PasswordHeading.qml
        AutomaticUpdates.qml
        DeviceBoxes.qml
        DeviceSheet.qml
        Ring.qml
        NewWords.qml
        SearchBox.qml
        SearchPanel.qml
        SpellingPanel.qml
        SpellLines.qml
        topics.js
        keyboards.js
        languages.js
        dates.js
        roles.js
        ports.js
        collectors.js
        AddProfileSheet.qml
        ProfileSheet.qml
        ArcText.qml
        CornerButtons.qml
        Glass.qml
        Shadow.qml
        CornerCaps.qml
        ArrowButton.qml
        RecentDocuments.qml
        Browser.qml
        FileManager.qml
        ScrollHandle.qml
        folderwords.js
        Pane.qml
        FilePreview.qml
        BarButton.qml
        CreateButton.qml
        HomeButton.qml
        SwitchButton.qml
        HelpButton.qml
        DropMenu.qml
        AccountsSheet.qml
        AccessibilityChoices.qml
        SignatureSheet.qml
        AlbatrossGuide.qml
        Tour.qml
        Welcome.qml
        AboutSheet.qml
        ReadingArea.qml
        ShortcutsSheet.qml
        GuideSheet.qml
        GuideShow.qml
        GettingStarted.qml
        WhatsNew.qml
        FirstSteps.qml
        shortcuts.js
        guide.js
        news.js
        Switching.qml
        SigningIn.qml
        Pixels.qml
        Appearing.qml
        Switcher.qml
        PowerMenu.qml
        LockScreen.qml
        LockWindow.qml
        WindowStrip.qml
        BackdropWindow.qml
        ScreenNameWindow.qml
        ScreenArrangement.qml
        DisplaySettings.qml
        Software.qml
        IconChooser.qml
        Avatar.qml
        AvatarSheet.qml
        PasswordMeter.qml
        PasswordSheet.qml
        StoreSheet.qml
        RegisterSheet.qml
        StoreBoxes.qml
        TimeZoneSheet.qml
        TimeSetSheet.qml
        FirefoxSheet.qml
        Jobs.qml
        ProgressCircle.qml
        Notices.qml
        NoticeCard.qml
        NoticeWindow.qml
        KeyboardWindow.qml
        MailWatch.qml
        Mails.qml
        MailSignIn.qml
        AddMailSheet.qml
        MailAccountSheet.qml
        FailedSheet.qml
        BusySheet.qml
        ScreenKeyboard.qml
        ChoiceHandles.qml
        CodeSheet.qml
        DeckLever.qml
        SortHeader.qml
        TaskSheet.qml
        GroupSheet.qml
        RenameSheet.qml
        SpellLanguageSheet.qml
        PortalDialog.qml
        Editor.qml
        InkTable.qml
        InkPicture.qml
        ToolButton.qml
        Tip.qml
        ColorChoice.qml
        Choice.qml
        AlignChoice.qml
        Sheet.qml
        ImagePicker.qml
        Prefs.qml
        SettingsView.qml
        AppWindow.qml
        Toggle.qml
        OnOff.qml
        OnOffSwitch.qml
        TouchKeyboardToggle.qml
        Options.qml
        Squid.qml
        ServiceBanner.qml
        ChatSheet.qml
        ServiceTabs.qml
        Emails.qml
        Deck.qml
        DeckSheet.qml
        OnDeck.qml
        Field.qml
        SignIn.qml
        Cloud.qml
        CloudView.qml
        MailClient.qml
        AttachSheet.qml
        WhatsApp.qml
        ChatClient.qml
        MediaViewer.qml
        VideoClip.qml
        EmojiSheet.qml
        mail.js
        WebPage.qml
        AppBar.qml
        ServiceIcon.qml
        DocumentBar.qml
        TerminalView.qml
        UpdateSettings.qml
        UpdateSheet.qml
        CheckBox.qml
        LinkButton.qml
        PictureChoice.qml
        RoleChoice.qml
        DiskSheet.qml
        WifiView.qml
        WifiPicture.qml
        BluetoothSheet.qml
        GamepadPicture.qml
        DebianSheet.qml
        InstalledApps.qml
        VolumeBar.qml
        VolumeTrack.qml
        VolumeControl.qml
        Breadcrumb.qml
        Cells.qml
        FunctionWindow.qml
        functions.js
        paths.js
        drives.js
        chats.js
        apps.js
        address.js
        welcome.js
        assistants.js
        AssistantBoxes.qml
        AssistantSheet.qml
        AskSheet.qml
        AskPanel.qml
    SOURCES
        src/roundicons.h
        src/roundicons.cpp
        src/foldermodel.h
        src/foldermodel.cpp
        src/finder.h
        src/finder.cpp
        src/suggestions.h
        src/suggestions.cpp
        src/frost.h
        src/frost.cpp
        src/roundpicture.h
        src/roundpicture.cpp
        src/document.h
        src/document.cpp
        src/marks.h
        src/marks.cpp
        src/spelling.h
        src/spelling.cpp
        src/spreadsheet.h
        src/spreadsheet.cpp
        src/zip.h
        src/zip.cpp
        src/office.h
        src/office.cpp
        src/docx.h
        src/headings.h
        src/docx.cpp
        src/xlsx.h
        src/xlsx.cpp
        src/accounts.h
        src/accounts.cpp
        src/clouddrive.h
        src/clouddrive.cpp
        src/mime.h
        src/mime.cpp
        src/mailbox.h
        src/mailbox.cpp
        src/courier.h
        src/courier.cpp
        src/keyring.h
        src/keyring.cpp
        src/profiles.h
        src/profiles.cpp
        src/wallpaper.h
        src/wallpaper.cpp
        src/power.h
        src/power.cpp
        src/greetd.h
        src/greetd.cpp
        src/terminal.h
        src/terminal.cpp
        src/updater.h
        src/updater.cpp
        src/screensleep.h
        src/screensleep.cpp
        src/screens.h
        src/screens.cpp
        src/firewall.h
        src/firewall.cpp
        src/ended.h
        src/ended.cpp
        src/status.h
        src/status.cpp
        src/wifi.h
        src/wifi.cpp
        src/bluetooth.h
        src/bluetooth.cpp
        src/gamepad.h
        src/gamepad.cpp
        src/sound.h
        src/sound.cpp
        src/switchkey.h
        src/switchkey.cpp
        src/otherwindows.h
        src/otherwindows.cpp
        src/flathub.h
        src/flathub.cpp
        src/android.h
        src/android.cpp
        src/assistants.h
        src/assistants.cpp
        src/filechooser.h
        src/filechooser.cpp
        src/showinfolder.h
        src/showinfolder.cpp
        src/packages.h
        src/packages.cpp
        src/storage.h
        src/storage.cpp
        src/machine.h
        src/machine.cpp
        src/created.h
        src/created.cpp
        src/fonts.h
        src/fonts.cpp
        src/scrolling.h
        src/scrolling.cpp
        src/escapekey.h
        src/escapekey.cpp
        src/firefoxlook.h
        src/firefoxlook.cpp
        src/cloudgames.h
        src/cloudgames.cpp
        src/keyboard.h
        src/keyboard.cpp
        src/timezones.h
        src/timezones.cpp
        src/typing.h
        src/typing.cpp
    # intro.mp4 is the film that opens the login screen, see Login.qml.
    # firefox/userChrome.css: larger buttons in Firefox, see src/firefoxlook.h.
    RESOURCES ${images} ${fonts} ${registered_apps} images/intro.mp4 firefox/userChrome.css
)
target_include_directories(albatross_ui PUBLIC src)
target_link_libraries(albatross_ui PUBLIC Qt6::DBus Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick
                      PRIVATE ZLIB::ZLIB)
if(VTERM_INCLUDE AND VTERM_LIBRARY)
    target_include_directories(albatross_ui PRIVATE ${VTERM_INCLUDE})
    target_link_libraries(albatross_ui PRIVATE ${VTERM_LIBRARY})
    target_compile_definitions(albatross_ui PRIVATE ALBATROSS_VTERM)
    # For forkpty.
    if(NOT APPLE)
        target_link_libraries(albatross_ui PRIVATE util)
    endif()
else()
    message(STATUS "libvterm not found: building without the terminal")
endif()
if(HUNSPELL_INCLUDE AND HUNSPELL_LIBRARY)
    target_include_directories(albatross_ui PRIVATE ${HUNSPELL_INCLUDE})
    target_link_libraries(albatross_ui PRIVATE ${HUNSPELL_LIBRARY})
    target_compile_definitions(albatross_ui PRIVATE ALBATROSS_HUNSPELL)
else()
    message(STATUS "Hunspell not found: building without spell check")
endif()

# Game controllers (src/gamepad.cpp), through SDL, which knows their buttons. Needed
# on Linux; elsewhere, as on the Mac, used if it is there, and the tests press
# the buttons themselves.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(SDL3 REQUIRED CONFIG)
else()
    find_package(SDL3 QUIET CONFIG)
endif()
if(SDL3_FOUND)
    target_link_libraries(albatross_ui PRIVATE SDL3::SDL3)
    target_compile_definitions(albatross_ui PRIVATE ALBATROSS_SDL)
else()
    message(STATUS "SDL3 not found: building without game controllers")
endif()

# The strip over other programs' windows, on Linux: the layer shell puts it
# there, and a Wayland protocol tells which windows there are. Two more make
# the keyboard on the screen the input method of other programs, one keeps
# what is copied, and one sets up the screens.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    enable_language(C)
    find_package(LayerShellQt REQUIRED)
    find_library(WAYLAND_CLIENT_LIBRARY wayland-client REQUIRED)
    find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)
    foreach(protocol wlr-foreign-toplevel-management-unstable-v1 input-method-unstable-v2
                     virtual-keyboard-unstable-v1 wlr-data-control-unstable-v1
                     wlr-output-management-unstable-v1)
        set(protocol_xml ${CMAKE_CURRENT_SOURCE_DIR}/protocols/${protocol}.xml)
        set(protocol_header ${CMAKE_CURRENT_BINARY_DIR}/${protocol}-client-protocol.h)
        set(protocol_code ${CMAKE_CURRENT_BINARY_DIR}/${protocol}-protocol.c)
        add_custom_command(
            OUTPUT ${protocol_header} ${protocol_code}
            COMMAND ${WAYLAND_SCANNER} client-header ${protocol_xml} ${protocol_header}
            COMMAND ${WAYLAND_SCANNER} private-code ${protocol_xml} ${protocol_code}
            DEPENDS ${protocol_xml}
            VERBATIM)
        target_sources(albatross_ui PRIVATE ${protocol_header} ${protocol_code})
    endforeach()
    target_sources(albatross_ui PRIVATE src/waylandwindows.cpp src/waylandtyping.cpp
                                        src/waylandclipboard.cpp src/waylandscreens.cpp)
    target_include_directories(albatross_ui PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
    target_link_libraries(albatross_ui PRIVATE LayerShellQt::Interface ${WAYLAND_CLIENT_LIBRARY})
    target_compile_definitions(albatross_ui PRIVATE ALBATROSS_WAYLAND)
endif()

qt_add_executable(albatross src/main.cpp)
target_link_libraries(albatross PRIVATE albatross_ui albatross_uiplugin Qt6::Gui Qt6::Qml)
target_compile_definitions(albatross PRIVATE ALBATROSS_VERSION="${ALBATROSS_VERSION}")

# WhatsApp is spoken by a helper program written in Go, in courier/. Without Go,
# or with one too old for its library, Albatross is built without it and shows
# WhatsApp's web page. The first build downloads the libraries it names.
# /usr/lib/go-1.26 is where Debian's package from trixie-backports puts it.
find_program(GO_EXECUTABLE go HINTS /opt/homebrew/bin /usr/local/go/bin /usr/lib/go-1.26/bin)
set(go_version "")
if(GO_EXECUTABLE)
    execute_process(COMMAND ${GO_EXECUTABLE} env GOVERSION
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE go_version OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    string(REGEX REPLACE "^go" "" go_version "${go_version}")
endif()
if(go_version VERSION_GREATER_EQUAL 1.26)
    set(go_env CGO_ENABLED=0)
    if(CMAKE_OSX_ARCHITECTURES STREQUAL "arm64")
        list(APPEND go_env GOARCH=arm64)
    endif()
    file(GLOB courier_sources CONFIGURE_DEPENDS courier/*.go courier/go.mod courier/go.sum)
    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/albatross-courier
        COMMAND ${CMAKE_COMMAND} -E env ${go_env} ${GO_EXECUTABLE} build -trimpath
                "-ldflags=-s -w" -o ${CMAKE_CURRENT_BINARY_DIR}/albatross-courier .
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/courier
        DEPENDS ${courier_sources}
        COMMENT "Building the WhatsApp helper"
        VERBATIM)
    add_custom_target(albatross_courier ALL
        DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/albatross-courier)
else()
    message(STATUS "Go 1.26 or newer not found: building without the WhatsApp helper")
endif()

# Installs apps from Flathub and says how far it has come, which the flatpak
# program does not. Without Flatpak's library, which is only for Linux, the
# program is used and that is not shown.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(PkgConfig)
    if(PkgConfig_FOUND)
        pkg_check_modules(FLATPAK IMPORTED_TARGET flatpak)
    endif()
    if(FLATPAK_FOUND)
        enable_language(C)
        add_executable(albatross-flatpak system/flatpak-install.c)
        set_target_properties(albatross-flatpak PROPERTIES AUTOMOC OFF)
        target_link_libraries(albatross-flatpak PRIVATE PkgConfig::FLATPAK)
    else()
        message(STATUS "libflatpak not found: installing from Flathub shows no percent")
    endif()
endif()

# Installed on Linux (cmake --install), Albatross lies in /usr/libexec/albatross,
# with the program that handles the system's users beside it.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(albatross-profiles system/profiles.cpp)
    # forkpty, for fscrypt, which asks for passwords on a terminal only.
    target_link_libraries(albatross-profiles PRIVATE crypt util)
    set_target_properties(albatross-profiles PROPERTIES OUTPUT_NAME profiles)
    # Tells Albatross of Esc while another program is in front.
    enable_language(C)
    add_executable(albatross-keys system/keys.c)
    set_target_properties(albatross-keys PROPERTIES AUTOMOC OFF)
    # Gives an Xbox controller over Bluetooth the usual layout of a controller.
    add_executable(albatross-pad system/pad.c)
    set_target_properties(albatross-pad PROPERTIES AUTOMOC OFF)
    # Those that run as administrator or read every keyboard get the protections
    # Debian builds its own packages with (dpkg-buildflags), which cpack does not
    # add: checked buffers, a guard on the stack, and the program's tables made
    # read-only once it has started.
    foreach(guarded albatross-profiles albatross-keys albatross-pad)
        target_compile_options(${guarded} PRIVATE -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3
                               -fstack-protector-strong -fstack-clash-protection)
        target_link_options(${guarded} PRIVATE -Wl,-z,relro -Wl,-z,now)
    endforeach()
    install(TARGETS albatross albatross-profiles albatross-keys albatross-pad
            RUNTIME DESTINATION libexec/albatross)
    if(TARGET albatross-flatpak)
        install(TARGETS albatross-flatpak RUNTIME DESTINATION libexec/albatross)
    endif()
    if(TARGET albatross_courier)
        install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/albatross-courier
                DESTINATION libexec/albatross)
    endif()
    include(${CMAKE_CURRENT_SOURCE_DIR}/../distro/package/package.cmake)
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(tst_shell tests/tst_shell.cpp)
    target_link_libraries(tst_shell PRIVATE albatross_ui albatross_uiplugin Qt6::Quick Qt6::Test)
    # Where the update script lies.
    target_compile_definitions(tst_shell PRIVATE ALBATROSS_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}/..")
    # In four parts that run at the same time with ctest -j4, each with a home of
    # its own (tst_shell.cpp, partStarts).
    foreach(part 1 2 3 4)
        add_test(NAME shell-${part} COMMAND tst_shell)
        set_tests_properties(shell-${part} PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;ALBATROSS_TEST_PART=${part}/4")
    endforeach()
    if(TARGET albatross_courier)
        add_dependencies(tst_shell albatross_courier)
        add_test(NAME courier
            COMMAND ${CMAKE_COMMAND} -E env ${go_env} ${GO_EXECUTABLE} test ./...
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/courier)
    endif()
endif()
