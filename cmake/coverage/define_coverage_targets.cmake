# LLVM source-based coverage, enabled by ENABLE_COVERAGE (clang_debug preset): instruments the build and defines
# the coverage targets. Each report target runs the tests of the CTEST_PRESET test preset, merges their coverage
# profiles, then writes its report in build/<preset>/coverage/<CTEST_PRESET>/:
#   coverage-html       HTML report (html/index.html)
#   coverage-summary    coverage table, printed in the console
#   coverage-json       JSON export (coverage.json)
#   coverage-markdown   summary for the GitHub Actions job summary (github_summary.md)
#   coverage-shieldsio  shields.io badges (shieldsio_*_coverage_badge.json)
#
# Docs:
# - https://clang.llvm.org/docs/SourceBasedCodeCoverage.html
# - https://llvm.org/docs/CommandGuide/llvm-cov.html

# Finds the LLVM tool TOOL_NAME into OUT_VAR, or sets it empty. llvm-cov and llvm-profdata must have the version of
# the compiler that instrumented the code: the versioned name (llvm-cov-23) is preferred, and the directory of the
# compiler is searched first.
function(_coverage_find_llvm_tool OUT_VAR TOOL_NAME)
    get_filename_component(_compiler_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
    string(REGEX MATCH "^[0-9]+" _compiler_major "${CMAKE_CXX_COMPILER_VERSION}")
    set(_names "${TOOL_NAME}")
    if(_compiler_major)
        list(PREPEND _names "${TOOL_NAME}-${_compiler_major}")
    endif()

    # Searched again at every configure, in case the compiler changed
    string(MAKE_C_IDENTIFIER "_llvm_tool_${TOOL_NAME}" _cache_var)
    unset(${_cache_var} CACHE)
    unset(${_cache_var})
    find_program(${_cache_var} NAMES ${_names} HINTS "${_compiler_dir}")

    set(_tool "${${_cache_var}}")
    if(NOT _tool)
        message(WARNING "Required tool '${TOOL_NAME}' not found in PATH.")
        set(_tool "")
    else()
        get_filename_component(_tool_name "${_tool}" NAME)
        if(_compiler_major AND _tool_name STREQUAL "${TOOL_NAME}-${_compiler_major}")
            message(STATUS "Using compiler-matched ${TOOL_NAME} tool: ${_tool_name} (${_tool})")
        else()
            message(STATUS "Using fallback ${TOOL_NAME} tool: ${_tool_name} (${_tool})")
        endif()
    endif()
    set(${OUT_VAR} "${_tool}" PARENT_SCOPE)
endfunction()

# Defines the report target TARGET_NAME, running target_coverage_report.cmake in the given REPORT_MODE
function(_coverage_add_report_target TARGET_NAME REPORT_MODE COMMENT)
    add_custom_target(${TARGET_NAME}
        COMMAND ${CMAKE_COMMAND}
            "-DCOVERAGE_DIR=${COVERAGE_DIR}"
            "-DPROFDATA_FILE=${PROFDATA_FILE}"
            "-DCTEST_PRESET=${CTEST_PRESET}"
            "-DLLVM_COV=${LLVM_COV}"
            "-DPROJECT_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
            "-DPROJECT_NAME=${PROJECT_NAME}"
            "-DREPORT_MODE=${REPORT_MODE}"
            -P "${CMAKE_SOURCE_DIR}/cmake/coverage/target_coverage_report.cmake"
        COMMENT "${COMMENT} (${CTEST_PRESET})"
        VERBATIM
    )
    add_dependencies(${TARGET_NAME} _coverage-merge)
endfunction()

if(NOT ENABLE_COVERAGE)
    return()
endif()

set(_coverage_available FALSE)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    _coverage_find_llvm_tool(LLVM_PROFDATA llvm-profdata)
    _coverage_find_llvm_tool(LLVM_COV llvm-cov)
    if(LLVM_PROFDATA AND LLVM_COV)
        set(_coverage_available TRUE)
    endif()
else()
    message(WARNING "Coverage requested, but compiler is ${CMAKE_CXX_COMPILER_ID}. LLVM coverage requires Clang.")
endif()

if(NOT _coverage_available)
    # Turned OFF in the cache, so that the next configure runs and the scripts know coverage is unavailable
    set(ENABLE_COVERAGE OFF CACHE BOOL "Enable LLVM coverage tools" FORCE)
    message(STATUS "LLVM coverage setup failed. Coverage targets will not be created.")
    return()
endif()

message(STATUS "Enabling LLVM coverage tools")
message(STATUS "Coverage Build: Downgrading CX macros to runtime for tests instrumentation.")

# Instrumentation. COVERAGE_BUILD turns the compile-time code (constexpr) into runtime code that coverage can
# count: see include/bitbishop/config.hpp.
add_compile_definitions(COVERAGE_BUILD)
add_compile_options(-fprofile-instr-generate -fcoverage-mapping)
add_link_options(-fprofile-instr-generate)

# Test preset whose tests the coverage targets run. Its LLVM_PROFILE_FILE (CMakePresets.json) must write the
# profiles in COVERAGE_DIR.
set(CTEST_PRESET "quick-validation-clang-debug"
    CACHE STRING "Coverage tier (quick-validation-clang-debug, intermediate-validation-clang-debug, deep-validation-clang-debug, full-suite-clang-debug)")

set(COVERAGE_DIR "${CMAKE_BINARY_DIR}/coverage/${CTEST_PRESET}")
set(PROFDATA_FILE "${COVERAGE_DIR}/coverage.profdata")

add_custom_target(_coverage-run-tests
    COMMAND ${CMAKE_CTEST_COMMAND} --preset ${CTEST_PRESET} --output-on-failure
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    COMMENT "Running tests for preset ${CTEST_PRESET}"
    USES_TERMINAL
)

add_custom_target(_coverage-merge
    COMMAND ${CMAKE_COMMAND} -E make_directory "${COVERAGE_DIR}"
    COMMAND ${CMAKE_COMMAND}
        "-DCOVERAGE_DIR=${COVERAGE_DIR}"
        "-DPROFDATA_FILE=${PROFDATA_FILE}"
        "-DLLVM_PROFDATA=${LLVM_PROFDATA}"
        -P "${CMAKE_SOURCE_DIR}/cmake/coverage/target_coverage_merge.cmake"
    BYPRODUCTS "${PROFDATA_FILE}"
    COMMENT "Merging LLVM coverage profiles for ${CTEST_PRESET}"
    VERBATIM
)
add_dependencies(_coverage-merge _coverage-run-tests)

_coverage_add_report_target(coverage-html html "Generating LLVM HTML coverage report")
_coverage_add_report_target(coverage-summary console "Generating LLVM coverage summary")
_coverage_add_report_target(coverage-json json "Exporting LLVM coverage as JSON")
_coverage_add_report_target(coverage-markdown markdown "Generating GitHub Actions coverage summary")
_coverage_add_report_target(coverage-shieldsio shieldsio "Generating Shields.io coverage badge")
