# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# System Settings → Tick-Tock → The Table.
kcmutils_add_qml_kcm(kcm_ticktock_table SOURCES table.cpp)
target_compile_definitions(kcm_ticktock_table PRIVATE TRANSLATION_DOMAIN="kcm_ticktock_table")
target_link_libraries(kcm_ticktock_table PRIVATE TickTockSettingsModule KF6::CoreAddons KF6::I18n)
