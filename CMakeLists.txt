# SPDX-FileCopyrightText: 2026 Marc G.
# SPDX-License-Identifier: GPL-3.0-or-later


cmake_minimum_required(VERSION 3.16)

project(kde-keycast
  VERSION 1.3.0
  LANGUAGES C CXX
)

# KDE KeyCast uses Qt 6 exclusively.
set(QT_MAJOR_VERSION 6)

find_package(ECM REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)

# KWin is the mandatory native input backend.

set(KDE_KEYCAST_KWIN_SCRIPT_INSTALL_DIR
    "${KDE_INSTALL_DATADIR}/kwin/scripts"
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
    Qml
    LinguistTools
)

# Keep native KDE plugin paths for system packages. For user-local installs,
# place KWin effects under the selected prefix using Qt's platform layout.
if(DEFINED ENV{HOME} AND NOT "$ENV{HOME}" STREQUAL "")
    file(RELATIVE_PATH _kde_keycast_prefix_from_home
        "$ENV{HOME}" "${CMAKE_INSTALL_PREFIX}"
    )
endif()

if(DEFINED _kde_keycast_prefix_from_home
   AND NOT IS_ABSOLUTE "${_kde_keycast_prefix_from_home}"
   AND NOT "${_kde_keycast_prefix_from_home}" STREQUAL ".."
   AND NOT "${_kde_keycast_prefix_from_home}" MATCHES "^\\.\\./")
    if(IS_ABSOLUTE "${QT6_INSTALL_PLUGINS}")
        file(RELATIVE_PATH KDE_KEYCAST_QT_PLUGINS_RELATIVE
            "${QT6_INSTALL_PREFIX}" "${QT6_INSTALL_PLUGINS}"
        )
    else()
        set(KDE_KEYCAST_QT_PLUGINS_RELATIVE "${QT6_INSTALL_PLUGINS}")
    endif()

    set(KDE_INSTALL_PLUGINDIR "${KDE_KEYCAST_QT_PLUGINS_RELATIVE}")
    set(KDE_KEYCAST_KWIN_EFFECT_DIR
        "${CMAKE_INSTALL_PREFIX}/${KDE_KEYCAST_QT_PLUGINS_RELATIVE}/kwin/effects/plugins"
    )
else()
    set(KDE_KEYCAST_KWIN_EFFECT_DIR
        "${KDE_INSTALL_FULL_PLUGINDIR}/kwin/effects/plugins"
    )
endif()

qt_policy(SET QTP0001 NEW)

find_program(KDE_KEYCAST_LCONVERT_EXECUTABLE NAMES lconvert)
find_program(KDE_KEYCAST_MSGFMT_EXECUTABLE NAMES msgfmt)

if(NOT KDE_KEYCAST_LCONVERT_EXECUTABLE OR
   NOT KDE_KEYCAST_MSGFMT_EXECUTABLE)
    message(FATAL_ERROR "lconvert and msgfmt are required to build the Plasma applet translations.")
endif()

find_package(PkgConfig REQUIRED)

pkg_check_modules(XKBCOMMON REQUIRED
    xkbcommon
)

pkg_check_modules(WAYLAND REQUIRED
    wayland-client
)

pkg_check_modules(LIBEVDEV REQUIRED
    libevdev
)

# The KWin effect provides the mandatory native input event source.
find_package(KWin REQUIRED)
add_subdirectory(kwin/effects/kde-keycast-cursor)

# QML module used by the KDE Plasma companion applet.
add_library(kde-keycast-plasmoidplugin SHARED)

qt_add_qml_module(kde-keycast-plasmoidplugin
    URI org.kde.keycast
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/org/kde/keycast"
    SOURCES
        src/plasmoid/KeyCastDBusAdapter.h
        src/plasmoid/KeyCastDBusAdapter.cpp
)

qt_query_qml_module(kde-keycast-plasmoidplugin
    PLUGIN_TARGET plasmoid_plugin_target
    TARGET_PATH plasmoid_target_path
    QMLDIR plasmoid_qmldir
    TYPEINFO plasmoid_typeinfo
)

set_target_properties(${plasmoid_plugin_target} PROPERTIES
    INSTALL_RPATH "$ORIGIN"
)

install(
    TARGETS kde-keycast-plasmoidplugin ${plasmoid_plugin_target}
    LIBRARY DESTINATION "${QT6_INSTALL_QML}/${plasmoid_target_path}"
)

install(
    FILES
        "${plasmoid_qmldir}"
        "${plasmoid_typeinfo}"
    DESTINATION "${QT6_INSTALL_QML}/${plasmoid_target_path}"
)

target_include_directories(kde-keycast-plasmoidplugin PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/plasmoid
)

