# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The pie engine's QML module, for the tests that draw a real pie with a theme
# (the second-theme test). In tick-tock-shell's integration build the engine is
# already part of the build. Standalone, it comes from TICKTOCK_PIEENGINE_SOURCE_DIR
# or is fetched at the commit pinned here.
#
# PIN: tick-tock-pie-engine's main with the animation speed handed to looks
# (pull request 36) and the pie navigation rule (pull request 39: movement
# alone never opens or chooses a slice). Also gap slots and
# accessibleDescription (pull requests 45 and 43). Move it when the engine's
# look contract or navigation changes. Now also child-ring arcs, hubAimed,
# slice badges and hubTextX/Y (pull requests 51, 47, 54 and 56), and the host
# waiting for the look's close (pull request 57).
set(TICKTOCK_PIEENGINE_PIN "e0f739762bfef380cf2958b858e32d0a5f25779a")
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
