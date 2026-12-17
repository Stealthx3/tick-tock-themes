# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# FeedbackSounds' native PipeWire backend: a Qt plugin the renderer finds at
# run time (src/renderer/soundbackend.h). Host layer: libpipewire stays out of
# the renderer, which falls back to QSoundEffect without it.
add_library(ticktock_sound_pipewire MODULE
    pipewiresoundbackend.cpp pipewiresoundbackend.h
    soundmixer.cpp soundmixer.h
    wavclip.cpp wavclip.h
    ${PROJECT_SOURCE_DIR}/src/renderer/soundbackend.h)
target_include_directories(ticktock_sound_pipewire PRIVATE "${PROJECT_SOURCE_DIR}/src/renderer")
target_link_libraries(ticktock_sound_pipewire PRIVATE Qt6::Core PkgConfig::PIPEWIRE)
# Beside the QML module in the build tree, where tests find it.
set_target_properties(ticktock_sound_pipewire PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/ticktock")
install(TARGETS ticktock_sound_pipewire DESTINATION "${KDE_INSTALL_PLUGINDIR}/ticktock")
