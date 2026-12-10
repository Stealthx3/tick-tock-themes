# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# A developer tool (not installed): one state of a pie as a PNG, with the
# Ember look, for comparing with the artbook's plates.
find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Quick)
add_executable(render-state main.cpp)
target_link_libraries(render-state PRIVATE Qt6::Quick)
target_compile_definitions(render-state PRIVATE
    QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/bin"
    SHARE_DIR="${PROJECT_BINARY_DIR}/share")
add_dependencies(render-state TickTockThemesQml TickTockPieEngineQml)

# Smoke test: edge fans, a corner fan and the list render (TH-29), and a
# fan's span follows the edge or corner it is summoned on (TH-30).
add_test(NAME tick-tock-themes.tools.render_state
         COMMAND ${CMAKE_COMMAND} -DTOOL=$<TARGET_FILE:render-state> -DMENU=${PROJECT_SOURCE_DIR}/tests/data/test-home.json
                 -DOUT=${CMAKE_CURRENT_BINARY_DIR} -DPETAL=${PROJECT_SOURCE_DIR}/themes/petal -P ${CMAKE_CURRENT_SOURCE_DIR}/smoke_test.cmake)
set_tests_properties(tick-tock-themes.tools.render_state PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
