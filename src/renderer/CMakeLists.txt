# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# Renderer layer: QML module org.ticktock.themes. Depends on Qt and the core, never on Plasma.
ecm_add_qml_module(TickTockThemesQml URI "org.ticktock.themes" VERSION 0.1 GENERATE_PLUGIN_SOURCE)
target_sources(TickTockThemesQml PRIVATE moduleinfo.cpp moduleinfo.h)
target_link_libraries(TickTockThemesQml PRIVATE Qt6::Qml Qt6::Quick TickTock::ThemesCore)
ecm_finalize_qml_module(TickTockThemesQml DESTINATION ${KDE_INSTALL_QMLDIR})
