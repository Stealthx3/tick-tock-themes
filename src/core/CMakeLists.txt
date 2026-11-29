# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

add_library(tick_tock_themes_core STATIC version.cpp)
add_library(TickTock::ThemesCore ALIAS tick_tock_themes_core)
set_target_properties(tick_tock_themes_core PROPERTIES
    EXPORT_NAME ThemesCore
    POSITION_INDEPENDENT_CODE ON
)
target_include_directories(tick_tock_themes_core PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
    "$<INSTALL_INTERFACE:${KDE_INSTALL_INCLUDEDIR}/TickTock/Themes>"
)
target_compile_features(tick_tock_themes_core PUBLIC cxx_std_20)

install(TARGETS tick_tock_themes_core EXPORT TickTockThemesTargets ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES
    ticktock_themes.h
    "${CMAKE_CURRENT_BINARY_DIR}/ticktock_themes_version.h"
    DESTINATION "${KDE_INSTALL_INCLUDEDIR}/TickTock/Themes"
)
