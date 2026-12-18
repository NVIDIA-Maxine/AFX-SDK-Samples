# Normalize Windows command scripts copied from source archives.
#
# Git stores text as LF by default and GitLab archives expose those stored
# bytes. Windows checkouts may instead contain CRLF because of core.autocrlf.
# cmd.exe on Windows ARM64 can fail to resolve labels in the LF-only copy, so
# generated sample launchers must not depend on the acquisition method.

if(NOT DEFINED ROOT OR ROOT STREQUAL "")
    message(FATAL_ERROR "NormalizeWindowsBatch: ROOT is required")
endif()

file(GLOB _windows_scripts
    "${ROOT}/*.bat"
    "${ROOT}/*.cmd"
)

foreach(_script IN LISTS _windows_scripts)
    set(_normalized "${_script}.crlf.tmp")
    configure_file("${_script}" "${_normalized}" @ONLY NEWLINE_STYLE CRLF)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_normalized}" "${_script}"
        RESULT_VARIABLE _copy_result
    )
    file(REMOVE "${_normalized}")

    if(_copy_result)
        message(FATAL_ERROR "NormalizeWindowsBatch: failed to update ${_script}")
    endif()
endforeach()
