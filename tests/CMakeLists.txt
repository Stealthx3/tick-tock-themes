# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Test)
include(ECMAddTests)

# Milestone M0 placeholder test: the core reports the project version.
add_executable(themes_core_version_test core_version_test.cpp)
target_link_libraries(themes_core_version_test PRIVATE TickTock::ThemesCore)
target_compile_definitions(themes_core_version_test PRIVATE EXPECTED_VERSION="${PROJECT_VERSION}")
add_test(NAME tick-tock-themes.core.version COMMAND themes_core_version_test)

# The theme format, version 1: shipped themes, refusals, paths, versions.
ecm_add_test(theme_format_test.cpp
    TEST_NAME tick-tock-themes.core.theme_format
    LINK_LIBRARIES TickTock::ThemesCore Qt6::Core Qt6::Test)
target_compile_definitions(tick-tock-themes.core.theme_format PRIVATE THEMES_DIR="${PROJECT_SOURCE_DIR}/themes"
    V1_THEME="${CMAKE_CURRENT_SOURCE_DIR}/data/ember-v1.json")

# Milestone M6's exit check: the same strokes choose the same items in both
# themes, drawn by the real engine (tick-tock-pie-engine's QML module).
if(TICKTOCK_BUILD_RENDERER)
    include(${PROJECT_SOURCE_DIR}/cmake/pie-engine.cmake)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Quick)
    ecm_add_test(second_theme_test.cpp
        TEST_NAME tick-tock-themes.renderer.second_theme
        LINK_LIBRARIES Qt6::Quick Qt6::Test)
    target_compile_definitions(tick-tock-themes.renderer.second_theme PRIVATE
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
        TEST_MENU="${CMAKE_CURRENT_SOURCE_DIR}/data/test-home.json"
        TEST_CONTROLS_MENU="${CMAKE_CURRENT_SOURCE_DIR}/data/test-controls.json"
        PETAL_DIR="${PROJECT_SOURCE_DIR}/themes/petal")
    set_tests_properties(tick-tock-themes.renderer.second_theme PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 300)
    add_dependencies(tick-tock-themes.renderer.second_theme TickTockThemesQml TickTockPieEngineQml)
endif()

# Ember as a KDE color scheme: KColorScheme, the reader every KDE app and the
# Plasma style use, reads the generated file. Where KDE Frameworks' color
# scheme library is installed (not in the Plasma-free build).
if(TICKTOCK_THEMES_PLASMA)
    find_package(KF6ColorScheme ${KF_MIN_VERSION} QUIET)
    find_package(KF6Config ${KF_MIN_VERSION} QUIET)
    if(TARGET KF6::ColorScheme AND TARGET KF6::ConfigCore)
        find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Gui)
        ecm_add_test(plasma_color_scheme_test.cpp
            TEST_NAME tick-tock-themes.plasma.color_scheme
            LINK_LIBRARIES KF6::ColorScheme KF6::ConfigCore Qt6::Gui Qt6::Test)
        target_compile_definitions(tick-tock-themes.plasma.color_scheme PRIVATE
            COLOR_SCHEME="${CMAKE_BINARY_DIR}/plasma/color-schemes/TickTockEmber.colors")
        set_tests_properties(tick-tock-themes.plasma.color_scheme PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    else()
        message(STATUS "tick-tock-themes: KF6ColorScheme not found; the color scheme test is skipped")
    endif()
endif()
