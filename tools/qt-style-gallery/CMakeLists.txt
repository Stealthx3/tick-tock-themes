# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# A developer tool (not installed): every control Ember's Qt style draws, and
# some it leaves to Breeze, in Qt Widgets and in Qt Quick Controls
# (qqc2-desktop-style), for looking at and for pictures (docs/qt-style.md).
#   qt-style-gallery [--widget-style Breeze|TickTockEmber] [--qml] [--shot <folder>]
# (Not -style or QT_STYLE_OVERRIDE: Qt Quick Controls take those for their own style.)
find_package(Qt6 ${QT_MIN_VERSION} QUIET COMPONENTS Widgets Quick)
find_package(KF6ColorScheme ${KF_MIN_VERSION} QUIET)
find_package(KF6Config ${KF_MIN_VERSION} QUIET)
if(NOT TARGET Qt6::Widgets OR NOT TARGET Qt6::Quick OR NOT TARGET KF6::ColorScheme OR NOT TARGET KF6::ConfigCore)
    return()
endif()
add_executable(qt-style-gallery main.cpp)
target_link_libraries(qt-style-gallery PRIVATE Qt6::Widgets Qt6::Quick KF6::ColorScheme KF6::ConfigCore)
target_compile_definitions(qt-style-gallery PRIVATE GALLERY_QML="${CMAKE_CURRENT_SOURCE_DIR}/Gallery.qml")
add_dependencies(qt-style-gallery ticktockember)
