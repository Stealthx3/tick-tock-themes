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
    plasmastyle.cpp plasmastyle.h
    themesettings.cpp themesettings.h
    settingbinding.cpp settingbinding.h
)
# ActiveTheme is the one active theme for every host (a singleton); ThemePalette
# is SystemPalette in the active theme's colors.
set_source_files_properties(ActiveTheme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
ecm_target_qml_sources(TickTockThemesQml SOURCES ThemedLook.qml ActiveTheme.qml ThemePalette.qml)
target_link_libraries(TickTockThemesQml PRIVATE Qt6::Qml Qt6::Quick TickTock::ThemesCore)

# The "plasma" theme source reads the active Plasma style (plasmarc, its colors
# file, its Tick-Tock extras) with KDE Frameworks' KConfig and KColorScheme
# when they are there; without them it follows the application palette only.
if(TARGET KF6::ConfigCore AND TARGET KF6::ColorScheme)
    target_link_libraries(TickTockThemesQml PRIVATE KF6::ConfigCore KF6::ColorScheme)
    target_compile_definitions(TickTockThemesQml PRIVATE TICKTOCK_THEMES_HAVE_KDE=1)
else()
    target_compile_definitions(TickTockThemesQml PRIVATE TICKTOCK_THEMES_HAVE_KDE=0)
endif()

# Feedback sounds play through Qt Multimedia's QSoundEffect when it is there
# (docs/status.md, "Check first"); without it the look stays silent.
if(TICKTOCK_THEMES_SOUND AND TARGET Qt6::Multimedia)
    target_link_libraries(TickTockThemesQml PRIVATE Qt6::Multimedia)
    target_compile_definitions(TickTockThemesQml PRIVATE TICKTOCK_THEMES_HAVE_MULTIMEDIA=1)
else()
    target_compile_definitions(TickTockThemesQml PRIVATE TICKTOCK_THEMES_HAVE_MULTIMEDIA=0)
endif()

# The shipped themes, compiled in: qrc:/ticktock-themes/<name>/...
# Release 1 ships Ember only (maintainer decision, 2026-11-30, docs/status.md).
# Petal stays in themes/ as the second-theme test's theme: the tests read it
# from the source tree, and it is neither compiled in nor installed.
set(TICKTOCK_SHIPPED_THEMES ember)
set(_theme_files "")
foreach(_theme IN LISTS TICKTOCK_SHIPPED_THEMES)
    file(GLOB_RECURSE _files CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/themes/${_theme}/*")
    list(APPEND _theme_files ${_files})
endforeach()
qt6_add_resources(TickTockThemesQml ticktock_shipped_themes
    PREFIX "/ticktock-themes"
    BASE "${PROJECT_SOURCE_DIR}/themes"
    FILES ${_theme_files}
)

ecm_finalize_qml_module(TickTockThemesQml DESTINATION ${KDE_INSTALL_QMLDIR})

# The settings tick-tock-themes owns in ticktockrc ([Theme], [Animation],
# [Sound]), as a KConfigXT schema in the kcfg folder: the settings pies read
# every group's schema from there (docs/settings-conventions.md).
install(FILES settings/ticktock-themes.kcfg DESTINATION ${KDE_INSTALL_KCFGDIR})
# The same file in the build's share/ folder, for the tests (XDG_DATA_DIRS).
configure_file(settings/ticktock-themes.kcfg "${PROJECT_BINARY_DIR}/share/config.kcfg/ticktock-themes.kcfg" COPYONLY)
