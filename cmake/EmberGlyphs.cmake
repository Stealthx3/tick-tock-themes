# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Ember's glyphs have one source: icons/hicolor/scalable/actions/tt-<key>.svg
# (docs/icons.md). The icon theme and the Plasma style get theirs from those
# files at configure time, so the sets cannot drift apart.

set(TICKTOCK_EMBER_GLYPHS "${PROJECT_SOURCE_DIR}/icons/hicolor/scalable/actions")

# The drawing inside tt-<key>.svg, in currentColor.
function(ticktock_ember_glyph_body out key)
    set(_file "${TICKTOCK_EMBER_GLYPHS}/tt-${key}.svg")
    if(NOT EXISTS "${_file}")
        message(FATAL_ERROR "Ember has no glyph tt-${key} (${_file})")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_file}")
    file(READ "${_file}" _svg)
    string(REGEX REPLACE "^.*stroke-linejoin=\"round\">" "" _body "${_svg}")
    string(REGEX REPLACE "</svg>[ \n]*$" "" _body "${_body}")
    string(REPLACE "#000000" "currentColor" _body "${_body}")
    set(${out} "${_body}" PARENT_SCOPE)
endfunction()

# The lines of an icons/ list, without comments.
function(ticktock_ember_list out name)
    set(_list "${PROJECT_SOURCE_DIR}/icons/${name}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_list}")
    file(STRINGS "${_list}" _lines REGEX "^[^#]")
    set(${out} "${_lines}" PARENT_SCOPE)
endfunction()

# REUSE-IgnoreStart
set(_ember_glyph_head "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!-- SPDX-FileCopyrightText: Tick-Tock contributors -->\n<!-- SPDX-License-Identifier: GPL-2.0-or-later -->\n")
# REUSE-IgnoreEnd
set(_ember_glyph_style "<style type=\"text/css\" id=\"current-color-scheme\">.ColorScheme-Text { color: #e9edf3; }</style>")
set(_ember_glyph_stroke "fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\" stroke-linecap=\"round\" stroke-linejoin=\"round\"")

# Every tt- glyph into the icon theme at `theme` as glyphs/tt-<key>.svg, in
# the text color as Breeze's line icons are (ColorScheme-Text), and links to
# it: one under its own name, so a tt- icon drawn by Plasma or a settings page
# takes the text color instead of hicolor's black, and one for each freedesktop
# name in icons/freedesktop.txt.
function(ticktock_ember_icon_theme_glyphs theme)
    file(MAKE_DIRECTORY "${theme}/actions/scalable")
    file(GLOB _files CONFIGURE_DEPENDS "${TICKTOCK_EMBER_GLYPHS}/tt-*.svg")
    foreach(_file IN LISTS _files)
        get_filename_component(_name "${_file}" NAME_WE)
        string(REGEX REPLACE "^tt-" "" _key "${_name}")
        ticktock_ember_glyph_body(_body "${_key}")
        file(WRITE "${theme}/glyphs/tt-${_key}.svg"
            "${_ember_glyph_head}<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">\n ${_ember_glyph_style}\n <g class=\"ColorScheme-Text\" ${_ember_glyph_stroke}>${_body}</g>\n</svg>\n")
        file(CREATE_LINK "../../glyphs/tt-${_key}.svg" "${theme}/actions/scalable/tt-${_key}.svg" SYMBOLIC)
    endforeach()
    ticktock_ember_list(_names freedesktop.txt)
    foreach(_line IN LISTS _names)
        if(NOT _line MATCHES "^([a-z]+)/scalable/([^\t]+)\t(.+)$")
            message(FATAL_ERROR "icons/freedesktop.txt: '${_line}' is not <context>/scalable/<name><tab><glyph>")
        endif()
        if(NOT EXISTS "${theme}/glyphs/tt-${CMAKE_MATCH_3}.svg")
            message(FATAL_ERROR "icons/freedesktop.txt: ${CMAKE_MATCH_2} names tt-${CMAKE_MATCH_3}, which Ember does not have")
        endif()
        file(MAKE_DIRECTORY "${theme}/${CMAKE_MATCH_1}/scalable")
        file(CREATE_LINK "../../glyphs/tt-${CMAKE_MATCH_3}.svg" "${theme}/${CMAKE_MATCH_1}/scalable/${CMAKE_MATCH_2}.svg" SYMBOLIC)
    endforeach()
