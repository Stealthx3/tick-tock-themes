# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Ember's fonts (docs/fonts.md). In folders of their own under fonts/, where
# fontconfig finds them for every user, the lock screen's greeter and SDDM's
# included.
#
# Sora, the display face: the four faces Ember uses (the clock's ExtraLight,
# its AM or PM in Regular, the splash word and boot name in Light, window
# titles and the hub's name in SemiBold), for distributions that do not
# package Sora (Fedora 45). Where the distribution has it (fonts-sora on
# Debian 13 and Ubuntu 26.04 and 26.10), the package depends on that instead
# and leaves this off. The files are the ones in Ubuntu 26.04's fonts-sora
# 0+git20201221+ds-5, unchanged.
if(TICKTOCK_THEMES_SORA)
    install(FILES
        sora/Sora-ExtraLight.otf
        sora/Sora-Light.otf
        sora/Sora-Regular.otf
        sora/Sora-SemiBold.otf
        DESTINATION "${KDE_INSTALL_DATAROOTDIR}/fonts/tick-tock-sora")
    # The OFL asks for its text and the copyright notice with every copy.
    install(FILES "${PROJECT_SOURCE_DIR}/LICENSES/OFL-1.1.txt"
        DESTINATION "${KDE_INSTALL_DATAROOTDIR}/fonts/tick-tock-sora")
endif()

# Figtree, the text face: no distribution Tick-Tock supports packages it
# (Debian 13, Ubuntu 26.04 and 26.10, Fedora 45), so every package carries
# these, unchanged from Figtree's release (fonts/figtree/README.md).
if(TICKTOCK_THEMES_FIGTREE)
    file(GLOB _figtree_faces "${CMAKE_CURRENT_SOURCE_DIR}/figtree/*.ttf")
    install(FILES ${_figtree_faces} "${PROJECT_SOURCE_DIR}/LICENSES/OFL-1.1.txt"
        DESTINATION "${KDE_INSTALL_DATAROOTDIR}/fonts/tick-tock-figtree")
endif()
