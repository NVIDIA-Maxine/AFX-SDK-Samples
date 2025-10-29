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
 
# Candidate paths for search
set(CANDIDATE_PATHS_FOR_DLL
    "${CMAKE_CURRENT_SOURCE_DIR}/../bin"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../bin"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../bin"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../bin"
    "${CMAKE_INSTALL_PREFIX}/bin"
)

set(CANDIDATE_PATHS_FOR_LIB
    "${CMAKE_CURRENT_SOURCE_DIR}/../lib"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../lib"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../lib"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../lib"
    "${CMAKE_INSTALL_PREFIX}/lib"
)

set(CANDIDATE_PATHS_FOR_HEADER
    "${CMAKE_CURRENT_SOURCE_DIR}/../include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../include"
    "${CMAKE_INSTALL_PREFIX}/include"
)

unset(NVAudioEffects_DLL_PATH CACHE)
foreach(DIR ${CANDIDATE_PATHS_FOR_DLL})
    if(EXISTS "${DIR}/NVAudioEffects.dll")
        set(NVAudioEffects_DLL_PATH "${DIR}/NVAudioEffects.dll")
        break()
    endif()
endforeach()

unset(NVAudioEffects_LIB_PATH CACHE)
foreach(DIR ${CANDIDATE_PATHS_FOR_LIB})
    if(EXISTS "${DIR}/NVAudioEffects.lib")
        set(NVAudioEffects_LIB_PATH "${DIR}/NVAudioEffects.lib")
        break()
    endif()
endforeach()

unset(NVAudioEffects_INCLUDE_DIR CACHE)
foreach(DIR ${CANDIDATE_PATHS_FOR_HEADER})
    if(EXISTS "${DIR}/nvAudioEffects.h")
        set(NVAudioEffects_INCLUDE_DIR "${DIR}")
        break()
    endif()
endforeach()

# Prefer DLL, then LIB
if(DEFINED NVAudioEffects_DLL_PATH AND EXISTS "${NVAudioEffects_DLL_PATH}")
    get_filename_component(BIN_DIR "${NVAudioEffects_DLL_PATH}" DIRECTORY)      # bin folder
    get_filename_component(AFX_SDK_ROOT "${BIN_DIR}" DIRECTORY)                 # one above bin
    set(AFX_SDK_ROOT "${AFX_SDK_ROOT}" CACHE PATH "Path to AFX SDK root")
    message(STATUS "AFX_SDK_ROOT set to '${AFX_SDK_ROOT}' (from dll in bin)")
    set(ENV{AFX_SDK_ROOT} "${AFX_SDK_ROOT}")
elseif(DEFINED NVAudioEffects_LIB_PATH AND EXISTS "${NVAudioEffects_LIB_PATH}")
    get_filename_component(LIB_DIR "${NVAudioEffects_LIB_PATH}" DIRECTORY)      # lib folder
    get_filename_component(AFX_SDK_ROOT "${LIB_DIR}" DIRECTORY)                 # one above lib
    set(AFX_SDK_ROOT "${AFX_SDK_ROOT}" CACHE PATH "Path to AFX SDK root")
    message(STATUS "AFX_SDK_ROOT set to '${AFX_SDK_ROOT}' (from lib in lib)")
    set(ENV{AFX_SDK_ROOT} "${AFX_SDK_ROOT}")
elseif(DEFINED NVAudioEffects_INCLUDE_DIR AND EXISTS "${NVAudioEffects_INCLUDE_DIR}/nvAudioEffects.h")
    get_filename_component(AFX_SDK_ROOT "${NVAudioEffects_INCLUDE_DIR}" DIRECTORY)   # one above include
    set(AFX_SDK_ROOT "${AFX_SDK_ROOT}" CACHE PATH "Path to AFX SDK root")
    message(STATUS "AFX_SDK_ROOT set to '${AFX_SDK_ROOT}' (from header in include)")
    set(ENV{AFX_SDK_ROOT} "${AFX_SDK_ROOT}")
else()
    message(FATAL_ERROR "Could not find nvAudioEffects.dll, NVAudioEffects.lib, or nvAudioEffects.h. Please set environment variable AFX_SDK_ROOT to root of SDK path and run cmake again.")
endif()

MESSAGE("SDK located at ${AFX_SDK_ROOT}") # Utility which finds core library & utils, and auto-detects downloaded effects and generates headers/defines

# Set as environment variable
set(ENV{AFX_SDK_ROOT} "${AFX_SDK_ROOT}")

# Verify
message(STATUS "ENV AFX_SDK_ROOT = $ENV{AFX_SDK_ROOT}")

FILE(WRITE ${CMAKE_CURRENT_SOURCE_DIR}/apps/effects_demo/scripts/set_afx_sdk_root.bat
"@echo off\n"
"set \"AFX_SDK_ROOT=${AFX_SDK_ROOT}\"\n"
)