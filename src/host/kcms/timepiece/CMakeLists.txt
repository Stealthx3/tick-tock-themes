# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# System Settings → Workspace → Timepiece, and its Tray Apps sub-page.
kcmutils_add_qml_kcm(kcm_ticktock_timepiece SOURCES timepiece.cpp trayapps.cpp trayapps.h)
target_compile_definitions(kcm_ticktock_timepiece PRIVATE TRANSLATION_DOMAIN="kcm_ticktock_timepiece")
# Qt D-Bus: the tray apps come from the running Timepiece (org.ticktock.Timepiece).
target_link_libraries(kcm_ticktock_timepiece PRIVATE TickTockSettingsModule KF6::CoreAddons KF6::I18n KF6::ConfigCore Qt6::DBus Qt6::Gui)
