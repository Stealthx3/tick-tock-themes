# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# System Settings → Apps & Windows → Tick-Tock Notifications.
kcmutils_add_qml_kcm(kcm_ticktock_notifications SOURCES notifications.cpp)
target_compile_definitions(kcm_ticktock_notifications PRIVATE TRANSLATION_DOMAIN="kcm_ticktock_notifications")
target_link_libraries(kcm_ticktock_notifications PRIVATE TickTockSettingsModule KF6::CoreAddons KF6::I18n)
