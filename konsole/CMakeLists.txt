# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Ember's Konsole profile: IBM Plex Mono, Ember's fixed-width face (artbook
# 5.20 p. 34; the maintainer, 2026-12-26). Konsole's built-in profile asks
# fontconfig for "Monospace", not for Plasma's fixed-width font, so Ember's
# global theme alone does not reach it. The GTK theme follower makes this
# Konsole's default while Ember is chosen (gtk/follower/emberfonts.h).
install(FILES TickTockEmber.profile DESTINATION "${KDE_INSTALL_DATADIR}/konsole")
