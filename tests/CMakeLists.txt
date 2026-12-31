# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Test)
include(ECMAddTests)

# A test that opens a pie claims the session-wide one-pie name
# (org.ticktock.ActivePie, tick-tock-pie-engine docs/one-pie.md). On a shared
# session bus, two such tests that run at once (ctest -j) close each other's
# pies mid-test; the one whose pie closed then reads a level that is gone and
# crashes, and a real open pie on that bus would close too. These tests run
# with no session bus, as in CI, so nothing outside the test can close its
# pie (as tick-tock-controls' controlhost_test does).
set(_no_session_bus "DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent/ticktock-test-bus")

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

# The shipped sounds themselves: format, DC, peak, rumble, fades and loudness
# (tools/generate-theme-assets.py makes them).
ecm_add_test(theme_assets_test.cpp
    TEST_NAME tick-tock-themes.core.theme_assets
    LINK_LIBRARIES Qt6::Core Qt6::Test)
target_compile_definitions(tick-tock-themes.core.theme_assets PRIVATE THEMES_DIR="${PROJECT_SOURCE_DIR}/themes")

# A static pie's layout and its edit operations (pielayout.h).
ecm_add_test(pie_layout_test.cpp
    TEST_NAME tick-tock-themes.core.pie_layout
    LINK_LIBRARIES TickTock::ThemesCore Qt6::Core Qt6::Test)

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
        PETAL_DIR="${PROJECT_SOURCE_DIR}/themes/petal"
        ICONS_DIR="${PROJECT_BINARY_DIR}/share/icons")
    # The test sets its own fresh XDG_CONFIG_HOME for every run (initTestCase).
    set_tests_properties(tick-tock-themes.renderer.second_theme PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;${_no_session_bus}"
        TIMEOUT 300)
    add_dependencies(tick-tock-themes.renderer.second_theme TickTockThemesQml TickTockPieEngineQml)
endif()