endfunction()

# Breeze's icons that Ember's shorter names would hide (icons/breeze-names.txt;
# tools/update-breeze-names.py says why), as links to Breeze's own files in
# breeze/<context>/<size>, and those folders in the theme's index.theme. The
# links are relative: Breeze's icon theme is beside Ember's. Where Breeze lacks
# one, the link leads nowhere, and the name finds Ember's shorter one as before.
function(ticktock_ember_icon_theme_breeze theme)
    ticktock_ember_list(_names breeze-names.txt)
    set(_folders "")
    foreach(_name IN LISTS _names)
        if(NOT _name MATCHES "^([a-z]+)/([0-9]+)/[^/]+$")
            message(FATAL_ERROR "icons/breeze-names.txt: '${_name}' is not <context>/<size>/<name>")
        endif()
        set(_folder "breeze/${CMAKE_MATCH_1}/${CMAKE_MATCH_2}")
        if(NOT _folder IN_LIST _folders)
            list(APPEND _folders "${_folder}")
            file(MAKE_DIRECTORY "${theme}/${_folder}")
        endif()
        file(CREATE_LINK "../../../../breeze/${_name}.svg" "${theme}/breeze/${_name}.svg" SYMBOLIC)
    endforeach()
    file(READ "${theme}/index.theme" _index)
    foreach(_folder IN LISTS _folders)
        string(FIND "${_index}" "\n[${_folder}]\n" _at)
        if(_at EQUAL -1)
            message(FATAL_ERROR "icons/ember-apps/index.theme has no [${_folder}] (icons/breeze-names.txt)")
        endif()
    endforeach()
endfunction()

# The Plasma style's icons/<file>.svg from icons/plasma-style.txt: one element
# per icon name, each a 24 by 24 cell (its bounds) with the glyph in it.
function(ticktock_ember_style_icons style)
    ticktock_ember_list(_lines plasma-style.txt)
    set(_files "")
    foreach(_line IN LISTS _lines)
        if(NOT _line MATCHES "^([a-z-]+)\t([^\t]+)\t(.+)$")
            message(FATAL_ERROR "icons/plasma-style.txt: '${_line}' is not <file><tab><element><tab><glyph>")
        endif()
        set(_f "${CMAKE_MATCH_1}")
        set(_element "${CMAKE_MATCH_2}")
        ticktock_ember_glyph_body(_body "${CMAKE_MATCH_3}")
        if(NOT _f IN_LIST _files)
            list(APPEND _files "${_f}")
            set(_count_${_f} 0)
            set(_elements_${_f} "")
        endif()
        math(EXPR _x "${_count_${_f}} * 24")
        string(APPEND _elements_${_f} " <g id=\"${_element}\" transform=\"translate(${_x} 0)\"><path d=\"M0 0h24v24H0z\" fill=\"none\"/><g class=\"ColorScheme-Text\" ${_ember_glyph_stroke}>${_body}</g></g>\n")
        math(EXPR _count_${_f} "${_count_${_f}} + 1")
    endforeach()
    foreach(_f IN LISTS _files)
        math(EXPR _width "${_count_${_f}} * 24")
        file(WRITE "${style}/icons/${_f}.svg"
            "${_ember_glyph_head}<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"${_width}\" height=\"24\" viewBox=\"0 0 ${_width} 24\">\n ${_ember_glyph_style}\n${_elements_${_f}}</svg>\n")
    endforeach()
endfunction()
