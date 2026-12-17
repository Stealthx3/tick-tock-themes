# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# The GTK theme follower (gtkthemefollower.h) and Ember's fonts (emberfonts.h):
# their logic as a static library for the tests, and the kded module that runs
# them in every Plasma session.
add_library(TickTockGtkFollower STATIC gtkthemefollower.cpp gtkthemefollower.h emberfonts.cpp emberfonts.h)
set_target_properties(TickTockGtkFollower PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(TickTockGtkFollower PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(TickTockGtkFollower PUBLIC Qt6::Core KF6::ConfigCore)

kcoreaddons_add_plugin(ticktockgtk SOURCES ticktockgtk.cpp INSTALL_NAMESPACE "kf6/kded")
target_link_libraries(ticktockgtk PRIVATE TickTockGtkFollower KF6::DBusAddons KF6::CoreAddons KF6::ConfigCore Qt6::DBus)
