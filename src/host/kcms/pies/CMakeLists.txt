# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# System Settings → Tick-Tock → Pies.
find_package(KF6Service ${KF_MIN_VERSION} REQUIRED)
kcmutils_add_qml_kcm(kcm_ticktock_pies SOURCES pies.cpp)
target_compile_definitions(kcm_ticktock_pies PRIVATE TRANSLATION_DOMAIN="kcm_ticktock_pies")
target_link_libraries(kcm_ticktock_pies PRIVATE TickTockSettingsModule KF6::CoreAddons KF6::I18n KF6::Service)
