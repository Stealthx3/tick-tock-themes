# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# Ember for GTK apps (docs/gtk-theme.md): the GTK theme TickTockEmber, Breeze
# GTK (breeze-gtk/, an unchanged copy) built with Ember's color scheme the way
# Breeze GTK builds Breeze Dark, so GTK apps look as KDE apps do under Ember;
# libadwaita's colors from the same scheme; and the follower, the kded module
# that selects the theme through kde-gtk-config while TickTockEmber is the
# color scheme. Installing selects nothing.

set(_scheme "${PROJECT_BINARY_DIR}/share/color-schemes/TickTockEmber.colors")
if(NOT EXISTS "${_scheme}")
    message(FATAL_ERROR "gtk/ needs the TickTockEmber color scheme from plasma/ (TICKTOCK_THEMES_PLASMA)")
endif()

set(TICKTOCK_GTK_THEME TickTockEmber)
set(_theme "${PROJECT_BINARY_DIR}/share/themes/${TICKTOCK_GTK_THEME}")
set(_work "${CMAKE_CURRENT_BINARY_DIR}/work")
set(_breeze "${CMAKE_CURRENT_SOURCE_DIR}/breeze-gtk")
set(_ember "${CMAKE_CURRENT_SOURCE_DIR}/ember")

# ---- The scheme's colors, as kde-gtk-config reads them ("#rrggbb").
file(STRINGS "${_scheme}" _lines)
set(_group "")
foreach(_line IN LISTS _lines)
    if(_line MATCHES "^\\[(.*)\\]$")
        set(_group "${CMAKE_MATCH_1}")
        string(REPLACE "][" "_" _group "${_group}")
        string(REPLACE "Colors:" "" _group "${_group}")
    elseif(_line MATCHES "^([A-Za-z]+)=([0-9]+),([0-9]+),([0-9]+)$")
        set(_hex "#")
        foreach(_c ${CMAKE_MATCH_2} ${CMAKE_MATCH_3} ${CMAKE_MATCH_4})
            math(EXPR _c "${_c}" OUTPUT_FORMAT HEXADECIMAL)
            string(SUBSTRING "${_c}" 2 -1 _c)
            string(LENGTH "${_c}" _n)
            if(_n EQUAL 1)
                set(_c "0${_c}")
            endif()
            string(APPEND _hex "${_c}")
        endforeach()
        string(TOLOWER "${_hex}" _hex)
        set("_scheme_${_group}_${CMAKE_MATCH_1}" "${_hex}")
    endif()
endforeach()
function(_ember_color out key)
    if(NOT DEFINED "_scheme_${key}")
        message(FATAL_ERROR "TickTockEmber.colors has no ${key}")
    endif()
    set(${out} "${_scheme_${key}}" PARENT_SCOPE)
endfunction()
# a mixed into b by t (0..1), as KColorUtils::mix and GTK's mix() do.
function(_ember_mix out a b t)
    set(_hex "#")
    foreach(_at 1 3 5)
        string(SUBSTRING "${a}" ${_at} 2 _x)
        string(SUBSTRING "${b}" ${_at} 2 _y)
        math(EXPR _x "0x${_x}")
        math(EXPR _y "0x${_y}")
        math(EXPR _c "(${_x} * (100 - ${t}) + ${_y} * ${t} + 50) / 100" OUTPUT_FORMAT HEXADECIMAL)
        string(SUBSTRING "${_c}" 2 -1 _c)
        string(LENGTH "${_c}" _n)
        if(_n EQUAL 1)
            set(_c "0${_c}")
        endif()
        string(APPEND _hex "${_c}")
    endforeach()
    set(${out} "${_hex}" PARENT_SCOPE)
endfunction()

_ember_color(WINDOW_BG Window_BackgroundNormal)
_ember_color(WINDOW_FG Window_ForegroundNormal)
_ember_color(VIEW_BG View_BackgroundNormal)
_ember_color(VIEW_FG View_ForegroundNormal)
_ember_color(HEADER_BG Header_BackgroundNormal)
_ember_color(HEADER_FG Header_ForegroundNormal)
_ember_color(HEADER_BACKDROP Header_Inactive_BackgroundNormal)
_ember_color(HEADER_BACKDROP_FG Header_Inactive_ForegroundNormal)
_ember_color(ACCENT Button_DecorationFocus)
_ember_color(SELECTION_BG Selection_BackgroundNormal)
_ember_color(SELECTION_FG Selection_ForegroundNormal)
set(ACCENT_FG "${SELECTION_FG}")
_ember_color(NEGATIVE View_ForegroundNegative)
_ember_color(NEUTRAL View_ForegroundNeutral)
_ember_color(POSITIVE View_ForegroundPositive)
# Frames: the window's text at 20 % over its background, kde-gtk-config's
# default frame contrast.
_ember_mix(BORDERS "${WINDOW_BG}" "${WINDOW_FG}" 20)

