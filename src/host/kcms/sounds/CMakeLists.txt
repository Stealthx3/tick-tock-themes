# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# System Settings → Colors & Themes → Tick-Tock Sounds.
kcmutils_add_qml_kcm(kcm_ticktock_sounds SOURCES sounds.cpp)
target_compile_definitions(kcm_ticktock_sounds PRIVATE TRANSLATION_DOMAIN="kcm_ticktock_sounds")
target_link_libraries(kcm_ticktock_sounds PRIVATE TickTockSettingsModule KF6::CoreAddons KF6::I18n)
