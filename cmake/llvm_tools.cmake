# -----------------------------------------------------------------------------------
# LLVM version used by the project.
#
# clang-tidy reports different diagnostics, and clang-format formats differently, from one LLVM major
# version to the next. The Linux CI, which runs the LLVM tools (clang-tidy, coverage...), installs the
# major version of cmake/llvm_major_version.txt; developers use the same one to get the same results.
# See docs/dev_environment.md.
#
# This file provides:
# - BITBISHOP_LLVM_MAJOR: the expected LLVM major version;
# - bitbishop_find_llvm_tool(): finds an LLVM tool and warns when its version is not the expected one;
# - a warning when the project is built with a Clang of another major version.
# -----------------------------------------------------------------------------------

file(STRINGS "${CMAKE_SOURCE_DIR}/cmake/llvm_major_version.txt" BITBISHOP_LLVM_MAJOR REGEX "^[0-9]+$" LIMIT_COUNT 1)
if(NOT BITBISHOP_LLVM_MAJOR)
    message(FATAL_ERROR "cmake/llvm_major_version.txt must contain the LLVM major version on its own line.")
endif()

# Major version of an LLVM tool, from the output of "<tool> --version" (empty if it cannot be read).
function(bitbishop_llvm_tool_major_version OUT_VAR TOOL_PATH)
    execute_process(
        COMMAND "${TOOL_PATH}" --version
        OUTPUT_VARIABLE _version_output
        ERROR_QUIET
    )
    string(REGEX MATCH "version ([0-9]+)\\." _version_match "${_version_output}")
    set(${OUT_VAR} "${CMAKE_MATCH_1}" PARENT_SCOPE)
endfunction()

# Finds the LLVM tool TOOL_NAME into the cache variable VAR.
# The versioned name installed by Linux packages (clang-tidy-22) is preferred to the unversioned one.
# A warning is emitted when the tool found does not have the expected major version. Any further
# arguments are concatenated and appended to that warning.
function(bitbishop_find_llvm_tool VAR TOOL_NAME)
    string(JOIN "" _extra_note ${ARGN})
    find_program(${VAR}
        NAMES "${TOOL_NAME}-${BITBISHOP_LLVM_MAJOR}" "${TOOL_NAME}"
        # Homebrew's LLVM formulas are keg-only, so they are not in the PATH: llvm@<major> for older versions,
        # llvm for the latest one (checked by the version test below)
        HINTS
            "/opt/homebrew/opt/llvm@${BITBISHOP_LLVM_MAJOR}/bin"
            "/usr/local/opt/llvm@${BITBISHOP_LLVM_MAJOR}/bin"
            "/opt/homebrew/opt/llvm/bin"
            "/usr/local/opt/llvm/bin"
        # Default location of the official Windows installer, when it is not in the PATH
        PATHS
            "$ENV{ProgramFiles}/LLVM/bin"
    )
    if(NOT ${VAR})
        return()
    endif()

    bitbishop_llvm_tool_major_version(_major "${${VAR}}")
    if(_major STREQUAL BITBISHOP_LLVM_MAJOR)
        message(STATUS "${TOOL_NAME} found: ${${VAR}} (LLVM ${_major})")
    else()
        if(NOT _major)
            set(_major "unknown")
        endif()
        message(WARNING
            "${TOOL_NAME} found: ${${VAR}} (LLVM ${_major}), but BitBishop uses LLVM ${BITBISHOP_LLVM_MAJOR}: "
            "its results may differ from the CI. ${_extra_note}"
            "Install LLVM ${BITBISHOP_LLVM_MAJOR}, or set ${VAR} to its ${TOOL_NAME} and reconfigure. "
            "See docs/dev_environment.md."
        )
    endif()
endfunction()

# Clang builds should use the same LLVM version too: llvm-cov and llvm-profdata must match the compiler,
# and compiler warnings change between versions. Apple Clang has its own versioning and is not checked.
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    string(REGEX MATCH "^[0-9]+" _clang_major "${CMAKE_CXX_COMPILER_VERSION}")
    if(NOT _clang_major STREQUAL BITBISHOP_LLVM_MAJOR)
        message(WARNING
            "The project is built with Clang ${CMAKE_CXX_COMPILER_VERSION} (${CMAKE_CXX_COMPILER}), but "
            "BitBishop uses LLVM ${BITBISHOP_LLVM_MAJOR}: warnings and coverage may differ from the CI. "
            "See docs/dev_environment.md."
        )
    endif()
endif()
