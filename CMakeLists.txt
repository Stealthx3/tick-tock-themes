# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

cmake_minimum_required(VERSION 3.24)

project(TickTockThemes VERSION 0.1.0 LANGUAGES CXX)

# Minimums: the oldest stack the supported Plasma range can bring (see
# tick-tock-shell/docs/status.md, "Toolchain minimums", an open point).
set(QT_MIN_VERSION "6.8.0")
set(KF_MIN_VERSION "6.13.0")

find_package(ECM ${KF_MIN_VERSION} REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs6)
include(KDECompilerSettings NO_POLICY_SCOPE)
# Strict string casts on every target, tests included, whatever ECM's settings
# level brings: KDECompilerSettings adds them from level 5.85, but only Debian
# 13 caught a missing one elsewhere (tick-tock-timepiece#125,
# tick-tock-pie-engine#100).
add_compile_definitions(QT_NO_CAST_FROM_ASCII QT_NO_CAST_TO_ASCII QT_NO_URL_CAST_FROM_STRING)
if(PROJECT_IS_TOP_LEVEL)
    # Global settings (uninstall target, output folders) belong to the top level
    # only; tick-tock-shell includes this project with FetchContent.
    include(KDECMakeSettings)
endif()
include(ECMSetupVersion)
include(ECMQmlModule)
include(CMakePackageConfigHelpers)
include(FeatureSummary)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(TICKTOCK_BUILD_RENDERER "Build the renderer layer (QML module on Qt Quick)" ON)
option(TICKTOCK_BUILD_HOST "Build the Plasma host layer where a component has one" ON)
option(TICKTOCK_THEMES_SOUND "Play feedback sounds with Qt Multimedia when it is installed" ON)
option(TICKTOCK_THEMES_PLASMA "Install Ember as a Plasma theme (color scheme and the packages in plasma/)" ON)
# Sora, Ember's display face (fonts/, docs/fonts.md), for distributions that
# do not package it. Off: Debian and Ubuntu have fonts-sora.
option(TICKTOCK_THEMES_SORA "Install the Sora faces Ember uses (fonts/sora)" OFF)
# Figtree, Ember's text face (fonts/figtree, docs/fonts.md): no supported
# distribution packages it, so it is on by default.
option(TICKTOCK_THEMES_FIGTREE "Install the Figtree faces Ember uses (fonts/figtree)" ON)
# Ember for GTK apps (gtk/): needs sassc and Python's cairo module to build.
# AUTO builds it where they are installed; ON requires them (packages).
set(TICKTOCK_THEMES_GTK "AUTO" CACHE STRING "Build Ember's GTK theme and its follower: AUTO, ON or OFF")
set_property(CACHE TICKTOCK_THEMES_GTK PROPERTY STRINGS AUTO ON OFF)
# Ember's Qt widget style (src/host/style/), Breeze with Ember's controls:
# needs Qt Widgets and KF6ColorScheme, and the host layer. AUTO builds it where
# they are installed; ON requires them (packages).
set(TICKTOCK_THEMES_QT_STYLE "AUTO" CACHE STRING "Build Ember's Qt widget style TickTockEmber: AUTO, ON or OFF")
set_property(CACHE TICKTOCK_THEMES_QT_STYLE PROPERTY STRINGS AUTO ON OFF)

ecm_setup_version(PROJECT
    VARIABLE_PREFIX TICKTOCK_THEMES
    VERSION_HEADER "${CMAKE_CURRENT_BINARY_DIR}/src/core/ticktock_themes_version.h"
    PACKAGE_VERSION_FILE "${CMAKE_CURRENT_BINARY_DIR}/TickTockThemesConfigVersion.cmake"
    COMPATIBILITY SameMinorVersion
)

# Core layer: the C++ standard library, and Qt Core inside the format reader
# only; no Qt GUI and no Plasma (KDE foundations p. 10).
find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Core)
add_subdirectory(src/core)

