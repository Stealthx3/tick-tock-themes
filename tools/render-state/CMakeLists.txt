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
