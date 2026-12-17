# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# TickTockEmber, the Qt widget style of the Ember global themes
# (docs/qt-style.md): a QProxyStyle over Breeze, which it finds at run time
# (no build dependency on Breeze), with Ember's own controls. Qt Widgets and
# KColorScheme. TICKTOCK_THEMES_QT_STYLE: AUTO builds it where they are
# installed, ON requires them (packages), OFF leaves it out.
if(TICKTOCK_THEMES_QT_STYLE STREQUAL "OFF")
    return()
endif()
find_package(Qt6 ${QT_MIN_VERSION} QUIET COMPONENTS Widgets)
find_package(KF6ColorScheme ${KF_MIN_VERSION} QUIET)
if(NOT TARGET Qt6::Widgets OR NOT TARGET KF6::ColorScheme)
    if(TICKTOCK_THEMES_QT_STYLE STREQUAL "ON")
        message(FATAL_ERROR "tick-tock-themes: the Qt style TickTockEmber needs Qt Widgets and KF6ColorScheme (or -DTICKTOCK_THEMES_QT_STYLE=OFF)")
    endif()
    message(STATUS "tick-tock-themes: Qt Widgets or KF6ColorScheme not found; the Qt style TickTockEmber is NOT built")
    return()
endif()

# The style as a library, linked by the plugin and by its tests.
add_library(TickTockEmberStyle STATIC emberstyle.cpp emberstyle.h emberlayer.cpp emberlayer.h)
set_target_properties(TickTockEmberStyle PROPERTIES POSITION_INDEPENDENT_CODE ON AUTOMOC ON)
target_include_directories(TickTockEmberStyle PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(TickTockEmberStyle PUBLIC Qt6::Widgets PRIVATE KF6::ColorScheme)

# The plugin, in a styles/ folder as Qt looks for it: also in the build tree,
# so tests and pictures can point QT_PLUGIN_PATH at ${PROJECT_BINARY_DIR}/plugins.
add_library(ticktockember MODULE emberstyleplugin.cpp ticktockember.json)
set_target_properties(ticktockember PROPERTIES AUTOMOC ON
    LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/plugins/styles")
target_link_libraries(ticktockember PRIVATE TickTockEmberStyle)
install(TARGETS ticktockember DESTINATION "${KDE_INSTALL_QTPLUGINDIR}/styles")