# The morph's ring, on Qt's null graphics backend with a real render thread (no
# GPU), and once more on the software renderer, where it must say it can't draw.
if(TICKTOCK_BUILD_RENDERER)
    add_executable(morph_ring_test morph_ring_test.cpp)
    target_link_libraries(morph_ring_test PRIVATE Qt6::Quick Qt6::Test)
    target_compile_definitions(morph_ring_test PRIVATE QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin")
    add_dependencies(morph_ring_test TickTockThemesQml TickTockPieEngineQml)
    add_test(NAME tick-tock-themes.renderer.morph_ring COMMAND morph_ring_test)
    set_tests_properties(tick-tock-themes.renderer.morph_ring PROPERTIES TIMEOUT 120
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=rhi;QSG_RHI_BACKEND=null;QSG_RENDER_LOOP=threaded")
    add_test(NAME tick-tock-themes.renderer.morph_ring_software COMMAND morph_ring_test)
    set_tests_properties(tick-tock-themes.renderer.morph_ring_software PROPERTIES TIMEOUT 120
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

    # The whole morph in the real look, the same two ways.
    add_executable(morph_look_test morph_look_test.cpp rebuildwatch.h)
    target_link_libraries(morph_look_test PRIVATE Qt6::Quick Qt6::Test)
    target_compile_definitions(morph_look_test PRIVATE QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin" PETAL_DIR="${PROJECT_SOURCE_DIR}/themes/petal")
    add_dependencies(morph_look_test TickTockThemesQml TickTockPieEngineQml)
    add_test(NAME tick-tock-themes.renderer.morph_look COMMAND morph_look_test)
    set_tests_properties(tick-tock-themes.renderer.morph_look PROPERTIES TIMEOUT 240
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=rhi;QSG_RHI_BACKEND=null;QSG_RENDER_LOOP=threaded;${_no_session_bus}")
    add_test(NAME tick-tock-themes.renderer.morph_look_software COMMAND morph_look_test)
    set_tests_properties(tick-tock-themes.renderer.morph_look_software PROPERTIES TIMEOUT 240
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;${_no_session_bus}")
endif()

# A texture fill out of sight costs nothing: a settled zoom changes every
# slice's, and Ember hides them all. The fill is built into the test.
if(TICKTOCK_BUILD_RENDERER)
    add_executable(texture_fill_test texture_fill_test.cpp ${PROJECT_SOURCE_DIR}/src/renderer/texturefill.cpp ${PROJECT_SOURCE_DIR}/src/renderer/texturefill.h)
    target_include_directories(texture_fill_test PRIVATE ${PROJECT_SOURCE_DIR}/src/renderer)
    target_link_libraries(texture_fill_test PRIVATE Qt6::Quick Qt6::Test)
    target_compile_definitions(texture_fill_test PRIVATE PETAL_DIR="${PROJECT_SOURCE_DIR}/themes/petal")
    add_test(NAME tick-tock-themes.renderer.texture_fill COMMAND texture_fill_test)
    set_tests_properties(tick-tock-themes.renderer.texture_fill PROPERTIES TIMEOUT 60
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=rhi;QSG_RHI_BACKEND=null;QSG_RENDER_LOOP=threaded")
endif()

# When an icon is drawn again at a new size, and what it shows until then.
if(TICKTOCK_BUILD_RENDERER)
    add_executable(icon_pictures_test icon_pictures_test.cpp)
    target_link_libraries(icon_pictures_test PRIVATE Qt6::Quick Qt6::Test)
    target_compile_definitions(icon_pictures_test PRIVATE QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin")
    add_dependencies(icon_pictures_test TickTockThemesQml)
    add_test(NAME tick-tock-themes.renderer.icon_pictures COMMAND icon_pictures_test)
    set_tests_properties(tick-tock-themes.renderer.icon_pictures PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# The look makes no items for a reel's items.
if(TICKTOCK_BUILD_RENDERER)
    add_executable(reel_items_test reel_items_test.cpp)
    target_link_libraries(reel_items_test PRIVATE Qt6::Quick Qt6::Test)
    target_compile_definitions(reel_items_test PRIVATE QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin")
    add_dependencies(reel_items_test TickTockThemesQml TickTockPieEngineQml)
    add_test(NAME tick-tock-themes.renderer.reel_items COMMAND reel_items_test)
    set_tests_properties(tick-tock-themes.renderer.reel_items PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;${_no_session_bus}" TIMEOUT 120)
endif()

# A dimmed slice that is chosen says why.
if(TICKTOCK_BUILD_RENDERER)
    add_executable(refused_look_test refused_look_test.cpp)
    target_link_libraries(refused_look_test PRIVATE Qt6::Quick Qt6::Test)
    target_compile_definitions(refused_look_test PRIVATE QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin")
    add_dependencies(refused_look_test TickTockThemesQml TickTockPieEngineQml)
    add_test(NAME tick-tock-themes.renderer.refused_look COMMAND refused_look_test)
    set_tests_properties(tick-tock-themes.renderer.refused_look PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;${_no_session_bus}" TIMEOUT 120)
endif()

# FeedbackSounds and its gate (rule 1.18), and the Ambiance volume setting. On
# a private session bus when dbus-run-session is there (the gate's D-Bus part
# is skipped without a bus).
if(TICKTOCK_BUILD_RENDERER)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS DBus Gui Qml)
    add_executable(feedback_sounds_test feedback_sounds_test.cpp)
    target_link_libraries(feedback_sounds_test PRIVATE Qt6::DBus Qt6::Gui Qt6::Qml Qt6::Test)
    find_package(KF6Config ${KF_MIN_VERSION} QUIET)
    target_compile_definitions(feedback_sounds_test PRIVATE
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
        THEMES_DIR="${PROJECT_SOURCE_DIR}/themes"
        HAVE_KCONFIG=$<BOOL:${KF6Config_FOUND}>)
    find_program(DBUS_RUN_SESSION dbus-run-session)
    if(DBUS_RUN_SESSION)
        add_test(NAME tick-tock-themes.renderer.feedback_sounds COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:feedback_sounds_test>)
    else()
        add_test(NAME tick-tock-themes.renderer.feedback_sounds COMMAND feedback_sounds_test)
    endif()
    set_tests_properties(tick-tock-themes.renderer.feedback_sounds PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_dependencies(feedback_sounds_test TickTockThemesQml)

    # FeedbackSounds through a sound backend (src/renderer/soundbackend.h):
    # a fake one, found by TICKTOCK_SOUND_PLUGIN.
    add_library(fake_sound_backend MODULE fake_sound_backend.cpp ${PROJECT_SOURCE_DIR}/src/renderer/soundbackend.h)
    target_include_directories(fake_sound_backend PRIVATE ${PROJECT_SOURCE_DIR}/src/renderer)
    target_link_libraries(fake_sound_backend PRIVATE Qt6::Core)
    add_executable(feedback_backend_test feedback_backend_test.cpp)
    target_link_libraries(feedback_backend_test PRIVATE Qt6::Gui Qt6::Qml Qt6::Test)
    target_compile_definitions(feedback_backend_test PRIVATE
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
        THEMES_DIR="${PROJECT_SOURCE_DIR}/themes"
        FAKE_PLUGIN="$<TARGET_FILE:fake_sound_backend>")
    add_test(NAME tick-tock-themes.renderer.feedback_backend COMMAND feedback_backend_test)
    set_tests_properties(tick-tock-themes.renderer.feedback_backend PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_dependencies(feedback_backend_test TickTockThemesQml fake_sound_backend)
endif()

# Ember's app icons: the icon theme, and the icon item that draws from it.
if(TICKTOCK_BUILD_RENDERER)
    add_executable(app_icons_test app_icons_test.cpp)
    target_link_libraries(app_icons_test PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Test)
    target_compile_definitions(app_icons_test PRIVATE
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
        ICONS_DIR="${PROJECT_BINARY_DIR}/share/icons"
        ALIASES="${PROJECT_SOURCE_DIR}/icons/ember-apps/aliases.txt"
        THEMES_DIR="${PROJECT_SOURCE_DIR}/themes"
        HAVE_KCONFIG=$<BOOL:${KF6Config_FOUND}>)
    add_test(NAME tick-tock-themes.renderer.app_icons COMMAND app_icons_test)
    set_tests_properties(tick-tock-themes.renderer.app_icons PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_dependencies(app_icons_test TickTockThemesQml)
endif()

# A slice that starts an app draws the app's icon from the theme (appId).
if(TICKTOCK_BUILD_RENDERER)
    add_executable(app_slice_icons_test app_slice_icons_test.cpp)
    target_link_libraries(app_slice_icons_test PRIVATE Qt6::Gui Qt6::Quick Qt6::Test)
    target_compile_definitions(app_slice_icons_test PRIVATE
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
        ICONS_DIR="${PROJECT_BINARY_DIR}/share/icons")
    add_dependencies(app_slice_icons_test TickTockThemesQml TickTockPieEngineQml)
    add_test(NAME tick-tock-themes.renderer.app_slice_icons COMMAND app_slice_icons_test)
    set_tests_properties(tick-tock-themes.renderer.app_slice_icons PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;${_no_session_bus}" TIMEOUT 120)
endif()

# Ember's glyphs: every one the artbook's icon set draws, and the same set in
# the icon theme and the Plasma style (docs/icons.md).
find_package(Qt6Svg ${QT_MIN_VERSION} QUIET)
if(TICKTOCK_BUILD_RENDERER AND TARGET Qt6::Svg)
    add_executable(glyph_parity_test glyph_parity_test.cpp)
    target_link_libraries(glyph_parity_test PRIVATE Qt6::Gui Qt6::Svg Qt6::Test)
    target_compile_definitions(glyph_parity_test PRIVATE
        SOURCE_DIR="${PROJECT_SOURCE_DIR}"
        ICONS_DIR="${PROJECT_BINARY_DIR}/share/icons"
        STYLE_DIR="${PROJECT_BINARY_DIR}/share/plasma/desktoptheme/org.ticktock.ember")
    add_test(NAME tick-tock-themes.renderer.glyph_parity COMMAND glyph_parity_test)
    set_tests_properties(tick-tock-themes.renderer.glyph_parity PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
endif()

# Every slice of the home pie's levels draws Ember's glyph (tt-), in the pie
# and in the clock's fan, and follows a change of theme with the pie open.
if(TICKTOCK_BUILD_RENDERER)
    add_executable(home_level_icons_test home_level_icons_test.cpp)
    target_link_libraries(home_level_icons_test PRIVATE Qt6::Gui Qt6::Quick Qt6::Test)
    target_compile_definitions(home_level_icons_test PRIVATE
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
        ICONS_DIR="${PROJECT_BINARY_DIR}/share/icons"
        HAVE_KCONFIG=$<BOOL:${KF6Config_FOUND}>)
    add_dependencies(home_level_icons_test TickTockThemesQml TickTockPieEngineQml)
    add_test(NAME tick-tock-themes.renderer.home_level_icons COMMAND home_level_icons_test)
    set_tests_properties(tick-tock-themes.renderer.home_level_icons PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 180)
endif()

# What that backend's stream plays, without a sound server: in every build.
ecm_add_test(sound_mixer_test.cpp ${PROJECT_SOURCE_DIR}/src/host/sound-pipewire/soundmixer.cpp
    TEST_NAME tick-tock-themes.host.sound_mixer
    LINK_LIBRARIES Qt6::Core Qt6::Test)
target_include_directories(tick-tock-themes.host.sound_mixer PRIVATE ${PROJECT_SOURCE_DIR}/src/host/sound-pipewire)

# The native PipeWire backend (host layer), where libpipewire is installed.
if(TARGET ticktock_sound_pipewire)
    ecm_add_test(sound_pipewire_test.cpp ${PROJECT_SOURCE_DIR}/src/renderer/soundbackend.h
        TEST_NAME tick-tock-themes.host.sound_pipewire
        LINK_LIBRARIES Qt6::Core Qt6::Test)
    target_include_directories(tick-tock-themes.host.sound_pipewire PRIVATE ${PROJECT_SOURCE_DIR}/src/renderer)
    target_compile_definitions(tick-tock-themes.host.sound_pipewire PRIVATE
        PIPEWIRE_PLUGIN="$<TARGET_FILE:ticktock_sound_pipewire>"
        THEMES_DIR="${PROJECT_SOURCE_DIR}/themes")
    add_dependencies(tick-tock-themes.host.sound_pipewire ticktock_sound_pipewire)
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
            COLOR_SCHEME="${PROJECT_BINARY_DIR}/share/color-schemes/TickTockEmber.colors"
            PLASMA_STYLE_COLORS="${PROJECT_BINARY_DIR}/share/plasma/desktoptheme/org.ticktock.ember/colors")
        set_tests_properties(tick-tock-themes.plasma.color_scheme PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
        # Qt's own answer under the KDE platform theme (plasma-integration),
        # where it is installed: Ember applied in a private config.
        add_executable(plasma_dark_test plasma_dark_test.cpp)
        target_link_libraries(plasma_dark_test PRIVATE Qt6::Gui)
        target_compile_definitions(plasma_dark_test PRIVATE
            COLOR_SCHEME="${PROJECT_BINARY_DIR}/share/color-schemes/TickTockEmber.colors")
        add_test(NAME tick-tock-themes.plasma.dark COMMAND plasma_dark_test)
        set_tests_properties(tick-tock-themes.plasma.dark PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" SKIP_RETURN_CODE 77)
    else()
        message(STATUS "tick-tock-themes: KF6ColorScheme not found; the color scheme test is skipped")
    endif()
endif()

# The Plasma style's Tick-Tock extras (decision 16): the core reads them as a
# version 3 theme with Ember's colors and the sounds beside it.
if(TICKTOCK_THEMES_PLASMA)
    ecm_add_test(plasma_extras_test.cpp
        TEST_NAME tick-tock-themes.plasma.extras
        LINK_LIBRARIES TickTock::ThemesCore Qt6::Core Qt6::Test)
    target_compile_definitions(tick-tock-themes.plasma.extras PRIVATE
        PLASMA_STYLE="${PROJECT_BINARY_DIR}/share/plasma/desktoptheme/org.ticktock.ember")
endif()

# The Plasma style as plasmashell loads it, with KSvg: Ember's colors, and
# Breeze's frames for the SVGs it does not carry. Where KSvg and Breeze's
# Plasma style are installed (not in the Plasma-free build).
if(TICKTOCK_THEMES_PLASMA)
    find_package(KF6Svg ${KF_MIN_VERSION} QUIET)
    if(TARGET KF6::Svg)
        find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Gui)
        ecm_add_test(plasma_style_test.cpp
            TEST_NAME tick-tock-themes.plasma.style
            LINK_LIBRARIES KF6::Svg Qt6::Gui Qt6::Test)
        set_tests_properties(tick-tock-themes.plasma.style PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;XDG_DATA_DIRS=${PROJECT_BINARY_DIR}/share:/usr/local/share:/usr/share")
    else()
        message(STATUS "tick-tock-themes: KF6Svg not found; the Plasma style test is skipped")
    endif()
endif()

# The sound theme: Ember's sounds under freedesktop event names, Ocean for the
# rest.
if(TICKTOCK_THEMES_PLASMA)
    ecm_add_test(plasma_sound_theme_test.cpp
        TEST_NAME tick-tock-themes.plasma.sound_theme
        LINK_LIBRARIES TickTock::ThemesCore Qt6::Core Qt6::Test)
    target_compile_definitions(tick-tock-themes.plasma.sound_theme PRIVATE
        SOUND_THEME="${PROJECT_BINARY_DIR}/share/sounds/org.ticktock.ember"
        EMBER_DIR="${PROJECT_SOURCE_DIR}/themes/ember")
endif()

# The global theme as Plasma loads it (KPackage's Plasma/LookAndFeel
# structure, from plasma-workspace): its defaults name Ember's color scheme
# and Plasma style, and the screens it does not carry come from Breeze's.
# Where KPackage and KConfig are installed; skipped at run time without
# plasma-workspace.
if(TICKTOCK_THEMES_PLASMA)
    find_package(KF6Package ${KF_MIN_VERSION} QUIET)
    find_package(KF6Config ${KF_MIN_VERSION} QUIET)
    if(TARGET KF6::Package AND TARGET KF6::ConfigCore)
        ecm_add_test(plasma_global_theme_test.cpp
            TEST_NAME tick-tock-themes.plasma.global_theme
            LINK_LIBRARIES KF6::Package KF6::ConfigCore Qt6::Core Qt6::Test)
        set_tests_properties(tick-tock-themes.plasma.global_theme PROPERTIES
            ENVIRONMENT "XDG_DATA_DIRS=${PROJECT_BINARY_DIR}/share:/usr/local/share:/usr/share")
    else()
        message(STATUS "tick-tock-themes: KF6Package not found; the global theme test is skipped")
    endif()
endif()

# The Plasma splash in both global themes (startup/), driven as ksplashqml
# drives it. Skipped at run time without Kirigami.
if(TICKTOCK_THEMES_PLASMA AND TICKTOCK_BUILD_RENDERER)
    add_executable(startup_splash_test startup_splash_test.cpp)
    target_link_libraries(startup_splash_test PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Test)
    target_compile_definitions(startup_splash_test PRIVATE
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
        PACKAGES="${PROJECT_BINARY_DIR}/share/plasma/look-and-feel"
        THEMES_DIR="${PROJECT_SOURCE_DIR}/themes"
        GEOMETRY="${PROJECT_SOURCE_DIR}/startup/dial/Geometry.js"
        HAVE_KCONFIG=$<BOOL:${KF6Config_FOUND}>)
    add_test(NAME tick-tock-themes.plasma.startup_splash COMMAND startup_splash_test)
    set_tests_properties(tick-tock-themes.plasma.startup_splash PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_dependencies(startup_splash_test TickTockThemesQml)
endif()

# The boot splash's themes, and the program that draws the system's name for
# them, run as a package's script runs it.
if(TARGET boot-splash-name)
    add_executable(boot_splash_test boot_splash_test.cpp)
    target_link_libraries(boot_splash_test PRIVATE Qt6::Gui Qt6::Test)
    target_compile_definitions(boot_splash_test PRIVATE
        BOOT_SPLASH_NAME="$<TARGET_FILE:boot-splash-name>"
        PLYMOUTH_THEMES="${PROJECT_BINARY_DIR}/share/plymouth/themes")
    add_test(NAME tick-tock-themes.plasma.boot_splash COMMAND boot_splash_test)
    set_tests_properties(tick-tock-themes.plasma.boot_splash PROPERTIES TIMEOUT 120)
    add_dependencies(boot_splash_test boot-splash-name)
endif()

# The login screen (SDDM), with stand-ins for what SDDM gives a theme.
if(TICKTOCK_THEMES_PLASMA AND TICKTOCK_BUILD_RENDERER)
    add_executable(login_screen_test login_screen_test.cpp)
    target_link_libraries(login_screen_test PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Test)
    target_compile_definitions(login_screen_test PRIVATE
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
        LOGIN_KEYBOARD_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
        SDDM_THEMES="${PROJECT_BINARY_DIR}/share/sddm/themes")
    add_test(NAME tick-tock-themes.plasma.login_screen COMMAND login_screen_test)
    set_tests_properties(tick-tock-themes.plasma.login_screen PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
endif()

# What the lock screen in tick-tock-shell takes from here, copied as it does.
if(TICKTOCK_BUILD_RENDERER)
    include("${PROJECT_SOURCE_DIR}/cmake/EmberLockScreen.cmake")
    ticktock_ember_lock_screen_parts("${CMAKE_CURRENT_BINARY_DIR}/lock-screen-parts")
    add_executable(lock_screen_parts_test lock_screen_parts_test.cpp)
    target_link_libraries(lock_screen_parts_test PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Test)
    target_compile_definitions(lock_screen_parts_test PRIVATE
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
        PARTS="${CMAKE_CURRENT_BINARY_DIR}/lock-screen-parts"
        HAVE_KCONFIG=$<BOOL:${KF6Config_FOUND}>)
    add_test(NAME tick-tock-themes.plasma.lock_screen_parts COMMAND lock_screen_parts_test)
    set_tests_properties(tick-tock-themes.plasma.lock_screen_parts PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_dependencies(lock_screen_parts_test TickTockThemesQml)
endif()

# Themes' settings schema (src/renderer/settings/ticktock-themes.kcfg), read at
# run time with KConfigLoader as the settings pies read every group's schema.
# Where KDE Frameworks' KConfigGui is installed.
find_package(KF6Config ${KF_MIN_VERSION} QUIET COMPONENTS Gui)
if(TARGET KF6::ConfigGui)
    ecm_add_test(settings_schema_test.cpp
        TEST_NAME tick-tock-themes.settings.schema
        LINK_LIBRARIES KF6::ConfigGui KF6::ConfigCore Qt6::Test)
    target_compile_definitions(tick-tock-themes.settings.schema PRIVATE
        THEMES_KCFG="${PROJECT_SOURCE_DIR}/src/renderer/settings/ticktock-themes.kcfg")
else()
    message(STATUS "tick-tock-themes: KF6ConfigGui not found; the settings schema test is skipped")
endif()

# The global animation speed is Plasma's: the order it is read in, and the
# one-time copy of [Animation] AllEffects (src/renderer/plasmaspeed.h).
if(TARGET KF6::ConfigCore)
    ecm_add_test(plasma_speed_test.cpp ${PROJECT_SOURCE_DIR}/src/renderer/plasmaspeed.cpp
        TEST_NAME tick-tock-themes.renderer.plasma_speed
        LINK_LIBRARIES KF6::ConfigCore Qt6::Test)
    target_include_directories(tick-tock-themes.renderer.plasma_speed PRIVATE ${PROJECT_SOURCE_DIR}/src/renderer)
endif()

# SettingBinding: one ticktockrc key as a control binding, through its
# owner's schema (docs/settings-map.md).
if(TICKTOCK_BUILD_RENDERER)
    ecm_add_test(settings_binding_test.cpp
        TEST_NAME tick-tock-themes.settings.binding
        LINK_LIBRARIES Qt6::Qml Qt6::Test)
    target_compile_definitions(tick-tock-themes.settings.binding PRIVATE
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
        TEST_SCHEMA="${CMAKE_CURRENT_SOURCE_DIR}/data/test-settings.kcfg")
    set_tests_properties(tick-tock-themes.settings.binding PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;XDG_DATA_DIRS=${PROJECT_BINARY_DIR}/share:/usr/local/share:/usr/share")
    add_dependencies(tick-tock-themes.settings.binding TickTockThemesQml)
endif()

# System Settings → Appearance & Style → Pie Animations (kcm_ticktock_look),
# driven as System Settings drives it (the host layer).
if(TICKTOCK_BUILD_HOST AND TARGET kcm_ticktock_look)
    find_package(KF6KCMUtils ${KF_MIN_VERSION} REQUIRED)
    find_package(KF6CoreAddons ${KF_MIN_VERSION} REQUIRED)
    ecm_add_test(settings_module_test.cpp
        TEST_NAME tick-tock-themes.host.settings_module
        LINK_LIBRARIES KF6::KCMUtilsQuick KF6::CoreAddons Qt6::Quick Qt6::Test)
    target_compile_definitions(tick-tock-themes.host.settings_module PRIVATE
        LOOK_KCM="$<TARGET_FILE:kcm_ticktock_look>"
        STUB_NOTIFICATIONS_KCFG="${CMAKE_CURRENT_SOURCE_DIR}/data/stub-notificationssettings.kcfg"
        THEMES_KCFG="${PROJECT_SOURCE_DIR}/src/renderer/settings/ticktock-themes.kcfg"
        STUB_TABLE_KCFG="${CMAKE_CURRENT_SOURCE_DIR}/data/stub-table.kcfg"
        STUB_PIE_KCFG="${CMAKE_CURRENT_SOURCE_DIR}/data/stub-ticktock-pie.kcfg"
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin")
    set_tests_properties(tick-tock-themes.host.settings_module PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_dependencies(tick-tock-themes.host.settings_module kcm_ticktock_look TickTockThemesQml)
endif()

# System Settings → Colors & Themes → Tick-Tock Sounds.
if(TICKTOCK_BUILD_HOST AND TARGET kcm_ticktock_sounds)
    ecm_add_test(settings_sounds_test.cpp
        TEST_NAME tick-tock-themes.host.settings_sounds
        LINK_LIBRARIES KF6::KCMUtilsQuick KF6::CoreAddons Qt6::Quick Qt6::Test)
    target_compile_definitions(tick-tock-themes.host.settings_sounds PRIVATE
        SOUNDS_KCM="$<TARGET_FILE:kcm_ticktock_sounds>"
        THEMES_KCFG="${PROJECT_SOURCE_DIR}/src/renderer/settings/ticktock-themes.kcfg"
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin")
    set_tests_properties(tick-tock-themes.host.settings_sounds PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_dependencies(tick-tock-themes.host.settings_sounds kcm_ticktock_sounds TickTockThemesQml)
endif()

# System Settings → Workspace → Pies.
if(TICKTOCK_BUILD_HOST AND TARGET kcm_ticktock_pies)
    ecm_add_test(settings_pies_test.cpp
        TEST_NAME tick-tock-themes.host.settings_pies
        LINK_LIBRARIES KF6::KCMUtilsQuick KF6::CoreAddons Qt6::Quick Qt6::Test)
    target_compile_definitions(tick-tock-themes.host.settings_pies PRIVATE
        PIES_KCM="$<TARGET_FILE:kcm_ticktock_pies>"
        STUB_MENUS_KCFG="${CMAKE_CURRENT_SOURCE_DIR}/data/stub-contextmenusettings.kcfg"
        STUB_HOME_KCFG="${CMAKE_CURRENT_SOURCE_DIR}/data/stub-homesettings.kcfg"
        STUB_INPUT_KCFG="${CMAKE_CURRENT_SOURCE_DIR}/data/stub-ticktock-input.kcfg"
        PIE_DESCRIPTOR="${CMAKE_CURRENT_SOURCE_DIR}/data/pie-table.json"
        QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
        STUB_PIE_KCFG="${CMAKE_CURRENT_SOURCE_DIR}/data/stub-ticktock-pie.kcfg")
    set_tests_properties(tick-tock-themes.host.settings_pies PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;${_no_session_bus}")
    add_dependencies(tick-tock-themes.host.settings_pies kcm_ticktock_pies TickTockThemesQml TickTockPieEngineQml)
endif()

# System Settings → Workspace → Timepiece.
if(TICKTOCK_BUILD_HOST AND TARGET kcm_ticktock_timepiece)
    ecm_add_test(settings_timepiece_test.cpp
        TEST_NAME tick-tock-themes.host.settings_timepiece
        LINK_LIBRARIES KF6::KCMUtilsQuick KF6::CoreAddons Qt6::Quick Qt6::Test)
    target_compile_definitions(tick-tock-themes.host.settings_timepiece PRIVATE
        TIMEPIECE_KCM="$<TARGET_FILE:kcm_ticktock_timepiece>"
        STUB_TIMEPIECE_KCFG="${CMAKE_CURRENT_SOURCE_DIR}/data/stub-timepiecesettings.kcfg")
    set_tests_properties(tick-tock-themes.host.settings_timepiece PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_dependencies(tick-tock-themes.host.settings_timepiece kcm_ticktock_timepiece)
endif()

# System Settings → Apps & Windows → Tick-Tock Notifications, → Workspace →
# Table and → Input & Output → Pie input.
if(TICKTOCK_BUILD_HOST AND TARGET kcm_ticktock_notifications AND TARGET kcm_ticktock_table AND TARGET kcm_ticktock_input)
    ecm_add_test(settings_small_modules_test.cpp
        TEST_NAME tick-tock-themes.host.settings_small_modules
        LINK_LIBRARIES KF6::KCMUtilsQuick KF6::CoreAddons Qt6::Quick Qt6::Test)
    target_compile_definitions(tick-tock-themes.host.settings_small_modules PRIVATE
        NOTIFICATIONS_KCM="$<TARGET_FILE:kcm_ticktock_notifications>"
        TABLE_KCM="$<TARGET_FILE:kcm_ticktock_table>"
        INPUT_KCM="$<TARGET_FILE:kcm_ticktock_input>"
        STUB_NOTIFICATIONS_KCFG="${CMAKE_CURRENT_SOURCE_DIR}/data/stub-notificationssettings.kcfg"
        STUB_INPUT_KCFG="${CMAKE_CURRENT_SOURCE_DIR}/data/stub-ticktock-input.kcfg"
        STUB_TABLE_KCFG="${CMAKE_CURRENT_SOURCE_DIR}/data/stub-table.kcfg")
    set_tests_properties(tick-tock-themes.host.settings_small_modules PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_dependencies(tick-tock-themes.host.settings_small_modules kcm_ticktock_notifications kcm_ticktock_table kcm_ticktock_input)
endif()

# Where System Settings shows every module: in Tick-Tock's own section, the last
# one; four form factors, and hidden outside the Tick-Tock session (docs/settings-conventions.md).
if(TICKTOCK_BUILD_HOST AND TARGET kcm_ticktock_look)
    set(_ticktock_kcms kcm_ticktock_look kcm_ticktock_pies kcm_ticktock_timepiece kcm_ticktock_notifications kcm_ticktock_table kcm_ticktock_input kcm_ticktock_sounds)
    set(_ticktock_kcm_files "")
    foreach(_kcm IN LISTS _ticktock_kcms)
        list(APPEND _ticktock_kcm_files "$<TARGET_FILE:${_kcm}>")
    endforeach()
    ecm_add_test(settings_placement_test.cpp
        TEST_NAME tick-tock-themes.host.settings_placement
        LINK_LIBRARIES KF6::KCMUtilsCore KF6::CoreAddons KF6::ConfigCore Qt6::Test)
    target_compile_definitions(tick-tock-themes.host.settings_placement PRIVATE
        KCMS_SOURCE_DIR="${PROJECT_SOURCE_DIR}/src/host/kcms"
        CATEGORY_FILE="${PROJECT_SOURCE_DIR}/src/host/categories/settings-ticktock.desktop"
        "TICKTOCK_KCMS=\"$<JOIN:${_ticktock_kcm_files},|>\"")
    add_dependencies(tick-tock-themes.host.settings_placement ${_ticktock_kcms})
endif()

# Every settings control and page names itself in the QML source (7.1).
if(TICKTOCK_BUILD_HOST)
    ecm_add_test(accessible_source_test.cpp
        TEST_NAME tick-tock-themes.host.accessible_source
        LINK_LIBRARIES Qt6::Test)
    target_compile_definitions(tick-tock-themes.host.accessible_source PRIVATE
        KCMS_DIR="${PROJECT_SOURCE_DIR}/src/host/kcms")
endif()

# TickTockEmber, Ember's Qt widget style (src/host/style/, docs/qt-style.md):
# its controls rendered offscreen with the color scheme, over Breeze where it
# is installed (else Fusion), and Qt Quick Controls drawn through it where
# qqc2-desktop-style is installed (skipped without it). A private config home
# whose kdeglobals is the color scheme keeps the developer's own out.
if(TARGET TickTockEmberStyle AND TICKTOCK_THEMES_PLASMA)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Widgets Qml Quick)
    find_package(KF6ColorScheme ${KF_MIN_VERSION} REQUIRED)
    find_package(KF6Config ${KF_MIN_VERSION} REQUIRED)
    set(_qt_style_scheme "${PROJECT_BINARY_DIR}/share/color-schemes/TickTockEmber.colors")
    configure_file("${_qt_style_scheme}" "${CMAKE_CURRENT_BINARY_DIR}/qt-style-home/config/kdeglobals" COPYONLY)
    ecm_add_test(qt_style_test.cpp
        TEST_NAME tick-tock-themes.host.qt_style
        LINK_LIBRARIES TickTockEmberStyle KF6::ColorScheme KF6::ConfigCore Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::Test)
    target_compile_definitions(tick-tock-themes.host.qt_style PRIVATE SCHEME="${_qt_style_scheme}")
    add_dependencies(tick-tock-themes.host.qt_style ticktockember)
    set_tests_properties(tick-tock-themes.host.qt_style PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QUICK_CONTROLS_STYLE=org.kde.desktop;QT_PLUGIN_PATH=${PROJECT_BINARY_DIR}/plugins;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/qt-style-home/config;XDG_DATA_DIRS=${PROJECT_BINARY_DIR}/share:/usr/local/share:/usr/share")
endif()

# Ember for GTK apps (gtk/, docs/gtk-theme.md). Where GTK's development files
# are installed, its sheets parse in GTK 3 and GTK 4 with no warning (GTK_DEBUG
# =css shows deprecations), the theme chosen by name gives the color scheme's
# colors, and libadwaita draws with them. They need a display: xvfb-run where
# it is installed, else the session's, else they skip. A private config and
# data home keep the developer's own GTK settings out.
if(TARGET ticktock_gtk_theme)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(GTK3 QUIET IMPORTED_TARGET gtk+-3.0)
        pkg_check_modules(GTK4 QUIET IMPORTED_TARGET gtk4)
        pkg_check_modules(LIBADWAITA QUIET IMPORTED_TARGET libadwaita-1)
    endif()
    find_program(XVFB_RUN xvfb-run)
    set(_gtk_run "")
    if(XVFB_RUN)
        set(_gtk_run "${XVFB_RUN}" -a)
    endif()
    set(_gtk_theme "${PROJECT_BINARY_DIR}/share/themes/TickTockEmber")
    set(_gtk_scheme "${PROJECT_BINARY_DIR}/share/color-schemes/TickTockEmber.colors")
    set(_gtk_env
        "GTK_DEBUG=css" "GDK_BACKEND=x11" "GSK_RENDERER=cairo" "NO_AT_BRIDGE=1" "GTK_A11Y=none" "ADW_DISABLE_PORTAL=1"
        "XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/gtk-home/config"
        "XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/gtk-home/data"
        "XDG_DATA_DIRS=${PROJECT_BINARY_DIR}/share:/usr/local/share:/usr/share")
    foreach(_gtk 3 4)
        if(TARGET PkgConfig::GTK${_gtk})
            add_executable(gtk${_gtk}_theme_test gtk_theme_test.cpp)
            target_link_libraries(gtk${_gtk}_theme_test PRIVATE PkgConfig::GTK${_gtk})
            add_dependencies(gtk${_gtk}_theme_test ticktock_gtk_theme)
            add_test(NAME tick-tock-themes.gtk.gtk${_gtk}_theme
                COMMAND ${_gtk_run} $<TARGET_FILE:gtk${_gtk}_theme_test> TickTockEmber "${_gtk_scheme}"
                    "${_gtk_theme}/gtk-${_gtk}.0/gtk.css" "${_gtk_theme}/gtk-${_gtk}.0/gtk-dark.css")
            set_tests_properties(tick-tock-themes.gtk.gtk${_gtk}_theme PROPERTIES
                ENVIRONMENT "${_gtk_env}" SKIP_RETURN_CODE 77 TIMEOUT 60)
        else()
            message(STATUS "tick-tock-themes: GTK ${_gtk}'s development files not found; its theme test is skipped")
        endif()
    endforeach()
    if(TARGET PkgConfig::LIBADWAITA)
        add_executable(gtk_libadwaita_test gtk_libadwaita_test.cpp)
        target_link_libraries(gtk_libadwaita_test PRIVATE PkgConfig::LIBADWAITA)
        add_dependencies(gtk_libadwaita_test ticktock_gtk_theme)
        add_test(NAME tick-tock-themes.gtk.libadwaita
            COMMAND ${_gtk_run} $<TARGET_FILE:gtk_libadwaita_test> "${_gtk_theme}/libadwaita/ember.css" "${_gtk_scheme}")
        set_tests_properties(tick-tock-themes.gtk.libadwaita PROPERTIES
            ENVIRONMENT "${_gtk_env}" SKIP_RETURN_CODE 77 TIMEOUT 60)
    else()
        message(STATUS "tick-tock-themes: libadwaita's development files not found; its test is skipped")
    endif()
endif()

# The follower: choosing Ember applies the GTK theme and libadwaita's colors,
# choosing Breeze removes them.
if(TARGET TickTockGtkFollower)
    ecm_add_test(gtk_follower_test.cpp
        TEST_NAME tick-tock-themes.gtk.follower
        LINK_LIBRARIES TickTockGtkFollower KF6::ConfigCore Qt6::Test)
    target_compile_definitions(tick-tock-themes.gtk.follower PRIVATE
        LIBADWAITA_CSS="${PROJECT_BINARY_DIR}/share/themes/TickTockEmber/libadwaita/ember.css")
    add_dependencies(tick-tock-themes.gtk.follower ticktock_gtk_theme)
endif()

# Ember's fonts go when Ember goes: leaving the Ember global theme takes its
# Inter out of Plasma's defaults; the person's own font stays.
if(TARGET TickTockGtkFollower)
    ecm_add_test(ember_fonts_test.cpp
        TEST_NAME tick-tock-themes.gtk.ember_fonts
        LINK_LIBRARIES TickTockGtkFollower KF6::ConfigCore Qt6::Test)
    target_compile_definitions(tick-tock-themes.gtk.ember_fonts PRIVATE
        EMBER_DEFAULTS="${PROJECT_BINARY_DIR}/share/plasma/look-and-feel/org.ticktock.ember.desktop/contents/defaults")
endif()

# GTK's font at its exact size: where kde-gtk-config wrote Ember's 11.5 pt as
# 12, the follower writes 11.5 (settings.ini, gtkrc, xsettingsd, gsettings).
if(TARGET TickTockGtkFollower)
    ecm_add_test(gtk_font_size_test.cpp
        TEST_NAME tick-tock-themes.gtk.font_size
        LINK_LIBRARIES TickTockGtkFollower KF6::ConfigCore Qt6::Test)
endif()
