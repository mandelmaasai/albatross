cmake_minimum_required(VERSION 3.21)
project(albatross LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 6.8 is the Qt version in Debian stable.
find_package(Qt6 6.8 REQUIRED COMPONENTS Gui Qml Quick)
qt_standard_project_setup(REQUIRES 6.8)

file(GLOB_RECURSE images CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} images/*.svg images/*.png images/*.jpg)

set_source_files_properties(Prefs.qml Deck.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# The interface is a library so that the tests can load the same code.
qt_add_library(albatross_ui STATIC)
qt_add_qml_module(albatross_ui
    URI Albatross
    VERSION 1.0
    # Not directly in the build folder: on macOS "Albatross" would collide
    # with the program "albatross".
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml/Albatross
    QML_FILES
        Main.qml
        Ring.qml
        RecentDocuments.qml
        Browser.qml
        FileManager.qml
        BarButton.qml
        HomeButton.qml
        Editor.qml
        ToolButton.qml
        Choice.qml
        Sheet.qml
        ImagePicker.qml
        Prefs.qml
        SettingsView.qml
        Toggle.qml
        Options.qml
        Squid.qml
        ServiceTabs.qml
        Robin.qml
        Deck.qml
        DeckSheet.qml
        OnDeck.qml
        mail.js
        WebPage.qml
        AppBar.qml
        ServiceIcon.qml
        DocumentBar.qml
        Breadcrumb.qml
        Cells.qml
        FunctionWindow.qml
        functions.js
        paths.js
        drives.js
        chats.js
        apps.js
        address.js
    SOURCES
        src/foldermodel.h
        src/foldermodel.cpp
        src/frost.h
        src/frost.cpp
        src/document.h
        src/document.cpp
        src/spreadsheet.h
        src/spreadsheet.cpp
    RESOURCES ${images}
)
target_include_directories(albatross_ui PUBLIC src)
target_link_libraries(albatross_ui PUBLIC Qt6::Gui Qt6::Qml Qt6::Quick)

qt_add_executable(albatross src/main.cpp)
target_link_libraries(albatross PRIVATE albatross_uiplugin Qt6::Gui Qt6::Qml)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(tst_shell tests/tst_shell.cpp)
    target_link_libraries(tst_shell PRIVATE albatross_uiplugin Qt6::Quick Qt6::Test)
    add_test(NAME shell COMMAND tst_shell)
    set_tests_properties(shell PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()
