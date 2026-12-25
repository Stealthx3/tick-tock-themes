# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# System Settings → Input & Output → Pie input.
kcmutils_add_qml_kcm(kcm_ticktock_input SOURCES input.cpp)
target_compile_definitions(kcm_ticktock_input PRIVATE TRANSLATION_DOMAIN="kcm_ticktock_input")
target_link_libraries(kcm_ticktock_input PRIVATE TickTockSettingsModule KF6::CoreAddons KF6::I18n)
