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
# the text color as Breeze's line icons are (ColorScheme-Text), and a link to
# it for each freedesktop name in icons/freedesktop.txt.
function(ticktock_ember_icon_theme_glyphs theme)
    file(GLOB _files CONFIGURE_DEPENDS "${TICKTOCK_EMBER_GLYPHS}/tt-*.svg")
    foreach(_file IN LISTS _files)
        get_filename_component(_name "${_file}" NAME_WE)
        string(REGEX REPLACE "^tt-" "" _key "${_name}")
        ticktock_ember_glyph_body(_body "${_key}")
        file(WRITE "${theme}/glyphs/tt-${_key}.svg"
            "${_ember_glyph_head}<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">\n ${_ember_glyph_style}\n <g class=\"ColorScheme-Text\" ${_ember_glyph_stroke}>${_body}</g>\n</svg>\n")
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
