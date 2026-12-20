# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Ember's part of the lock screen. The lock screen itself is in tick-tock-shell:
# kscreenlocker takes it from Plasma's shell package, not from a global theme. It
# is drawn with the login screen's own dial, field, picture and pills, and gets
# them from here when the shell is built, so the two cannot drift apart
# (docs/login-screen.md, "The lock screen").

set(TICKTOCK_EMBER_STARTUP "${CMAKE_CURRENT_LIST_DIR}/../startup")

# Copies them to `dest`, laid out as the login screen has them, and again when
# one of them changes.
function(ticktock_ember_lock_screen_parts dest)
    file(GLOB _parts RELATIVE "${TICKTOCK_EMBER_STARTUP}" CONFIGURE_DEPENDS
        "${TICKTOCK_EMBER_STARTUP}/dial/*.qml" "${TICKTOCK_EMBER_STARTUP}/dial/*.js" "${TICKTOCK_EMBER_STARTUP}/dial/images/*")
    foreach(_file Avatar.qml LoginField.qml LoginPill.qml
            images/arrow.png images/arrow-dark.png images/eye.png images/eye-off.png images/keyboard.png images/person.png)
        list(APPEND _parts "login/${_file}")
    endforeach()
    file(REMOVE_RECURSE "${dest}")
    foreach(_file IN LISTS _parts)
        string(REGEX REPLACE "^login/" "" _to "${_file}")
        configure_file("${TICKTOCK_EMBER_STARTUP}/${_file}" "${dest}/${_to}" COPYONLY)
    endforeach()
endfunction()
