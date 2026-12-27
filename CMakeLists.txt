# SPDX-License-Identifier: GPL-3.0-or-later
# TommyOrgan - VST3 for Windows 11. Build: pwsh -File ..\..\common\build.ps1 organ\TommyOrgan
cmake_minimum_required(VERSION 3.25)
project(TommyOrgan VERSION 0.1.0 LANGUAGES C CXX)
include(../../common/cmake/TommyInstrument.cmake)

# the rotary speaker is TommyLeslie's: one copy of the code for both plug-ins
set(LESLIE "${CMAKE_CURRENT_SOURCE_DIR}/../../effects/TommyLeslie")

add_library(organ STATIC engine/src/tonegen.c engine/src/vibrato.c engine/src/cfgParser.c "${LESLIE}/engine/whirl.c" "${LESLIE}/engine/eqcomp.c"
  engine/b_overdrive/overdrive.c engine/b_overdrive/filterTools.c engine/glue.c engine/organ_engine.cpp engine/pipe_engine.cpp)
target_include_directories(organ PRIVATE engine engine/src engine/b_overdrive engine/compat "${LESLIE}/source" "${LESLIE}/engine")
target_compile_features(organ PRIVATE c_std_11)
tommy_engine_options(organ)
tommy_instrument(TommyOrgan CODE TmTo ENGINE organ SOURCES product/Product.cpp)
