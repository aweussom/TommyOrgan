# SPDX-License-Identifier: GPL-3.0-or-later
# TommyTone - VST3 for Windows 11. Build: pwsh -File ..\..\common\build.ps1 organ\TommyTone
cmake_minimum_required(VERSION 3.25)
project(TommyTone VERSION 0.1.0 LANGUAGES C CXX)
include(../../common/cmake/TommyInstrument.cmake)

add_library(organ STATIC engine/src/tonegen.c engine/src/vibrato.c engine/src/cfgParser.c engine/b_whirl/whirl.c engine/b_whirl/eqcomp.c
  engine/b_overdrive/overdrive.c engine/b_overdrive/filterTools.c engine/glue.c engine/organ_engine.cpp)
target_include_directories(organ PRIVATE engine engine/src engine/b_whirl engine/b_overdrive engine/compat)
target_compile_features(organ PRIVATE c_std_11)
tommy_engine_options(organ)
tommy_instrument(TommyTone CODE TmTo ENGINE organ SOURCES product/Product.cpp)
