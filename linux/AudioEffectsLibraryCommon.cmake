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

# Utility which finds core library & utils, and auto-detects downloaded effects and generates headers/defines

if (DEFINED ENV{AFX_SDK_ROOT})
    set (AFX_SDK_ROOT $ENV{AFX_SDK_ROOT})
    MESSAGE("SDK location set via environment variable")
else()
    set (AFX_SDK_ROOT ${CMAKE_CURRENT_LIST_DIR}/../)
endif()

MESSAGE("SDK located at ${AFX_SDK_ROOT}")

# Core library
add_library(nvafx_core INTERFACE)
target_link_libraries(nvafx_core INTERFACE ${AFX_SDK_ROOT}/nvafx/lib/libnv_audiofx.so)
target_include_directories(nvafx_core INTERFACE ${AFX_SDK_ROOT}/nvafx/include)

# Utils
add_library(utils_library
    ${AFX_SDK_ROOT}/samples/utils/ConfigReader.cpp
    ${AFX_SDK_ROOT}/samples/utils/wave_reader/waveReadWrite.cpp
)

target_include_directories(utils_library INTERFACE
    ${AFX_SDK_ROOT}/samples
    ${AFX_SDK_ROOT}/samples/utils
    ${AFX_SDK_ROOT}/samples/utils/wave_reader
)

set (FEATURES_RPATH "")

# Auto-detect features installed under <sdk_root>/features
MESSAGE("Auto-detecting features under ${AFX_SDK_ROOT}/features")
SET (FEATURES)
SET (DEF_FILE_CONTENTS "")
FILE(GLOB dirs "${AFX_SDK_ROOT}/features/*")
FOREACH(effect_dir ${dirs})
    if (IS_DIRECTORY ${effect_dir})
        GET_FILENAME_COMPONENT(effect "${effect_dir}" NAME)
        MESSAGE("- ${effect}")
        SET (FEATURES ${FEATURES} ${effect_dir})
        FILE(GLOB fh "${effect_dir}/include/*")
        FOREACH(h ${fh})
            SET(DEF_FILE_CONTENTS "${DEF_FILE_CONTENTS}\n#include \"${h}\"")
            GET_FILENAME_COMPONENT(INCLUDE_VAL "${h}" NAME_WE)
            STRING(TOUPPER ${INCLUDE_VAL} INCLUDE_VAL)
            SET (DEF_FILE_CONTENTS "${DEF_FILE_CONTENTS}\n#define EFFECT_${INCLUDE_VAL} 1")
            if (INCLUDE_VAL STREQUAL "STUDIO_VOICE_LOW_LATENCY")
                SET (DEF_FILE_CONTENTS "${DEF_FILE_CONTENTS}\n#define ENABLE_STUDIO_VOICE_LOW_LATENCY 1")
            endif()
        ENDFOREACH()

        FILE(GLOB fl "${effect_dir}/lib/*.so")
        FOREACH(l ${fl})
            SET (FEATURES_RPATH "${FEATURES_RPATH}:${effect_dir}/lib")
        ENDFOREACH()

        STRING(TOUPPER ${effect} effect)
    endif()
ENDFOREACH()
FILE(WRITE ${CMAKE_CURRENT_BINARY_DIR}/features.gen.h ${DEF_FILE_CONTENTS})