# libadwaita's colors; its controls are added below, and the follower copies
# the result into ~/.config/gtk-4.0.
configure_file("${_ember}/libadwaita-colors.css.in" "${_work}/libadwaita-colors.css" @ONLY)

# ---- Building it, as Breeze GTK's build_theme.sh does: render_assets.py reads
# the color scheme and writes the color variables (_global.scss), the pictures
# and GTK 2's gtkrc; sassc compiles GTK 3's and GTK 4's sheets. GTK 4's is
# rewritten for GTK 4.16 and later (modernize-gtk4.py). Ember is dark only, so
# gtk-dark.css is the same sheet: GTK 4 does not fall back to gtk.css when an
# app prefers dark.
find_program(SASSC_EXECUTABLE sassc)
find_package(Python3 COMPONENTS Interpreter)
find_package(KF6ColorScheme ${KF_MIN_VERSION} QUIET)
find_package(KF6Config ${KF_MIN_VERSION} QUIET)
find_package(Qt6 ${QT_MIN_VERSION} QUIET COMPONENTS Gui)
set(_missing "")
if(NOT TARGET KF6::ColorScheme OR NOT TARGET KF6::ConfigCore OR NOT TARGET Qt6::Gui)
    list(APPEND _missing "KDE Frameworks' KColorScheme and KConfig")
endif()
if(NOT SASSC_EXECUTABLE)
    list(APPEND _missing "sassc")
endif()
if(Python3_Interpreter_FOUND)
    execute_process(COMMAND "${Python3_EXECUTABLE}" -c "import cairo"
        RESULT_VARIABLE _cairo OUTPUT_QUIET ERROR_QUIET)
    if(NOT _cairo EQUAL 0)
        list(APPEND _missing "Python's cairo module (python3-cairo, python-cairo)")
    endif()
else()
    list(APPEND _missing "Python 3")
endif()
if(_missing)
    list(JOIN _missing ", " _missing)
    if(TICKTOCK_THEMES_GTK STREQUAL "AUTO")
        message(STATUS "tick-tock-themes: the GTK theme is NOT built: missing ${_missing}")
        return()
    endif()
    message(FATAL_ERROR "tick-tock-themes: the GTK theme needs ${_missing} (or -DTICKTOCK_THEMES_GTK=OFF)")
endif()

# The colors kde-gtk-config would hand Breeze GTK for the scheme, so the theme
# is whole without its colors.css (gtk-colors.cpp).
add_executable(ticktock_gtk_colors "${_ember}/gtk-colors.cpp")
target_link_libraries(ticktock_gtk_colors PRIVATE Qt6::Gui KF6::ColorScheme KF6::ConfigCore)
add_custom_command(OUTPUT "${_work}/scss/_ember-colors.scss"
    COMMAND ticktock_gtk_colors "${_scheme}" "${_work}/scss/_ember-colors.scss"
    DEPENDS ticktock_gtk_colors "${_scheme}"
    COMMENT "The colors kde-gtk-config gives Breeze GTK for TickTockEmber"
    VERBATIM)

# The sheets' entry files: Breeze GTK's own (gtkN/gtk.scss), with Ember's
# corner radius set after Breeze's functions (8 px, the artbook's dropdowns and
# list rows: Breeze's corners all use it), then the colors kde-gtk-config would
# add (_ember-colors.scss) and Ember's controls (ember/_controls.scss). Read
# from Breeze's file, so a Breeze update that adds a widget is followed.
foreach(_v 3 4)
    file(READ "${_breeze}/gtk${_v}/gtk.scss" _entry)
    foreach(_anchor "@import \"../functions\";" "@import \"../colors\";" "@import \"widgets/")
        string(FIND "${_entry}" "${_anchor}" _at)
        if(_at EQUAL -1)
            message(FATAL_ERROR "breeze-gtk/gtk${_v}/gtk.scss no longer has ${_anchor}: update gtk/CMakeLists.txt")
        endif()
    endforeach()
    string(REPLACE "@import \"../functions\";"
        "@import \"${_breeze}/functions\";\n$r: 8px; // Ember's control corner (docs/gtk-theme.md)\n$gtk: ${_v};" _entry "${_entry}")
    string(REPLACE "@import \"../colors\";" "@import \"${_breeze}/colors\";" _entry "${_entry}")
    string(REPLACE "@import \"widgets/" "@import \"${_breeze}/gtk${_v}/widgets/" _entry "${_entry}")
    string(REPLACE "@import \"applications/" "@import \"${_breeze}/gtk${_v}/applications/" _entry "${_entry}")
    string(APPEND _entry "\n// Ember\n@import \"ember-colors\";\n@import \"${_ember}/controls\";\n")
    set(_old "")
    if(EXISTS "${_work}/scss/gtk${_v}.scss")
        file(READ "${_work}/scss/gtk${_v}.scss" _old)
    endif()
    if(NOT _old STREQUAL _entry)
        file(WRITE "${_work}/scss/gtk${_v}.scss" "${_entry}")
    endif()
