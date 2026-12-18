# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# Ember as a Plasma theme (maintainer decisions 13, 14 and 16, 2026-12-01;
# docs/plasma-theme.md). Data only, generated from themes/ember/theme.json at
# configure time so Ember has one source: no build dependency on Plasma.

set(_ember "${PROJECT_SOURCE_DIR}/themes/ember/theme.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_ember}")
file(READ "${_ember}" _ember_json)
# Generated into a share/ folder laid out as installed, so tests can point
# XDG_DATA_DIRS at it.
set(_data "${PROJECT_BINARY_DIR}/share")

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

configure_file(color-schemes/TickTockEmber.colors.in "${_data}/color-schemes/TickTockEmber.colors" @ONLY)
install(FILES "${_data}/color-schemes/TickTockEmber.colors"
    DESTINATION "${KDE_INSTALL_DATADIR}/color-schemes")

# ---- The Plasma style, org.ticktock.ember (plasmashell's surfaces: the folder
# card, widget frames, edit mode, panels). Breeze's SVGs in Ember's colors, as
# Breeze Dark is Breeze's SVGs in its own colors.
set(_style_src "${CMAKE_CURRENT_SOURCE_DIR}/desktoptheme/org.ticktock.ember")
set(_style "${_data}/plasma/desktoptheme/org.ticktock.ember")
configure_file("${_style_src}/metadata.json" "${_style}/metadata.json" @ONLY)
configure_file("${_style_src}/plasmarc" "${_style}/plasmarc" COPYONLY)
# Its own SVGs: KWin's outline (the tiling preview) and the widget card.
foreach(_svg translucentbackground background)
    configure_file("${_style_src}/widgets/${_svg}.svg" "${_style}/widgets/${_svg}.svg" COPYONLY)
endforeach()
configure_file("${_data}/color-schemes/TickTockEmber.colors" "${_style}/colors" COPYONLY)
# Its icons: the system icons Plasma looks up in the style first, Ember's
# glyphs from the tt- files (icons/plasma-style.txt, docs/icons.md).
include("${PROJECT_SOURCE_DIR}/cmake/EmberGlyphs.cmake")
file(REMOVE_RECURSE "${_style}/icons")
ticktock_ember_style_icons("${_style}")

# The Tick-Tock extras (decision 16): what Plasma has no slot for, read by the
# shell in the `plasma` theme source and ignored by stock Plasma. A version 3
# theme with no colors (they come from the Plasma style): Ember's shape,
# texture, motion, feedback sounds and ambiance, with its sounds beside it.
string(JSON _extras REMOVE "${_ember_json}" colors)
string(JSON _extras SET "${_extras}" version 3)
string(JSON _extras SET "${_extras}" description
    "\"Tick-Tock's extras for the Ember Plasma style: Ember's shape, texture, motion and sound. Colors come from the Plasma style.\"")
