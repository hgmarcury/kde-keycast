# SPDX-FileCopyrightText: 2026 Marc G.
# SPDX-License-Identifier: GPL-3.0-or-later


cmake_minimum_required(VERSION 3.16)

project(kde-keycast
  VERSION 1.2.0
  LANGUAGES C CXX
)

# KDE KeyCast uses Qt 6 exclusively.
set(QT_MAJOR_VERSION 6)

find_package(ECM REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)

option(
    KDE_KEYCAST_REQUIRE_KWIN_EFFECT
    "Fail configuration if the native KWin cursor effect cannot be built"
    OFF
)

set(KDE_KEYCAST_KWIN_SCRIPT_INSTALL_DIR
    "${KDE_INSTALL_DATADIR}/kwin/scripts"
)

set(KDE_KEYCAST_KWIN_EFFECT_DIR
    "${KDE_INSTALL_FULL_PLUGINDIR}/kwin/effects/plugins"
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Widgets
    DBus
    Core
    LinguistTools
)

find_package(PkgConfig REQUIRED)

find_package(Threads REQUIRED)

find_path(LIBINPUT_INCLUDE_DIR
    NAMES libinput.h
    REQUIRED
)

find_path(LIBUDEV_INCLUDE_DIR
    NAMES libudev.h
    REQUIRED
)

find_path(LIBEVDEV_INCLUDE_DIR
    NAMES libevdev/libevdev.h
    PATH_SUFFIXES libevdev-1.0
    REQUIRED
)

find_library(LIBINPUT_LIBRARY
    NAMES input
    REQUIRED
)

find_library(LIBUDEV_LIBRARY
    NAMES udev
    REQUIRED
)

find_library(LIBEVDEV_LIBRARY
    NAMES evdev
    REQUIRED
)

pkg_check_modules(XKBCOMMON REQUIRED
    xkbcommon
)

pkg_check_modules(WAYLAND REQUIRED
    wayland-client
)

# Native KWin cursor effect
if(KDE_KEYCAST_REQUIRE_KWIN_EFFECT)
    find_package(KWin REQUIRED)
else()
    find_package(KWin QUIET)
endif()

if(KWin_FOUND)
    message(STATUS "KWin development files found: building cursor effect")
    add_subdirectory(kwin/effects/kde-keycast-cursor)
else()
    message(STATUS "KWin development files not found: skipping cursor effect")
endif()

add_executable(kde-keycast
    main.cpp
    resources.qrc

    src/core/VisualEntry.h
    src/core/Shortcuts.h

    src/input/InputEvent.h
    src/input/InputBackend.h
    src/input/KWinInputBackend.h
    src/input/KWinInputBackend.cpp
    src/input/ShowMeTheKeyBackend.h
    src/input/ShowMeTheKeyBackend.cpp
    src/input/InputReader.h
    src/input/InputReader.cpp

    src/settings/Settings.h
    src/settings/Settings.cpp

    src/xkb/XkbKeyboard.h
    src/xkb/XkbManager.h
    src/xkb/XkbManager.cpp

    src/mouse/MouseInput.h
    src/mouse/WaylandPointer.h
    src/mouse/WaylandPointer.cpp

    src/wayland/WaylandConnection.h
    src/wayland/WaylandConnection.cpp
    src/wayland/WaylandKeyboard.h
    src/wayland/WaylandKeyboard.cpp

    src/ui/ShortcutHelpDialog.h
    src/ui/ShortcutHelpDialog.cpp
    src/ui/AboutDialog.h
    src/ui/AboutDialog.cpp
    src/ui/ContextMenu.h
    src/ui/ContextMenu.cpp
    src/ui/StatusToast.cpp

    src/kwin/MouseEffect.h
    src/kwin/MouseEffect.cpp

    src/permissions/PermissionsDialog.h
    src/permissions/PermissionsDialog.cpp
)

add_executable(showmethekey-cli
    vendor/showmethekey-cli/main.c
)


target_include_directories(showmethekey-cli PRIVATE
    ${LIBINPUT_INCLUDE_DIR}
    ${LIBUDEV_INCLUDE_DIR}
    ${LIBEVDEV_INCLUDE_DIR}
)

target_link_libraries(showmethekey-cli PRIVATE
    ${LIBINPUT_LIBRARY}
    ${LIBUDEV_LIBRARY}
    ${LIBEVDEV_LIBRARY}
    Threads::Threads
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/metainfo/com.github.hgmarcury.kde-keycast.metainfo.xml.in
    ${CMAKE_CURRENT_BINARY_DIR}/com.github.hgmarcury.kde-keycast.metainfo.xml
    @ONLY
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/packaging/uninstall-kde-keycast.sh.in
    ${CMAKE_CURRENT_BINARY_DIR}/uninstall-kde-keycast
    @ONLY
)

set(KDE_KEYCAST_BACKEND_FULL_PATH
    "${KDE_INSTALL_FULL_LIBEXECDIR}/kde-keycast/showmethekey-cli"
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/polkit/com.github.hgmarcury.kde-keycast.policy
    ${CMAKE_CURRENT_BINARY_DIR}/com.github.hgmarcury.kde-keycast.policy
    @ONLY
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/packaging/configure-kde-keycast-permissions.sh.in
    ${CMAKE_CURRENT_BINARY_DIR}/configure-kde-keycast-permissions
    @ONLY
)

