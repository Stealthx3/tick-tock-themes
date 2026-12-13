# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Lab-only check: feedback-sound latency with Qt Multimedia and with PipeWire.
# Standalone (not part of the project build or CI); run-in-lab.sh builds and
# runs it in an image that has a PipeWire server.
cmake_minimum_required(VERSION 3.24)
project(TickTockSoundLatency LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
find_package(Qt6 REQUIRED COMPONENTS Core Multimedia)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PIPEWIRE REQUIRED IMPORTED_TARGET libpipewire-0.3)
add_executable(ticktock-sound-latency main.cpp)
# FeedbackSounds' sound backend interface (header only; the plugin is loaded at run time).
target_include_directories(ticktock-sound-latency PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../src/renderer)
target_link_libraries(ticktock-sound-latency PRIVATE Qt6::Core Qt6::Multimedia PkgConfig::PIPEWIRE)
