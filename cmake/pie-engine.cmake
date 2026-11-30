# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The pie engine's QML module, for the tests that draw a real pie with a theme
# (the second-theme test). In tick-tock-shell's integration build the engine is
# already part of the build. Standalone, it comes from TICKTOCK_PIEENGINE_SOURCE_DIR
# or is fetched at the commit pinned here.
#
# PIN: tick-tock-pie-engine's main with the geometry and look split (pull
# request 4), menu format version 2 (pull request 5) and pull past the rim
# (pull request 6) merged. Move it when the engine's look contract changes.
set(TICKTOCK_PIEENGINE_PIN "b7407b3503b594b7bacddaa879321959501cb4b2")
set(TICKTOCK_PIEENGINE_SOURCE_DIR "" CACHE PATH "A checkout of tick-tock-pie-engine to test against instead of the pinned commit")

if(NOT TARGET TickTockPieEngineQml)
    include(FetchContent)
    if(TICKTOCK_PIEENGINE_SOURCE_DIR)
        set(FETCHCONTENT_SOURCE_DIR_TICKTOCKPIEENGINE "${TICKTOCK_PIEENGINE_SOURCE_DIR}")
    endif()
    FetchContent_Declare(TickTockPieEngine
        GIT_REPOSITORY "https://github.com/Stealthx3/tick-tock-pie-engine.git"
        GIT_TAG "${TICKTOCK_PIEENGINE_PIN}"
    )
    # Only the engine's libraries, not its tests.
    set(_tt_saved_testing ${BUILD_TESTING})
    set(BUILD_TESTING OFF)
    set(_tt_saved_host ${TICKTOCK_BUILD_HOST})
    set(TICKTOCK_BUILD_HOST OFF)
    FetchContent_MakeAvailable(TickTockPieEngine)
    set(BUILD_TESTING ${_tt_saved_testing})
    set(TICKTOCK_BUILD_HOST ${_tt_saved_host})
endif()