file(CHMOD
    ${CMAKE_CURRENT_BINARY_DIR}/configure-kde-keycast-permissions
    PERMISSIONS
        OWNER_READ OWNER_WRITE OWNER_EXECUTE
        GROUP_READ GROUP_WRITE GROUP_EXECUTE
        WORLD_READ WORLD_EXECUTE
)

install(
    PROGRAMS
        ${CMAKE_CURRENT_BINARY_DIR}/configure-kde-keycast-permissions
    DESTINATION
        ${KDE_INSTALL_BINDIR}
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/packaging/remove-kde-keycast-permissions.sh.in
    ${CMAKE_CURRENT_BINARY_DIR}/remove-kde-keycast-permissions
    @ONLY
)

file(CHMOD
    ${CMAKE_CURRENT_BINARY_DIR}/remove-kde-keycast-permissions
    PERMISSIONS
        OWNER_READ OWNER_WRITE OWNER_EXECUTE
        GROUP_READ GROUP_WRITE GROUP_EXECUTE
        WORLD_READ WORLD_EXECUTE
)

install(
    PROGRAMS
        ${CMAKE_CURRENT_BINARY_DIR}/remove-kde-keycast-permissions
    DESTINATION
        ${KDE_INSTALL_BINDIR}
)

target_compile_definitions(kde-keycast PRIVATE
    KDE_KEYCAST_LIBEXECDIR="${KDE_INSTALL_FULL_LIBEXECDIR}"
)

target_include_directories(kde-keycast PRIVATE
    ${XKBCOMMON_INCLUDE_DIRS}
    ${WAYLAND_INCLUDE_DIRS}
)

target_link_directories(kde-keycast PRIVATE
    ${XKBCOMMON_LIBRARY_DIRS}
    ${WAYLAND_LIBRARY_DIRS}
)

target_compile_options(kde-keycast PRIVATE
    ${XKBCOMMON_CFLAGS_OTHER}
    ${WAYLAND_CFLAGS_OTHER}
)

target_link_libraries(kde-keycast PRIVATE
    Qt6::Widgets
    Qt6::DBus
    Qt6::Core
    ${XKBCOMMON_LIBRARIES}
    ${WAYLAND_LIBRARIES}
)

install(
    TARGETS kde-keycast
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(
    DIRECTORY
        ${CMAKE_CURRENT_SOURCE_DIR}/kwin/kde-keycast
    DESTINATION
        ${KDE_KEYCAST_KWIN_SCRIPT_INSTALL_DIR}
)

install(
    PROGRAMS
        ${CMAKE_CURRENT_BINARY_DIR}/uninstall-kde-keycast
    DESTINATION
        ${CMAKE_INSTALL_BINDIR}
)

install(
    TARGETS showmethekey-cli
    RUNTIME DESTINATION ${KDE_INSTALL_LIBEXECDIR}/kde-keycast
)

install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/com.github.hgmarcury.kde-keycast.policy
    DESTINATION
        ${CMAKE_INSTALL_DATAROOTDIR}/polkit-1/actions
)

install(
    FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/polkit/10-com.github.hgmarcury.kde-keycast.rules
    DESTINATION
        ${CMAKE_INSTALL_DATAROOTDIR}/kde-keycast/polkit
)

install(
    FILES kde-keycast.desktop
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications
)

install(
    FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/keycast-light.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/keycast-dark.svg
    DESTINATION
        ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps
)

install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/com.github.hgmarcury.kde-keycast.metainfo.xml
    DESTINATION
        ${CMAKE_INSTALL_DATAROOTDIR}/metainfo
)

# Qt Linguist translations
qt6_add_translations(kde-keycast
    TS_FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/translations/kde-keycast_es.ts
    QM_FILES_OUTPUT_VARIABLE KDE_KEYCAST_QM_FILES
    QM_OUTPUT_DIRECTORY
        ${CMAKE_CURRENT_BINARY_DIR}/translations
)

install(
    FILES ${KDE_KEYCAST_QM_FILES}
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/kde-keycast/translations
)


# KWin session reconfiguration helper
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/packaging/reconfigure-kde-keycast.sh.in
    ${CMAKE_CURRENT_BINARY_DIR}/reconfigure-kde-keycast
    @ONLY
)

file(CHMOD
    ${CMAKE_CURRENT_BINARY_DIR}/reconfigure-kde-keycast
    PERMISSIONS
        OWNER_READ OWNER_WRITE OWNER_EXECUTE
        GROUP_READ GROUP_EXECUTE
        WORLD_READ WORLD_EXECUTE
)

install(
    PROGRAMS
        ${CMAKE_CURRENT_BINARY_DIR}/reconfigure-kde-keycast
    DESTINATION
        ${CMAKE_INSTALL_BINDIR}
)

# Reconfigure active KWin sessions after a native installation.
# Skip this step when installing into a staging directory (DESTDIR).
install(CODE "
if(\"\$ENV{DESTDIR}\" STREQUAL \"\")
    message(STATUS \"Requesting KWin reconfiguration...\")
    execute_process(
        COMMAND \"${CMAKE_INSTALL_FULL_BINDIR}/reconfigure-kde-keycast\" --enable
        RESULT_VARIABLE KDE_KEYCAST_RECONFIGURE_RESULT
    )
    if(NOT KDE_KEYCAST_RECONFIGURE_RESULT EQUAL 0)
        message(WARNING \"KWin reconfiguration helper returned an error.\")
    endif()
endif()
")