target_link_libraries(kde-keycast-plasmoidplugin PRIVATE
    Qt6::Core
    Qt6::DBus
    Qt6::Qml
)

add_executable(kde-keycast
    main.cpp
    resources.qrc

    src/core/VisualEntry.h
    src/core/VisualEntryManager.h
    src/core/VisualEntryManager.cpp
    src/core/Shortcuts.h

    src/input/InputEvent.h
    src/input/InputBackend.h
    src/input/KWinInputBackend.h
    src/input/KWinInputBackend.cpp
    src/input/WheelDisplayFormatter.h
    src/input/WheelDisplayFormatter.cpp
    src/input/MouseWheelHandler.h
    src/input/MouseWheelHandler.cpp

    src/settings/Settings.h
    src/settings/Settings.cpp

    src/system/SystemState.h
    src/system/SystemStateMonitor.h
    src/system/SystemStateMonitor.cpp
    src/system/SystemStateDisplayUpdater.h
    src/system/SystemStateDisplayUpdater.cpp
    src/system/SystemKeyMapper.h
    src/system/SystemKeyMapper.cpp
    src/system/SystemKeyDisplayFormatter.h
    src/system/SystemKeyDisplayFormatter.cpp

    src/desktop/DesktopFileManager.h
    src/desktop/DesktopFileManager.cpp

    src/keyboard/KeyDisplayFormatter.h
    src/keyboard/KeyDisplayFormatter.cpp
    src/keyboard/ModifierKeyHelper.h
    src/keyboard/ModifierKeyHelper.cpp
    src/keyboard/ComposeSequence.h
    src/keyboard/ComposeSequence.cpp
    src/keyboard/ComposeVisualHandler.h
    src/keyboard/ComposeVisualHandler.cpp
    src/keyboard/KeyCombinationHandler.h
    src/keyboard/KeyCombinationHandler.cpp

    src/xkb/XkbKeyboard.h
    src/xkb/XkbManager.h
    src/xkb/XkbManager.cpp

    src/mouse/MouseInput.h
    src/mouse/WaylandPointer.h
    src/mouse/WaylandPointer.cpp

    src/wayland/WaylandConnection.h
    src/wayland/WaylandConnection.cpp
    src/wayland/WaylandEventDispatcher.h
    src/wayland/WaylandEventDispatcher.cpp
    src/wayland/WaylandKeyboard.h
    src/wayland/WaylandKeyboard.cpp

    src/ui/ShortcutHelpDialog.h
    src/ui/ShortcutHelpDialog.cpp
    src/ui/AboutDialog.h
    src/ui/AboutDialog.cpp
    src/ui/ContextMenu.h
    src/ui/ContextMenu.cpp
    src/ui/StatusToast.h
    src/ui/StatusToast.cpp
    src/ui/SwitchButton.h
    src/ui/SwitchButton.cpp
    src/ui/DisplayDurationControl.h
    src/ui/DisplayDurationControl.cpp
    src/ui/WindowGeometryHelper.h
    src/ui/WindowGeometryHelper.cpp
    src/ui/StatusIndicatorRenderer.h
    src/ui/StatusIndicatorRenderer.cpp
    src/ui/StatusIndicatorProvider.h
    src/ui/StatusIndicatorProvider.cpp
    src/ui/KeycapRenderer.h
    src/ui/KeycapRenderer.cpp
    src/ui/CloseButtonRenderer.h
    src/ui/CloseButtonRenderer.cpp
    src/ui/VisibleEntryBuilder.h
    src/ui/VisibleEntryBuilder.cpp

    src/kwin/MouseEffect.h
    src/kwin/MouseEffect.cpp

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
    FILES kde-keycast.desktop
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications
)

install(
    DIRECTORY
        ${CMAKE_CURRENT_SOURCE_DIR}/src/plasmoid/package/
    DESTINATION
        ${CMAKE_INSTALL_DATAROOTDIR}/plasma/plasmoids/com.github.hgmarcury.kde-keycast
)

# Build the Plasma applet catalog from the shared Qt Linguist source.
set(KDE_KEYCAST_PLASMOID_LOCALE_DIR
    "${CMAKE_CURRENT_BINARY_DIR}/plasmoid/contents/locale/es/LC_MESSAGES"
)
set(KDE_KEYCAST_PLASMOID_PO
    "${CMAKE_CURRENT_BINARY_DIR}/plasmoid/kde-keycast_es.po"
)
set(KDE_KEYCAST_PLASMOID_MO
    "${KDE_KEYCAST_PLASMOID_LOCALE_DIR}/plasma_applet_com.github.hgmarcury.kde-keycast.mo"
)

