# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# System Settings → Tick-Tock → The Timepiece.
kcmutils_add_qml_kcm(kcm_ticktock_timepiece SOURCES timepiece.cpp)
target_compile_definitions(kcm_ticktock_timepiece PRIVATE TRANSLATION_DOMAIN="kcm_ticktock_timepiece")
target_link_libraries(kcm_ticktock_timepiece PRIVATE TickTockSettingsModule KF6::CoreAddons KF6::I18n)