file(CONFIGURE OUTPUT "${_style}/ticktock/theme.json" CONTENT "${_extras}\n" @ONLY)
file(GLOB _ember_sounds CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/themes/ember/sounds/*.wav")
file(COPY ${_ember_sounds} DESTINATION "${_style}/ticktock/sounds")

install(DIRECTORY "${_style}" DESTINATION "${KDE_INSTALL_DATADIR}/plasma/desktoptheme")

# ---- The sound theme, org.ticktock.ember (freedesktop sound theme spec): the
# desktop's event sounds in Ember's voice. Which Ember sound plays for which
# event is a PLACEHOLDER mapping (docs/status.md, open point 24); events Ember
# has no sound for (warnings, errors, battery, alarms) inherit Ocean's.
# A global theme cannot choose the sound theme: the session or the user sets
# kdeglobals [Sounds] Theme=org.ticktock.ember.
set(TICKTOCK_EMBER_SOUND_EVENTS
    # Ember event        freedesktop sound names
    "notificationArrive  message-new-instant message-highlight message-attention dialog-information dialog-question"
    "select              completion-success outcome-success theme-demo"
    "open                desktop-login service-login"
    "cancel              desktop-logout service-logout"
    "flip                device-added power-plug"
    "flipOff             device-removed power-unplug"
    "detent              audio-volume-change"
    "notch               bell bell-window-system"
)
set(_sound_theme "${_data}/sounds/org.ticktock.ember")
configure_file(sounds/index.theme "${_sound_theme}/index.theme" COPYONLY)
foreach(_line IN LISTS TICKTOCK_EMBER_SOUND_EVENTS)
    string(REGEX REPLACE " +" ";" _words "${_line}")
    list(POP_FRONT _words _event)
    string(JSON _file GET "${_ember_json}" sounds feedback ${_event} file)
    foreach(_name IN LISTS _words)
        configure_file("${PROJECT_SOURCE_DIR}/themes/ember/${_file}" "${_sound_theme}/stereo/${_name}.wav" COPYONLY)
    endforeach()
endforeach()
install(DIRECTORY "${_sound_theme}" DESTINATION "${KDE_INSTALL_SOUNDDIR}")

# ---- The global themes (look-and-feel packages), from one source:
#   org.ticktock.ember.desktop        Tick-Tock Ember
#   org.ticktock.ember.still.desktop  Tick-Tock Ember Still, the accessibility
#                                     version: the same, with reduced motion
# Each applies the color scheme, the Plasma style, the app icons and its own
# splash together, with Breeze's cursors, and Breeze's global theme as its
# fallback.
# The splash (startup/) is the same in both but for TICKTOCK_STILL, the one
# motion switch; either can also be picked alone, as the splash screen.
set(_lnf_src "${CMAKE_CURRENT_SOURCE_DIR}/look-and-feel/ember")
set(_startup "${PROJECT_SOURCE_DIR}/startup")
file(GLOB _dial_files CONFIGURE_DEPENDS "${_startup}/dial/*.qml" "${_startup}/dial/*.js")
file(GLOB _dial_images CONFIGURE_DEPENDS "${_startup}/dial/images/*")
function(ticktock_global_theme LNF_ID LNF_NAME LNF_DESCRIPTION TICKTOCK_STILL)
    set(_lnf "${_data}/plasma/look-and-feel/${LNF_ID}")
    configure_file("${_lnf_src}/metadata.json.in" "${_lnf}/metadata.json" @ONLY)
    configure_file("${_lnf_src}/contents/defaults.in" "${_lnf}/contents/defaults" @ONLY)
    # Ember's own previews (live walk LW-76: Breeze's were shown): its home pie
    # on the artbook plates' backdrop, drawn by tools/render-state; and its
    # splash, half filled.
    configure_file("${_lnf_src}/contents/previews/preview.png" "${_lnf}/contents/previews/preview.png" COPYONLY)
    configure_file("${_lnf_src}/contents/previews/fullscreenpreview.jpg" "${_lnf}/contents/previews/fullscreenpreview.jpg" COPYONLY)
    configure_file("${_lnf_src}/contents/previews/splash-${TICKTOCK_STILL}.png" "${_lnf}/contents/previews/splash.png" COPYONLY)
    configure_file("${_startup}/splash/Splash.qml.in" "${_lnf}/contents/splash/Splash.qml" @ONLY)
    configure_file("${_startup}/splash/TickTockMotion.qml" "${_lnf}/contents/splash/TickTockMotion.qml" COPYONLY)
    file(COPY ${_dial_files} DESTINATION "${_lnf}/contents/splash/dial")
    file(COPY ${_dial_images} DESTINATION "${_lnf}/contents/splash/dial/images")
    install(DIRECTORY "${_lnf}" DESTINATION "${KDE_INSTALL_DATADIR}/plasma/look-and-feel")
endfunction()
ticktock_global_theme(org.ticktock.ember.desktop "Tick-Tock Ember"
    "Ember, Tick-Tock's default look, across the whole desktop: smoked glass and one warm amber accent" false)
ticktock_global_theme(org.ticktock.ember.still.desktop "Tick-Tock Ember Still"
    "Ember with reduced motion, for accessibility: the same look, with a startup screen that fades and fills but does not move" true)

# ---- The boot splash (Plymouth), `ember` and `ember-still`, from startup/plymouth
# and the same numbers. Installing it selects nothing (docs/boot-splash.md). Each
# theme has its own copy of the pictures: the initramfs takes the theme's folder.
include("${_startup}/plymouth/numbers.cmake")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_startup}/plymouth/numbers.cmake")
file(GLOB _boot_images CONFIGURE_DEPENDS "${_startup}/plymouth/images/*.png" "${_startup}/dial/images/wallpaper-dim*.png")
set(TICKTOCK_PLYMOUTH_DIR "${KDE_INSTALL_FULL_DATADIR}/plymouth/themes" CACHE PATH "Where Plymouth's themes are installed")
function(ticktock_boot_splash BOOT_ID BOOT_NAME BOOT_DESCRIPTION BOOT_STILL)
    set(BOOT_DIR "${TICKTOCK_PLYMOUTH_DIR}/${BOOT_ID}")
    set(_boot "${_data}/plymouth/themes/${BOOT_ID}")
    configure_file("${_startup}/plymouth/ember.plymouth.in" "${_boot}/${BOOT_ID}.plymouth" @ONLY)
    configure_file("${_startup}/plymouth/ember.script.in" "${_boot}/${BOOT_ID}.script" @ONLY)
    file(COPY ${_boot_images} DESTINATION "${_boot}")
    install(DIRECTORY "${_boot}" DESTINATION "${TICKTOCK_PLYMOUTH_DIR}")
endfunction()
ticktock_boot_splash(ember "Tick-Tock Ember"
    "Ember's clock dial: its ticks fill as the system starts" 0)
ticktock_boot_splash(ember-still "Tick-Tock Ember Still"
    "Ember's clock dial with reduced motion, for accessibility: it fills, but nothing moves" 1)

# What draws the system's name for them, run when the package is set up and when
# the name changes (docs/boot-splash.md). Qt GUI only, without a display.
if(TARGET Qt6::Gui)
    set(TICKTOCK_BOOT_HELPER_DIR "${CMAKE_INSTALL_PREFIX}/libexec/tick-tock" CACHE PATH "Where boot-splash-name is installed")
    add_executable(boot-splash-name "${_startup}/plymouth/boot-splash-name.cpp")
    target_link_libraries(boot-splash-name PRIVATE Qt6::Gui)
    target_compile_definitions(boot-splash-name PRIVATE
        THEMES_DIR="${TICKTOCK_PLYMOUTH_DIR}"
        NAME_HEIGHT=${NAME_HEIGHT} NAME_BASELINE=${NAME_BASELINE} NAME_WIDTH=${NAME_WIDTH}
        NAME_SIZE=${NAME_SIZE} NAME_LEAST=${NAME_LEAST} NAME_SPACING=${NAME_SPACING} NAME_COLOR=${NAME_COLOR})
    install(TARGETS boot-splash-name RUNTIME DESTINATION "${TICKTOCK_BOOT_HELPER_DIR}")
endif()

# ---- The login screen (SDDM with Qt 6), `ticktock-ember` and
# `ticktock-ember-still`, from startup/login and the same dial: each named as
# the global theme it belongs to, with its version. Installing it selects
# nothing (docs/login-screen.md). A theme's folder is all SDDM reads, so each has
# its own copy.
file(GLOB _login_files CONFIGURE_DEPENDS "${_startup}/login/*.qml" "${_startup}/login/theme.conf")
file(GLOB _login_images CONFIGURE_DEPENDS "${_startup}/login/images/*")
set(TICKTOCK_SDDM_DIR "${KDE_INSTALL_FULL_DATADIR}/sddm/themes" CACHE PATH "Where SDDM's themes are installed")
function(ticktock_login_screen LOGIN_ID LOGIN_NAME LOGIN_DESCRIPTION TICKTOCK_STILL)
    set(_login "${_data}/sddm/themes/${LOGIN_ID}")
    configure_file("${_startup}/login/metadata.desktop.in" "${_login}/metadata.desktop" @ONLY)
    configure_file("${_startup}/login/Main.qml.in" "${_login}/Main.qml" @ONLY)
    configure_file("${_startup}/login/preview-${TICKTOCK_STILL}.png" "${_login}/preview.png" COPYONLY)
    file(COPY ${_login_files} DESTINATION "${_login}")
    file(COPY ${_login_images} DESTINATION "${_login}/images")
    file(COPY ${_dial_files} DESTINATION "${_login}/dial")
    file(COPY ${_dial_images} DESTINATION "${_login}/dial/images")
    install(DIRECTORY "${_login}" DESTINATION "${TICKTOCK_SDDM_DIR}")
endfunction()
ticktock_login_screen(ticktock-ember "Tick-Tock Ember"
    "Ember's clock dial: it comes from the boot splash and goes on to the desktop" false)
ticktock_login_screen(ticktock-ember-still "Tick-Tock Ember Still"
    "Ember's login screen with reduced motion, for accessibility: it fades, nothing moves" true)
