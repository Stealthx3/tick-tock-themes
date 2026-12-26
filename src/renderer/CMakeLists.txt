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
    soundbackend.cpp soundbackend.h
    loopsound.cpp loopsound.h
    soundgate.cpp soundgate.h
    wavcheck.cpp wavcheck.h
    themeicon.cpp themeicon.h
    iconsource.cpp iconsource.h
    appicons.cpp appicons.h
    defaultapps.cpp defaultapps.h
    texturefill.cpp texturefill.h
    plasmastyle.cpp plasmastyle.h
    themesettings.cpp themesettings.h
    settingbinding.cpp settingbinding.h
    rcfilewatch.cpp rcfilewatch.h
    globaltheme.cpp globaltheme.h
    lastcall.cpp lastcall.h
    busproperty.cpp busproperty.h
    systemfonts.cpp systemfonts.h
)
# ActiveTheme is the one active theme for every host (a singleton); ThemePalette
# is SystemPalette in the active theme's colors.
set_source_files_properties(ActiveTheme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
ecm_target_qml_sources(TickTockThemesQml SOURCES ThemedLook.qml ActiveTheme.qml ThemePalette.qml MorphRing.qml MorphPiece.qml MorphSweep.qml)
# Qt D-Bus: SoundGate follows Do not disturb and MPRIS players (rule 1.18).
target_link_libraries(TickTockThemesQml PRIVATE Qt6::Qml Qt6::Quick Qt6::DBus TickTock::ThemesCore)

# The "plasma" theme source reads the active Plasma style (plasmarc, its colors
# file, its Tick-Tock extras) with KDE Frameworks' KConfig and KColorScheme
# when they are there; without them it follows the application palette only.
if(TARGET KF6::ConfigCore AND TARGET KF6::ColorScheme)
    target_sources(TickTockThemesQml PRIVATE plasmaspeed.cpp plasmaspeed.h) # Plasma's animation speed
    target_link_libraries(TickTockThemesQml PRIVATE KF6::ConfigCore KF6::ColorScheme)
    target_compile_definitions(TickTockThemesQml PRIVATE TICKTOCK_THEMES_HAVE_KDE=1)
else()
    target_compile_definitions(TickTockThemesQml PRIVATE TICKTOCK_THEMES_HAVE_KDE=0)
endif()

# Feedback sounds play through Qt Multimedia's QSoundEffect when it is there
# (docs/status.md, "Check first"); without it the look stays silent.
if(TICKTOCK_THEMES_SOUND AND TARGET Qt6::Multimedia)
    target_sources(TickTockThemesQml PRIVATE sampleloader.cpp sampleloader.h)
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

# The morph from a pie to a control (MorphRing.qml): qrc:/ticktock-themes/shaders/.
# ModuleInfo.shaders says whether they are there.
if(TARGET Qt6::ShaderTools)
    qt6_add_shaders(TickTockThemesQml ticktock_themes_shaders
        PREFIX "/ticktock-themes"
        FILES shaders/morphring.frag shaders/morphpiece.frag shaders/morphsweep.frag
    )
    target_compile_definitions(TickTockThemesQml PRIVATE TICKTOCK_THEMES_HAVE_SHADERS=1)
    # The same compiled shaders as files: they are there exactly when the module
    # has them, so a package check can ask for share/tick-tock/shaders/morphring.frag.qsb.
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/.qsb/shaders/morphring.frag.qsb" "${CMAKE_CURRENT_BINARY_DIR}/.qsb/shaders/morphpiece.frag.qsb"
        "${CMAKE_CURRENT_BINARY_DIR}/.qsb/shaders/morphsweep.frag.qsb"
        DESTINATION ${KDE_INSTALL_DATADIR}/tick-tock/shaders)
else()
    target_compile_definitions(TickTockThemesQml PRIVATE TICKTOCK_THEMES_HAVE_SHADERS=0)
endif()

ecm_finalize_qml_module(TickTockThemesQml DESTINATION ${KDE_INSTALL_QMLDIR})

