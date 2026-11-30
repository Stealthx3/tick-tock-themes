# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# Renderer layer: QML module org.ticktock.themes. Depends on Qt and the core,
# never on Plasma. At run time ThemedLook imports org.ticktock.pieengine (the
# engine's look contract, tick-tock-pie-engine docs/looks.md).
ecm_add_qml_module(TickTockThemesQml URI "org.ticktock.themes" VERSION 0.1 GENERATE_PLUGIN_SOURCE
    DEPENDENCIES "QtQuick" "org.ticktock.pieengine")
target_sources(TickTockThemesQml PRIVATE
    moduleinfo.cpp moduleinfo.h
    qmltheme.cpp qmltheme.h
    feedbacksounds.cpp feedbacksounds.h
    themeicon.cpp themeicon.h
    texturefill.cpp texturefill.h
)
ecm_target_qml_sources(TickTockThemesQml SOURCES ThemedLook.qml)
target_link_libraries(TickTockThemesQml PRIVATE Qt6::Qml Qt6::Quick TickTock::ThemesCore)

# Feedback sounds play through Qt Multimedia's QSoundEffect when it is there
# (docs/status.md, "Check first"); without it the look stays silent.
if(TICKTOCK_THEMES_SOUND AND TARGET Qt6::Multimedia)
    target_link_libraries(TickTockThemesQml PRIVATE Qt6::Multimedia)
    target_compile_definitions(TickTockThemesQml PRIVATE TICKTOCK_THEMES_HAVE_MULTIMEDIA=1)
else()
    target_compile_definitions(TickTockThemesQml PRIVATE TICKTOCK_THEMES_HAVE_MULTIMEDIA=0)
endif()

# The shipped themes, compiled in: qrc:/ticktock-themes/<name>/...
file(GLOB_RECURSE _theme_files CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/themes/*")
qt6_add_resources(TickTockThemesQml ticktock_shipped_themes
    PREFIX "/ticktock-themes"
    BASE "${PROJECT_SOURCE_DIR}/themes"
    FILES ${_theme_files}
)

ecm_finalize_qml_module(TickTockThemesQml DESTINATION ${KDE_INSTALL_QMLDIR})
