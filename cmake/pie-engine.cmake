# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The pie engine's QML module, for the tests that draw a real pie with a theme
# (the second-theme test). In tick-tock-shell's integration build the engine is
# already part of the build. Standalone, it comes from
# TICKTOCK_PIEENGINE_SOURCE_DIR or is fetched at the commit pinned here. Either
# is built for the tests only and never installed with themes, so it cannot
# shadow the real one. An installed engine is not used: it can be older than the
# pin the tests are written against.
#
# PIN: tick-tock-pie-engine's main with the animation speed handed to looks
# (pull request 36) and the pie navigation rule (pull request 39: movement
# alone never opens or chooses a slice). Also gap slots and
# accessibleDescription (pull requests 45 and 43). Move it when the engine's
# look contract or navigation changes. Now also child-ring arcs, hubAimed,
# slice badges and hubTextX/Y (pull requests 51, 47, 54 and 56), and the host
# waiting for the look's close (pull request 57), and a hub aimed only once
# the pointer has left it and come back (pull request 59), and icon fit and
# preview geometry (pull requests 61 and 63), and fans under a host widget
# (anchorRadius, pull request 64), and what a live pie dims, for the Pies
# preview (dimmedSlices, recordDims; pull request 111, audit LW-40), and the
# rotating pull as a transform (ringTurn; pull request 117), and the icon
# bubble at the environment's perceived size (pull request 120), and a pie
# rehearsed unseen at login (rehearsal, rehearsed; pull request 121), and a
# control's own zoom (controlZoom, controlCenter; pull request 124), and the
# themed list's header and separator rows (rowY, headerHeight, separator,
# section, radio; pull request 130).
set(TICKTOCK_PIEENGINE_PIN "fbc907171e35f7e7c93d37f4960697cbabfcbf09")
set(TICKTOCK_PIEENGINE_SOURCE_DIR "" CACHE PATH "A checkout of tick-tock-pie-engine to test against instead of the pinned commit")

if(NOT TARGET TickTockPieEngineQml)
    include(FetchContent)
    if(TICKTOCK_PIEENGINE_SOURCE_DIR)
        set(FETCHCONTENT_SOURCE_DIR_TICKTOCKPIEENGINE "${TICKTOCK_PIEENGINE_SOURCE_DIR}")
    endif()
    # SOURCE_SUBDIR names no folder, so this only downloads: the engine is added
    # below with EXCLUDE_FROM_ALL, which keeps its install rules out of ours.
    FetchContent_Declare(TickTockPieEngine
        GIT_REPOSITORY "https://github.com/Stealthx3/tick-tock-pie-engine.git"
        GIT_TAG "${TICKTOCK_PIEENGINE_PIN}"
        SOURCE_SUBDIR "download-only"
    )
    FetchContent_MakeAvailable(TickTockPieEngine)
    # Only the engine's libraries, not its tests.
    set(_tt_saved_testing ${BUILD_TESTING})
    set(BUILD_TESTING OFF)
    set(_tt_saved_host ${TICKTOCK_BUILD_HOST})
    set(TICKTOCK_BUILD_HOST OFF)
    add_subdirectory("${ticktockpieengine_SOURCE_DIR}" "${ticktockpieengine_BINARY_DIR}" EXCLUDE_FROM_ALL)
    set(BUILD_TESTING ${_tt_saved_testing})
    set(TICKTOCK_BUILD_HOST ${_tt_saved_host})
endif()
