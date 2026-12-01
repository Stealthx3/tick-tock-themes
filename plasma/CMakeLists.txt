# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# Ember as a Plasma theme (maintainer decisions 13, 14 and 16, 2026-12-01;
# docs/plasma-theme.md). Data only, generated from themes/ember/theme.json at
# configure time so Ember has one source: no build dependency on Plasma.

set(_ember "${PROJECT_SOURCE_DIR}/themes/ember/theme.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_ember}")
file(READ "${_ember}" _ember_json)

# A color token ("#rrggbb" or "#rrggbbaa") as KConfig's "r,g,b", laid over
# `over` (a token too) when it is translucent.
function(ticktock_ember_rgb out token over)
    string(JSON _value GET "${_ember_json}" colors ${token})
    _ticktock_rgb_over(_rgb "${_value}" "${over}")
    set(${out} "${_rgb}" PARENT_SCOPE)
endfunction()

function(_ticktock_hex_channels out value)
    string(LENGTH "${value}" _len)
    if(NOT (_len EQUAL 7 OR _len EQUAL 9) OR NOT value MATCHES "^#[0-9a-fA-F]+$")
        message(FATAL_ERROR "Ember color '${value}' is not #rrggbb or #rrggbbaa")
    endif()
    set(_channels "")
    foreach(_at 1 3 5 7)
        if(_at LESS _len)
            string(SUBSTRING "${value}" ${_at} 2 _hex)
            math(EXPR _c "0x${_hex}")
        else()
            set(_c 255)
        endif()
        list(APPEND _channels ${_c})
    endforeach()
    set(${out} "${_channels}" PARENT_SCOPE)
endfunction()

function(_ticktock_rgb_over out value over)
    _ticktock_hex_channels(_fg "${value}")
    list(GET _fg 3 _a)
    if(_a LESS 255)
        string(JSON _under GET "${_ember_json}" colors ${over})
        _ticktock_hex_channels(_bg "${_under}")
    else()
        set(_bg ${_fg})
    endif()
    set(_rgb "")
    foreach(_i 0 1 2)
        list(GET _fg ${_i} _f)
        list(GET _bg ${_i} _b)
        math(EXPR _c "(${_f} * ${_a} + ${_b} * (255 - ${_a}) + 127) / 255")
        list(APPEND _rgb ${_c})
    endforeach()
    list(JOIN _rgb "," _joined)
    set(${out} "${_joined}" PARENT_SCOPE)
endfunction()

# ---- The color scheme, TickTockEmber (every KDE app, and the Plasma style's
# colors). Which token plays which role is a PLACEHOLDER mapping (docs/status.md,
# open point 24); roles Ember has no token for keep Breeze Dark's values.
ticktock_ember_rgb(EMBER_SURFACE surface surface)
ticktock_ember_rgb(EMBER_SURFACE_ALT fill surface)
ticktock_ember_rgb(EMBER_VIEW hub hub)
ticktock_ember_rgb(EMBER_VIEW_ALT fill hub)
ticktock_ember_rgb(EMBER_BUTTON raised raised)
ticktock_ember_rgb(EMBER_BUTTON_ALT fill raised)
ticktock_ember_rgb(EMBER_LABEL label surface)
ticktock_ember_rgb(EMBER_LABEL_MUTED labelMuted surface)
ticktock_ember_rgb(EMBER_LABEL_MUTED_VIEW labelMuted hub)
ticktock_ember_rgb(EMBER_LABEL_MUTED_BUTTON labelMuted raised)
ticktock_ember_rgb(EMBER_ACCENT accent accent)
ticktock_ember_rgb(EMBER_ACCENT_LABEL accentLabel accent)
ticktock_ember_rgb(EMBER_ACCENT_ALT link surface)
ticktock_ember_rgb(EMBER_VISITED link surface)
ticktock_ember_rgb(EMBER_NEGATIVE dangerLabel surface)
# The selection's muted text: the accent label at labelMuted's alpha, over the accent.
string(JSON _accent_label GET "${_ember_json}" colors accentLabel)
string(JSON _muted GET "${_ember_json}" colors labelMuted)
string(SUBSTRING "${_muted}" 7 2 _muted_alpha)
_ticktock_rgb_over(EMBER_ACCENT_LABEL_MUTED "${_accent_label}${_muted_alpha}" accent)

configure_file(color-schemes/TickTockEmber.colors.in
    "${CMAKE_CURRENT_BINARY_DIR}/color-schemes/TickTockEmber.colors" @ONLY)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/color-schemes/TickTockEmber.colors"
    DESTINATION "${KDE_INSTALL_DATADIR}/color-schemes")
