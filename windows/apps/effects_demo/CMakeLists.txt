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

cmake_minimum_required(VERSION 3.13.0)

project(effects_demo LANGUAGES CXX)

set(SOURCE_FILES effects_demo.cpp ${AFXSDK_FEATURES_HEADER})
set(AUDIOFX_SDK_UTILS_SRCS ../../utils/wave_reader/waveReadWrite.cpp
                           ../../utils/wave_reader/waveReadWrite.hpp
							../../utils/config_reader/ConfigReader.cpp
							../../utils/config_reader/ConfigReader.hpp)
						   
# Set Visual Studio source filters
source_group("Source Files" FILES ${SOURCE_FILES} ${AUDIOFX_SDK_UTILS_SRCS})

add_executable(effects_demo ${SOURCE_FILES} ${AUDIOFX_SDK_UTILS_SRCS})
target_include_directories(effects_demo PUBLIC ${AFXSDK_GENERATED_DIR})
target_include_directories(effects_demo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_include_directories(effects_demo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_include_directories(effects_demo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../utils)
target_include_directories(effects_demo PUBLIC ${AFX_SDK_ROOT}/include)
target_include_directories(effects_demo PUBLIC ${AFX_SDK_ROOT}/features)
target_include_directories(effects_demo PUBLIC ${AFX_SDK_ROOT}/lib)

target_link_libraries(effects_demo PUBLIC
	NvAudioEffectsSampleApps
)

add_custom_command(TARGET effects_demo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
	${CMAKE_CURRENT_SOURCE_DIR}/scripts $<TARGET_FILE_DIR:effects_demo>/scripts
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${AFXSDK_ROOT_SCRIPT} $<TARGET_FILE_DIR:effects_demo>/scripts/set_afx_sdk_root.bat
    # GitLab source archives contain the repository's LF blobs, while a Windows
    # checkout commonly presents the same files as CRLF. Normalize the copied
    # launchers so both acquisition paths produce identical runnable scripts.
    COMMAND ${CMAKE_COMMAND}
        "-DROOT=$<TARGET_FILE_DIR:effects_demo>/scripts"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/NormalizeWindowsBatch.cmake"
    VERBATIM)
	
# Keep incremental sample builds free of the superseded SVLL WAV names without
# removing other effects or user-provided input files.
foreach(legacy_input
    studio_voice_48k.wav
    default/01_foreground_and_farend.wav
    default/02_first_utterance_and_farend.wav
    default/03_quiet_local_male.wav
    nearend/03_quiet_local_male.wav
    farend/03_quiet_local_male.wav
    nearend/02_first_utterance_and_farend.wav
    farend/02_first_utterance_and_farend.wav
    nearend/svr_00001.wav
    nearend/svr_00002.wav
    farend/svr_00001.wav
    farend/svr_00002.wav)
    add_custom_command(TARGET effects_demo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E remove -f
            "$<TARGET_FILE_DIR:effects_demo>/input_files/studio_voice_low_latency/48k/${legacy_input}"
        VERBATIM)
endforeach()

add_custom_command(TARGET effects_demo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
	${CMAKE_CURRENT_SOURCE_DIR}/input_files $<TARGET_FILE_DIR:effects_demo>/input_files)


file(TO_NATIVE_PATH "${AFX_SDK_ROOT}/bin/external/cuda/bin" CUDA_PATH_STR)
file(TO_NATIVE_PATH "${AFX_SDK_ROOT}/bin/external/nvtrt/bin" NVTRT_PATH_STR)
file(TO_NATIVE_PATH "${AFX_SDK_ROOT}/bin/external/openssl/bin" OPENSSL_PATH_STR)
file(TO_NATIVE_PATH "${AFX_SDK_ROOT}/bin" AFXSDK_PATH_STR)
# Prefer the selected SDK over any older installation already on PATH.
set(PATH_STR "PATH=${AFXSDK_PATH_STR};${CUDA_PATH_STR};${NVTRT_PATH_STR};${OPENSSL_PATH_STR};%PATH%\nAFX_SDK_ROOT=${AFX_SDK_ROOT_NATIVE}")
set_target_properties(effects_demo PROPERTIES 
	FOLDER SampleApps 
	VS_DEBUGGER_ENVIRONMENT "${PATH_STR}"
    VS_DEBUGGER_WORKING_DIRECTORY $<TARGET_FILE_DIR:effects_demo>
)
