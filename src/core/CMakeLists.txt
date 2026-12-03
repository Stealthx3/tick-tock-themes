# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# Core layer: the theme format (docs/theme-format.md). The C++ standard
# library, and Qt Core inside the format reader only (its JSON parser); no Qt
# GUI and no Plasma (KDE foundations p. 10).
# Ember, the default theme, compiled in: version 3 themes take what they leave
# out from it (docs/theme-format.md).
set(_ember "${PROJECT_SOURCE_DIR}/themes/ember/theme.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_ember}")
file(READ "${_ember}" TICKTOCK_EMBER_JSON)
configure_file(ember-default.h.in "${CMAKE_CURRENT_BINARY_DIR}/ember-default.h" @ONLY)

add_library(tick_tock_themes_core STATIC version.cpp theme.cpp homelayout.cpp)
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
target_link_libraries(tick_tock_themes_core PRIVATE Qt6::Core)

install(TARGETS tick_tock_themes_core EXPORT TickTockThemesTargets ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES
    ticktock_themes.h
    theme.h
    homelayout.h
    "${CMAKE_CURRENT_BINARY_DIR}/ticktock_themes_version.h"
    DESTINATION "${KDE_INSTALL_INCLUDEDIR}/TickTock/Themes"
)
