# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# Host layer: Tick-Tock's modules in KDE's System Settings (maintainer,
# 2026-12-02: every setting in System Settings, the pies as shortcuts;
# docs/settings-map.md). KDE Frameworks' KCMUtils and KConfig; no Plasma
# library.
# FeedbackSounds' native PipeWire backend (sound-pipewire/), where
# libpipewire-0.3 is installed; without it feedback sounds play through
# QSoundEffect.
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(PIPEWIRE QUIET IMPORTED_TARGET libpipewire-0.3)
endif()
if(TARGET PkgConfig::PIPEWIRE)
    add_subdirectory(sound-pipewire)
else()
    message(STATUS "tick-tock-themes: libpipewire-0.3 not found; feedback sounds play through QSoundEffect")
endif()

# TickTockEmber, the Qt widget style of the Ember global themes (style/,
# docs/qt-style.md): Qt Widgets and KColorScheme; Breeze at run time.
add_subdirectory(style)

# Optional: without KCMUtils (Debian and Ubuntu: libkf6kcmutils-dev) the
# modules are not built, and the settings stay reachable from the pies only.
find_package(KF6KCMUtils ${KF_MIN_VERSION} QUIET)
set_package_properties(KF6KCMUtils PROPERTIES TYPE OPTIONAL
    PURPOSE "Tick-Tock's modules in System Settings (the host layer)")
if(NOT TARGET KF6::KCMUtilsQuick)
    message(STATUS "tick-tock-themes: KF6KCMUtils not found; the System Settings modules are not built")
    return()
endif()
find_package(KF6Config ${KF_MIN_VERSION} REQUIRED)
find_package(KF6CoreAddons ${KF_MIN_VERSION} REQUIRED)
find_package(KF6I18n ${KF_MIN_VERSION} REQUIRED)
find_package(KF6Service ${KF_MIN_VERSION} REQUIRED)

# The base of every module: each owner's installed schema, as property maps.
add_library(TickTockSettingsModule STATIC settingsmodule.cpp settingsmodule.h)
set_target_properties(TickTockSettingsModule PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(TickTockSettingsModule PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(TickTockSettingsModule PUBLIC KF6::KCMUtilsQuick KF6::KCMUtilsCore KF6::ConfigCore KF6::ConfigGui KF6::ConfigQml PRIVATE KF6::Service)

add_subdirectory(kcms/look)
add_subdirectory(kcms/pies)
add_subdirectory(kcms/timepiece)
add_subdirectory(kcms/notifications)
add_subdirectory(kcms/table)
add_subdirectory(kcms/input)
add_subdirectory(kcms/sounds)

# The Tick-Tock section in System Settings, where every module above is.
install(FILES categories/settings-ticktock.desktop DESTINATION "${KDE_INSTALL_DATADIR}/systemsettings/categories")