add_custom_command(
    OUTPUT "${KDE_KEYCAST_PLASMOID_MO}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory
        "${KDE_KEYCAST_PLASMOID_LOCALE_DIR}"
    COMMAND "${KDE_KEYCAST_LCONVERT_EXECUTABLE}"
        -i "${CMAKE_CURRENT_SOURCE_DIR}/translations/kde-keycast_es.ts"
        -of po
        -o "${KDE_KEYCAST_PLASMOID_PO}"
    COMMAND sed -i -E
        [=[s/^msgctxt "([^"]+)[|]"/msgctxt "\1"/]=]
        "${KDE_KEYCAST_PLASMOID_PO}"
    COMMAND "${KDE_KEYCAST_MSGFMT_EXECUTABLE}"
        --check-format
        -o "${KDE_KEYCAST_PLASMOID_MO}"
        "${KDE_KEYCAST_PLASMOID_PO}"
    DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/translations/kde-keycast_es.ts"
    VERBATIM
)

add_custom_target(kde-keycast-plasmoid-translations ALL
    DEPENDS "${KDE_KEYCAST_PLASMOID_MO}"
)

add_dependencies(kde-keycast-plasmoidplugin
    kde-keycast-plasmoid-translations
)

install(
    FILES "${KDE_KEYCAST_PLASMOID_MO}"
    DESTINATION
        "${CMAKE_INSTALL_DATAROOTDIR}/plasma/plasmoids/com.github.hgmarcury.kde-keycast/contents/locale/es/LC_MESSAGES"
)

install(
    FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/keycast-light.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/keycast-dark.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/keycast-symbolic.svg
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

# KDE KeyCast QML environment setup.
# User-local installations need an additional Qt QML import path.
set(_kde_keycast_qml_install_code [=[
if("$ENV{DESTDIR}" STREQUAL "" AND NOT "$ENV{HOME}" STREQUAL "")
    set(_home "$ENV{HOME}")
    set(_prefix "${CMAKE_INSTALL_PREFIX}")
    file(RELATIVE_PATH _prefix_relative "${_home}" "${_prefix}")

    if(NOT IS_ABSOLUTE "${_prefix_relative}"
       AND NOT "${_prefix_relative}" STREQUAL ".."
       AND NOT "${_prefix_relative}" MATCHES "^\\.\\./")
        set(_qml_path "${_prefix}/@QT6_INSTALL_QML@")
        set(_env_dir "${_home}/.config/plasma-workspace/env")
        file(MAKE_DIRECTORY "${_env_dir}")

        set(_script_content [==[
#!/bin/sh

QML_MODULE_PATH="@KDE_KEYCAST_QML_PATH@"
QT_PLUGIN_MODULE_PATH="@KDE_KEYCAST_QT_PLUGIN_PATH@"

case ":${QML_IMPORT_PATH:-}:" in
    *":${QML_MODULE_PATH}:"*) ;;
    *) export QML_IMPORT_PATH="${QML_MODULE_PATH}${QML_IMPORT_PATH:+:${QML_IMPORT_PATH}}" ;;
esac

case ":${QT_PLUGIN_PATH:-}:" in
    *":${QT_PLUGIN_MODULE_PATH}:"*) ;;
    *) export QT_PLUGIN_PATH="${QT_PLUGIN_MODULE_PATH}${QT_PLUGIN_PATH:+:${QT_PLUGIN_PATH}}" ;;
esac
]==])

        string(REPLACE
            "@KDE_KEYCAST_QML_PATH@"
            "${_qml_path}"
            _script_content
            "${_script_content}"
        )

        file(WRITE "${_env_dir}/kde-keycast-qml.sh" "${_script_content}")
        file(CHMOD "${_env_dir}/kde-keycast-qml.sh"
            PERMISSIONS
                OWNER_READ OWNER_WRITE OWNER_EXECUTE
                GROUP_READ GROUP_EXECUTE
                WORLD_READ WORLD_EXECUTE
        )
        message(STATUS "Updated KDE KeyCast QML environment script.")
    endif()
endif()
]=])

string(REPLACE
    "@QT6_INSTALL_QML@"
    "${QT6_INSTALL_QML}"
    _kde_keycast_qml_install_code
    "${_kde_keycast_qml_install_code}"
)

string(REPLACE
    "@KDE_KEYCAST_QT_PLUGIN_PATH@"
    "${CMAKE_INSTALL_PREFIX}/${KDE_KEYCAST_QT_PLUGINS_RELATIVE}"
    _kde_keycast_qml_install_code
    "${_kde_keycast_qml_install_code}"
)

install(CODE "${_kde_keycast_qml_install_code}")