# Renderer layer: a QML module on Qt 6 (KDE Frameworks join as they are needed).
if(TICKTOCK_BUILD_RENDERER)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Core Gui Qml Quick DBus)
    if(TICKTOCK_THEMES_SOUND)
        # Its own package, not a Qt6 component: a missing optional component
        # marks the whole Qt6 package not found, and feature_summary below
        # would then fail the configure for a required package.
        find_package(Qt6Multimedia ${QT_MIN_VERSION} QUIET)
        set_package_properties(Qt6Multimedia PROPERTIES TYPE OPTIONAL
            PURPOSE "Feedback sounds (TICKTOCK_THEMES_SOUND), silent without it")
        if(NOT TARGET Qt6::Multimedia)
            message(STATUS "tick-tock-themes: Qt Multimedia not found; building without feedback sounds")
        endif()
    endif()
    # Qt Shader Tools compile the morph's shaders, at build time only. Its own
    # package for the same reason as Multimedia; without it the morph from a
    # pie to a control is a cross-fade.
    find_package(Qt6ShaderTools ${QT_MIN_VERSION} QUIET)
    set_package_properties(Qt6ShaderTools PROPERTIES TYPE OPTIONAL
        PURPOSE "The morph from a pie to a control (a cross-fade without it)")
    if(NOT TARGET Qt6::ShaderTools)
        message(WARNING "tick-tock-themes: built WITHOUT the morph from a pie to a control: Qt Shader Tools were not found "
            "(qt6-shadertools on Arch, qt6-shadertools-dev on Debian and Ubuntu). It will be a plain cross-fade.")
    endif()
    # The "plasma" theme source reads the active Plasma style with these
    # frameworks (not Plasma); without them it follows the application palette.
    find_package(KF6Config ${KF_MIN_VERSION} QUIET)
    find_package(KF6ColorScheme ${KF_MIN_VERSION} QUIET)
    set_package_properties(KF6Config PROPERTIES TYPE OPTIONAL
        PURPOSE "The plasma theme source reads the active Plasma style and its Tick-Tock extras")
    set_package_properties(KF6ColorScheme PROPERTIES TYPE OPTIONAL
        PURPOSE "The plasma theme source reads the Plasma style's colors")
    add_subdirectory(src/renderer)
endif()

# Host layer: Tick-Tock's modules in System Settings (KCMUtils), and Ember's
# Qt widget style.
if(TICKTOCK_BUILD_HOST)
    add_subdirectory(src/host)
elseif(TICKTOCK_THEMES_QT_STYLE STREQUAL "ON")
    message(FATAL_ERROR "TICKTOCK_THEMES_QT_STYLE=ON needs TICKTOCK_BUILD_HOST (the style is in the host layer)")
endif()

# Ember as a Plasma theme: data only, generated from themes/ember/theme.json
# (docs/plasma-theme.md).
if(TICKTOCK_THEMES_PLASMA)
    add_subdirectory(plasma)
    add_subdirectory(konsole)
endif()

if(TICKTOCK_THEMES_SORA OR TICKTOCK_THEMES_FIGTREE)
    add_subdirectory(fonts)
endif()

# Ember for GTK apps, from the color scheme above (docs/gtk-theme.md).
if(TICKTOCK_THEMES_PLASMA AND NOT TICKTOCK_THEMES_GTK STREQUAL "OFF")
    add_subdirectory(gtk)
elseif(TICKTOCK_THEMES_GTK STREQUAL "ON")
    message(FATAL_ERROR "TICKTOCK_THEMES_GTK=ON needs TICKTOCK_THEMES_PLASMA (the color scheme it is built from)")
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
    # The pie engine's target comes with the tests (cmake/pie-engine.cmake).
    if(TICKTOCK_BUILD_RENDERER)
        add_subdirectory(tools/render-state)
    endif()
    if(TARGET ticktockember)
        add_subdirectory(tools/qt-style-gallery)
    endif()
endif()

# Exported, versioned CMake package: find_package(TickTockThemes 0.1 REQUIRED)
set(CMAKECONFIG_INSTALL_DIR "${KDE_INSTALL_CMAKEPACKAGEDIR}/TickTockThemes")
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/TickTockThemesConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/TickTockThemesConfig.cmake"
    INSTALL_DESTINATION "${CMAKECONFIG_INSTALL_DIR}"
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/TickTockThemesConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/TickTockThemesConfigVersion.cmake"
    DESTINATION "${CMAKECONFIG_INSTALL_DIR}"
)
install(EXPORT TickTockThemesTargets
    NAMESPACE TickTock::
    FILE TickTockThemesTargets.cmake
    DESTINATION "${CMAKECONFIG_INSTALL_DIR}"
)

if(PROJECT_IS_TOP_LEVEL)
    feature_summary(WHAT ALL INCLUDE_QUIET_PACKAGES FATAL_ON_MISSING_REQUIRED_PACKAGES)
endif()