endforeach()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_breeze}/gtk3/gtk.scss" "${_breeze}/gtk4/gtk.scss")
# libadwaita's controls: the same layer, alone (user CSS outranks libadwaita's
# sheet and the theme's alike, so it reads the same in both).
file(WRITE "${_work}/scss/libadwaita.scss.new"
    "@import \"global\";\n@import \"${_breeze}/functions\";\n$gtk: 4;\n$libadwaita: true;\n@import \"ember-colors\";\n@import \"${_ember}/controls\";\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -E copy_if_different
    "${_work}/scss/libadwaita.scss.new" "${_work}/scss/libadwaita.scss")

file(GLOB_RECURSE _sources CONFIGURE_DEPENDS "${_breeze}/*" "${_ember}/*.scss" "${_ember}/assets/*")
set(_outputs
    "${_theme}/gtk-2.0/gtkrc"
    "${_theme}/gtk-3.0/gtk.css" "${_theme}/gtk-3.0/gtk-dark.css"
    "${_theme}/gtk-4.0/gtk.css" "${_theme}/gtk-4.0/gtk-dark.css"
    "${_theme}/libadwaita/ember.css")
add_custom_command(OUTPUT ${_outputs}
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${_theme}/assets" "${_theme}/gtk-2.0" "${_theme}/gtk-3.0" "${_theme}/gtk-4.0" "${_theme}/libadwaita"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${_theme}/gtk-2.0" "${_theme}/gtk-3.0" "${_theme}/gtk-4.0"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${_breeze}/gtk2" "${_theme}/gtk-2.0"
    COMMAND "${Python3_EXECUTABLE}" "${_breeze}/render_assets.py" -c "${_scheme}" -b "${_scheme}"
        -a "${_theme}/assets" -g "${_theme}/gtk-2.0" -G "${_work}/scss"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${_breeze}/assets" "${_theme}/assets"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${_ember}/assets" "${_theme}/assets"
    COMMAND "${SASSC_EXECUTABLE}" -I "${_work}/scss" "${_work}/scss/gtk3.scss" "${_theme}/gtk-3.0/gtk.css"
    COMMAND "${SASSC_EXECUTABLE}" -I "${_work}/scss" "${_work}/scss/gtk4.scss" "${_work}/gtk4.css"
    COMMAND "${Python3_EXECUTABLE}" "${_ember}/modernize-gtk4.py" "${_work}/gtk4.css" "${_theme}/gtk-4.0/gtk.css"
    COMMAND "${SASSC_EXECUTABLE}" -I "${_work}/scss" "${_work}/scss/libadwaita.scss" "${_work}/libadwaita-controls.css"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${_theme}/libadwaita"
    COMMAND "${Python3_EXECUTABLE}" "${_ember}/modernize-gtk4.py" --drop-defines --prepend "${_work}/libadwaita-colors.css"
        "${_work}/libadwaita-controls.css" "${_theme}/libadwaita/ember.css"
    COMMAND "${CMAKE_COMMAND}" -E copy "${_theme}/gtk-3.0/gtk.css" "${_theme}/gtk-3.0/gtk-dark.css"
    COMMAND "${CMAKE_COMMAND}" -E copy "${_theme}/gtk-4.0/gtk.css" "${_theme}/gtk-4.0/gtk-dark.css"
    DEPENDS ${_sources} "${_scheme}" "${_work}/scss/_ember-colors.scss" "${_work}/scss/gtk3.scss" "${_work}/scss/gtk4.scss" "${_work}/scss/libadwaita.scss" "${_work}/libadwaita-colors.css" "${_ember}/modernize-gtk4.py"
    COMMENT "Building the GTK theme ${TICKTOCK_GTK_THEME} from Breeze GTK and TickTockEmber.colors"
    VERBATIM)
add_custom_target(ticktock_gtk_theme ALL DEPENDS ${_outputs})

install(DIRECTORY "${_theme}" DESTINATION "${KDE_INSTALL_DATADIR}/themes")

# ---- The follower (kded module): needs KDE Frameworks' D-Bus addons and
# KConfig, and GIO for gsettings (GTK's font); no Plasma library.
find_package(KF6DBusAddons ${KF_MIN_VERSION} QUIET)
find_package(KF6CoreAddons ${KF_MIN_VERSION} QUIET)
find_package(KF6Config ${KF_MIN_VERSION} QUIET)
find_package(Qt6 ${QT_MIN_VERSION} QUIET COMPONENTS DBus)
find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(GIO QUIET IMPORTED_TARGET gio-2.0)
endif()
if(TARGET KF6::DBusAddons AND TARGET KF6::CoreAddons AND TARGET KF6::ConfigCore AND TARGET Qt6::DBus AND TARGET PkgConfig::GIO)
    add_subdirectory(follower)
else()
    message(STATUS "tick-tock-themes: KF6DBusAddons, KF6CoreAddons, KF6Config or GIO (gio-2.0) not found; the GTK theme follower (kded module) is not built")
endif()
