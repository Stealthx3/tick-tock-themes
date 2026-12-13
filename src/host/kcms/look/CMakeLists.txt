# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# System Settings → Tick-Tock → Look and Sound.
kcmutils_add_qml_kcm(kcm_ticktock_look SOURCES look.cpp appappearance.cpp appappearance.h)
target_compile_definitions(kcm_ticktock_look PRIVATE TRANSLATION_DOMAIN="kcm_ticktock_look")
target_link_libraries(kcm_ticktock_look PRIVATE TickTockSettingsModule KF6::CoreAddons KF6::I18n KF6::ConfigCore)
