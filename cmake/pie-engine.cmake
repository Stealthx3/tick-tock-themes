# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The pie engine's QML module, for the tests that draw a real pie with a theme
# (the second-theme test). In tick-tock-shell's integration build the engine is
# already part of the build. Standalone, it comes from TICKTOCK_PIEENGINE_SOURCE_DIR
# or is fetched at the commit pinned here.
#
# PIN: tick-tock-pie-engine's look-split branch (pull request 4, the geometry
# and look split). Move it to main once that merges.
set(TICKTOCK_PIEENGINE_PIN "260c9973ff76cfa4d6fb8545cdd95cbb39063a0d")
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