# The settings tick-tock-themes owns in ticktockrc ([Theme], [Animation],
# [Sound]), as a KConfigXT schema in the kcfg folder: the settings pies read
# every group's schema from there (docs/settings-conventions.md).
install(FILES settings/ticktock-themes.kcfg DESTINATION ${KDE_INSTALL_KCFGDIR})
# The same file in the build's share/ folder, for the tests (XDG_DATA_DIRS).
configure_file(settings/ticktock-themes.kcfg "${PROJECT_BINARY_DIR}/share/config.kcfg/ticktock-themes.kcfg" COPYONLY)

# Ember's slice icons, the artbook's own set (docs/icons.md), as tt-<key> in
# the hicolor theme so every pie resolves them by name; generated by
# tools/generate-glyphs.js. Also copied to the build's share/ for the tests.
file(GLOB _glyphs CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/icons/hicolor/scalable/actions/tt-*.svg")
install(FILES ${_glyphs} DESTINATION "${KDE_INSTALL_ICONDIR}/hicolor/scalable/actions")
file(COPY ${_glyphs} DESTINATION "${PROJECT_BINARY_DIR}/share/icons/hicolor/scalable/actions")

# Ember's app icons: the icon theme org.ticktock.ember (docs/app-icons.md),
# from icons/ember-apps, which tools/generate-app-icons.js writes. One file per
# drawing, and a link to it for each place it has in the theme: the names an app
# goes by (apps/scalable), and the kinds of apps (kinds), which are not part of
# the icon theme as Plasma reads it.
set(_apps "${PROJECT_SOURCE_DIR}/icons/ember-apps")
set(_icon_theme "${PROJECT_BINARY_DIR}/share/icons/org.ticktock.ember")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_apps}/aliases.txt")
file(GLOB _app_glyphs CONFIGURE_DEPENDS "${_apps}/glyphs/*.svg")
file(REMOVE_RECURSE "${_icon_theme}")
configure_file("${_apps}/index.theme" "${_icon_theme}/index.theme" COPYONLY)
file(COPY ${_app_glyphs} DESTINATION "${_icon_theme}/glyphs")
file(MAKE_DIRECTORY "${_icon_theme}/apps/scalable" "${_icon_theme}/kinds")
file(STRINGS "${_apps}/aliases.txt" _aliases REGEX "^[^#]")
foreach(_alias IN LISTS _aliases)
    string(REGEX MATCH "^(.+)\t(.+)$" _ "${_alias}")
    set(_to "glyphs/${CMAKE_MATCH_2}.svg")
    set(_from "${CMAKE_MATCH_1}.svg")
    string(REGEX REPLACE "[^/]+/" "../" _up "${_from}")
    string(REGEX REPLACE "[^/]+$" "" _up "${_up}")
    file(CREATE_LINK "${_up}${_to}" "${_icon_theme}/${_from}" SYMBOLIC)
endforeach()
# Ember's glyphs in the same icon theme, from the tt- files above: glyphs/tt-*
# and their freedesktop names (icons/freedesktop.txt, docs/icons.md).
include("${PROJECT_SOURCE_DIR}/cmake/EmberGlyphs.cmake")
ticktock_ember_icon_theme_glyphs("${_icon_theme}")
ticktock_ember_icon_theme_breeze("${_icon_theme}")
# The same names for IconSource: with Tick-Tock's own theme, a freedesktop name
# Ember has a glyph for draws the glyph, as in Plasma with Ember's icon theme.
ticktock_ember_list(_glyph_names freedesktop.txt)
set(_rows "")
foreach(_line IN LISTS _glyph_names)
    string(REGEX MATCH "^[a-z]+/scalable/([^\t]+)\t(.+)$" _ "${_line}")
    string(APPEND _rows "    {\"${CMAKE_MATCH_1}\", \"${CMAKE_MATCH_2}\"},\n")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/emberglyphnames.inc"
    CONTENT "// Generated from icons/freedesktop.txt: a freedesktop name, the tt- glyph it is.\n${_rows}")
target_include_directories(TickTockThemesQml PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
install(DIRECTORY "${_icon_theme}" DESTINATION "${KDE_INSTALL_ICONDIR}")
