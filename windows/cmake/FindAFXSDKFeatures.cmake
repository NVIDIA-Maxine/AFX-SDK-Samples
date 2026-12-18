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

MESSAGE("SDK located at ${AFX_SDK_ROOT}")

include(VersionCheck)

# Collect warnings here
set(VERSION_WARNINGS "")

# Read SDK version.h
set(SDK_VERSION_HEADER "${AFX_SDK_ROOT}/version.h")
if(EXISTS "${SDK_VERSION_HEADER}")
    file(READ "${SDK_VERSION_HEADER}" SDK_VERSION_CONTENTS)
    string(REGEX MATCH "#[ \t]*define[ \t]+NVIDIA_AUDIOFX_SDK_VERSION_STRING[ \t]+\"([0-9a-zA-Z._-]+)\"" SDK_VERSION_MATCH "${SDK_VERSION_CONTENTS}")
    if(SDK_VERSION_MATCH)
        set(NVIDIA_AUDIOFX_SDK_VERSION_STRING "${CMAKE_MATCH_1}")
        message(STATUS "SDK version detected: ${NVIDIA_AUDIOFX_SDK_VERSION_STRING}")
    else()
        message(FATAL_ERROR "Could not find NVIDIA_AUDIOFX_SDK_VERSION_STRING in ${SDK_VERSION_HEADER}")
    endif()
else()
    message(FATAL_ERROR "Missing SDK version header: ${SDK_VERSION_HEADER}")
endif()


# Auto-detect features installed under <sdk_root>/features
MESSAGE("Auto-detecting features under ${AFX_SDK_ROOT}/features")
SET (FEATURES)
SET (DEF_FILE_CONTENTS "")
FILE(GLOB dirs "${AFX_SDK_ROOT}/features/*")
FOREACH(effect_dir ${dirs})
    if (IS_DIRECTORY "${effect_dir}")
        get_filename_component(dir_name "${effect_dir}" NAME) # extract last folder name
        if(dir_name MATCHES "^nvafx.*")
            GET_FILENAME_COMPONENT(effect "${effect_dir}" NAME)
            MESSAGE("- ${effect}")
            SET (FEATURES ${FEATURES} ${effect_dir})
            FILE(GLOB fh "${effect_dir}/include/*")
            FOREACH(h ${fh})
                get_filename_component(H_BASENAME ${h} NAME_WE)
                set(FEATURE_NAME "${H_BASENAME}")
                string(REGEX REPLACE "^[Nn][Vv][Aa][Ff][Xx]" "" FEATURE_BODY "${H_BASENAME}")
                string(REGEX REPLACE "([a-z0-9])([A-Z])" "\\1_\\2" FEATURE_SNAKE "${FEATURE_BODY}")
                        string(TOUPPER "${FEATURE_SNAKE}" FEATURE_BODY_UPPER)
                set(VERSION_MACRO "NVAFX_${FEATURE_BODY_UPPER}_VERSION_STRING")
                file(READ "${h}" FEATURE_HEADER)
                string(REGEX MATCH "#[ \t]*define[ \t]+${VERSION_MACRO}[ \t]+\"([0-9a-zA-Z._-]+)\"" VERSION_MATCH "${FEATURE_HEADER}")

                if(VERSION_MATCH)
                    set(FEATURE_VERSION_STRING "${CMAKE_MATCH_1}")
                    message(STATUS "Found version for ${H_BASENAME}: ${FEATURE_VERSION_STRING} (${VERSION_MACRO})")

                    # Compare feature version vs SDK version
                    check_feature_version(${NVIDIA_AUDIOFX_SDK_VERSION_STRING} ${FEATURE_VERSION_STRING} VERSION_CHECK_RESULT)
                    if(NOT VERSION_CHECK_RESULT)
                        set(MSG "Feature ${FEATURE_NAME} version mismatch: "
                                "SDK requires ${NVIDIA_AUDIOFX_SDK_VERSION_STRING}, "
                                "but ${VERSION_MACRO} in ${h} is ${FEATURE_VERSION_STRING}")
                        message(WARNING "${MSG}")
                        list(APPEND VERSION_WARNINGS "${MSG}")
                    else()
                        message(STATUS "Feature ${FEATURE_NAME} version OK: ${FEATURE_VERSION_STRING} (SDK ${NVIDIA_AUDIOFX_SDK_VERSION_STRING})")
                        SET(DEF_FILE_CONTENTS "${DEF_FILE_CONTENTS}\n#include \"${h}\"")
                        set(DEF_FILE_CONTENTS "${DEF_FILE_CONTENTS}\n#define ${VERSION_MACRO} \"${FEATURE_VERSION_STRING}\"")
                        STRING(TOUPPER ${effect} effect)
                        SET (DEF_FILE_CONTENTS "${DEF_FILE_CONTENTS}\n#define EFFECT_${effect} 1")
                        if(TARGET ${FEATURE_NAME})
                            set_target_properties(${FEATURE_NAME} PROPERTIES
                                INTERFACE_VERSION ${FEATURE_VERSION_STRING}
                            )
                        endif()
                    endif()
                else()
                    list(APPEND VERSION_WARNINGS
                         "No version macro ${VERSION_MACRO} found in ${h}")
                endif()
            ENDFOREACH()
        endif()
    endif()
ENDFOREACH()

set(DEF_FILE_CONTENTS "#pragma once\n\n${DEF_FILE_CONTENTS}")
if(NOT DEFINED AFXSDK_GENERATED_DIR)
    set(AFXSDK_GENERATED_DIR "${CMAKE_BINARY_DIR}/generated")
endif()
file(MAKE_DIRECTORY "${AFXSDK_GENERATED_DIR}")
set(AFXSDK_FEATURES_HEADER "${AFXSDK_GENERATED_DIR}/features.gen.h")
FILE(WRITE "${AFXSDK_FEATURES_HEADER}" "${DEF_FILE_CONTENTS}")

if(VERSION_WARNINGS)
    message(WARNING "\n========== VERSION CHECK WARNINGS ==========")
    foreach(WARN ${VERSION_WARNINGS})
        message(WARNING "${WARN}")
    endforeach()
    message(WARNING "===========================================")
endif()
