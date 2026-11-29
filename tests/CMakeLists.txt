# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# Milestone M0 placeholder test: the core reports the project version.
add_executable(themes_core_version_test core_version_test.cpp)
target_link_libraries(themes_core_version_test PRIVATE TickTock::ThemesCore)
target_compile_definitions(themes_core_version_test PRIVATE EXPECTED_VERSION="${PROJECT_VERSION}")
add_test(NAME tick-tock-themes.core.version COMMAND themes_core_version_test)
