# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Sora, Ember's display face (docs/fonts.md): the two faces the lock screen's
# clock uses, for distributions that do not package Sora (Fedora 45). Where the
# distribution has it (fonts-sora on Debian 13 and Ubuntu 26.04), the package
# depends on that instead and leaves this off. The files are the ones in
# Ubuntu 26.04's fonts-sora 0+git20201221+ds-5, unchanged.
#
# In a folder of its own under fonts/, where fontconfig finds it for every
# user, the lock screen's greeter and SDDM's included.
install(FILES
    sora/Sora-ExtraLight.otf
    sora/Sora-Regular.otf
    DESTINATION "${KDE_INSTALL_DATAROOTDIR}/fonts/tick-tock-sora")
# The OFL asks for its text and the copyright notice with every copy.
install(FILES "${PROJECT_SOURCE_DIR}/LICENSES/OFL-1.1.txt"
    DESTINATION "${KDE_INSTALL_DATAROOTDIR}/fonts/tick-tock-sora")
