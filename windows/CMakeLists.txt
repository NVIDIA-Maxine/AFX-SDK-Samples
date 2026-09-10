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

cmake_minimum_required(VERSION 3.10.0)

project(NvAudioEffectsSampleApps CXX)

# Require C++17 and disable non-standard extensions
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/package CACHE PATH "Path to where package will be installed")

add_definitions(-DNOMINMAX -DWIN32_LEAN_AND_MEAN)

# Set common build path for all targets
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}) 

set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/" ${CMAKE_MODULE_PATH})

if(DEFINED ENV{AFX_SDK_ROOT})
    message(STATUS "Environment variable AFX_SDK_ROOT found: $ENV{AFX_SDK_ROOT}")
else()
    message(STATUS "Environment variable AFX_SDK_ROOT Not found. Trying to find the AFX SDK")
    find_package(AFXSDK REQUIRED)
endif()

if(DEFINED ENV{AFX_SDK_ROOT})
    set(AFX_SDK_ROOT "$ENV{AFX_SDK_ROOT}" CACHE PATH "Path to AFX SDK root")
else()
    message(FATAL_ERROR "AFX_SDK_ROOT Not found. Please set the environment variable AFX_SDK_ROOT before running CMake.")
endif()

message(STATUS "AFX_SDK_ROOT = ${AFX_SDK_ROOT}")

set(AFXSDK_GENERATED_DIR "${CMAKE_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${AFXSDK_GENERATED_DIR}")
file(TO_NATIVE_PATH "${AFX_SDK_ROOT}" AFX_SDK_ROOT_NATIVE)
set(AFXSDK_ROOT_SCRIPT "${AFXSDK_GENERATED_DIR}/set_afx_sdk_root.bat")
file(WRITE "${AFXSDK_ROOT_SCRIPT}"
    "@echo off\n"
    "set \"AFX_SDK_ROOT=${AFX_SDK_ROOT_NATIVE}\"\n")

message(STATUS "Trying to discover the AFX SDK features")
find_package(AFXSDKFeatures REQUIRED)

# Add target for NvAudioEffectsSampleApps
add_library(NvAudioEffectsSampleApps INTERFACE)
target_include_directories(NvAudioEffectsSampleApps INTERFACE ${AFX_SDK_ROOT}/include)
target_include_directories(NvAudioEffectsSampleApps INTERFACE ${AFX_SDK_ROOT}/features)
link_directories(${AFX_SDK_ROOT}/lib)

target_link_libraries(NvAudioEffectsSampleApps INTERFACE
    ${AFX_SDK_ROOT}/lib/NVAudioEffects.lib)

add_subdirectory(apps)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT effects_demo)


