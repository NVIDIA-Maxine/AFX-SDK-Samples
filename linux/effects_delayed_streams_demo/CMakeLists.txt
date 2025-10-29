# SPDX-FileCopyrightText: Copyright (c) 2025 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: MIT
#
# Permission is hereby granted, free of charge, to any person obtaining a
# copy of this software and associated documentation files (the "Software"),
# to deal in the Software without restriction, including without limitation
# the rights to use, copy, modify, merge, publish, distribute, sublicense,
# and/or sell copies of the Software, and to permit persons to whom the
# Software is furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
# THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
# FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
# DEALINGS IN THE SOFTWARE.

cmake_minimum_required(VERSION 3.10)

project(EffectsDelayedStreamsDemo LANGUAGES CXX)

# Add utils + core library and detect installed effects + generate defines/includes
set(CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../ ${CMAKE_MODULE_PATH})
include(AudioEffectsLibraryCommon)

add_executable(effects_delayed_streams_demo
    effects_delayed_streams_demo.cpp
)

target_link_libraries(effects_delayed_streams_demo PRIVATE
    utils_library
    nvafx_core
)

set_target_properties(effects_delayed_streams_demo PROPERTIES LINK_FLAGS "-Wl,--disable-new-dtags")
set_target_properties(effects_delayed_streams_demo PROPERTIES BUILD_RPATH "${FEATURES_RPATH}")

