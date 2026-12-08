# Writes a coverage report with llvm-cov, from the merged coverage profile of the tests of a test preset.
#
# Run in script mode by the coverage report targets (see define_coverage_targets.cmake):
#   cmake -DCOVERAGE_DIR=... -DPROFDATA_FILE=... -DCTEST_PRESET=... -DLLVM_COV=... -DPROJECT_SOURCE_DIR=...
#         -DPROJECT_NAME=... -DREPORT_MODE=... -P target_coverage_report.cmake
#
# Inputs:
#   COVERAGE_DIR        directory of the reports
#   PROFDATA_FILE       merged coverage profile (.profdata) of the tests
#   CTEST_PRESET        test preset whose test executables are measured
#   LLVM_COV            path to llvm-cov
#   PROJECT_SOURCE_DIR  root of the repository
#   PROJECT_NAME        name of the project, in the title of the HTML report
#   REPORT_MODE         html, console, json, markdown or shieldsio

# (No IN_LIST: script mode runs without cmake_minimum_required(), so with the policies of CMake 2.x)
set(_valid_modes html console json markdown shieldsio)
list(FIND _valid_modes "${REPORT_MODE}" _mode_index)
if(_mode_index EQUAL -1)
    message(FATAL_ERROR "REPORT_MODE is '${REPORT_MODE}', it must be one of: html, console, json, markdown, shieldsio")
endif()
foreach(_input COVERAGE_DIR PROFDATA_FILE CTEST_PRESET LLVM_COV PROJECT_SOURCE_DIR PROJECT_NAME)
    if(NOT DEFINED ${_input})
        message(FATAL_ERROR "${_input} must be defined")
    endif()
endforeach()

# Test executables of the preset: the first word of the command of each of its tests
execute_process(
    COMMAND ${CMAKE_CTEST_COMMAND} -N --show-only=json-v1 --preset ${CTEST_PRESET}
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    OUTPUT_VARIABLE CTEST_JSON
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE RES
)
if(NOT RES EQUAL 0)
    message(FATAL_ERROR "Failed to query CTest for preset ${CTEST_PRESET}")
endif()

string(JSON TESTS_COUNT ERROR_VARIABLE JSON_ERROR LENGTH "${CTEST_JSON}" "tests")
if(JSON_ERROR)
    message(FATAL_ERROR "Failed to parse CTest JSON: ${JSON_ERROR}")
endif()

set(COVERAGE_BINS "")
math(EXPR LAST "${TESTS_COUNT} - 1")
foreach(IDX RANGE ${LAST})
    string(JSON CMD ERROR_VARIABLE JSON_ERROR GET "${CTEST_JSON}" "tests" ${IDX} "command")
    if(NOT JSON_ERROR)
        string(JSON EXE ERROR_VARIABLE JSON_ERROR GET "${CMD}" 0)
        if(NOT JSON_ERROR AND EXISTS "${EXE}")
            list(APPEND COVERAGE_BINS "${EXE}")
        endif()
    endif()
endforeach()
list(REMOVE_DUPLICATES COVERAGE_BINS)

if(NOT COVERAGE_BINS)
    message(FATAL_ERROR "No test executables found for preset ${CTEST_PRESET}")
endif()
list(LENGTH COVERAGE_BINS COVERAGE_BINS_SIZE)
message(STATUS "Collected ${COVERAGE_BINS_SIZE} binaries for coverage")

# llvm-cov <show|report|export> <first executable> -object=<other executable>... <options>
if(REPORT_MODE STREQUAL "html")
    set(COV_SUBCOMMAND show)
elseif(REPORT_MODE STREQUAL "json")
    set(COV_SUBCOMMAND export)
else()
    set(COV_SUBCOMMAND report)
endif()
list(POP_FRONT COVERAGE_BINS FIRST_BIN)
list(TRANSFORM COVERAGE_BINS PREPEND "-object=")
set(COV_COMMAND
    "${LLVM_COV}" ${COV_SUBCOMMAND} "${FIRST_BIN}" ${COVERAGE_BINS}
    "-instr-profile=${PROFDATA_FILE}"
    "-path-equivalence=${PROJECT_SOURCE_DIR},${PROJECT_SOURCE_DIR}"
    "-ignore-filename-regex=tests/.*"
)

if(REPORT_MODE STREQUAL "html")
    execute_process(
        COMMAND ${COV_COMMAND}
            "-format=html"
            "-output-dir=${COVERAGE_DIR}/html"
            "-project-title=${PROJECT_NAME} (${CTEST_PRESET})"
            "-show-line-counts-or-regions"
            "-show-branches=count"
            "-show-instantiations=false"
            "${PROJECT_SOURCE_DIR}/src"
            "${PROJECT_SOURCE_DIR}/include"
            "${PROJECT_SOURCE_DIR}/main"
        RESULT_VARIABLE RES
        ERROR_VARIABLE ERR
    )
    if(NOT RES EQUAL 0)
        message(FATAL_ERROR "llvm-cov show failed:\n${ERR}")
    endif()
    message(STATUS "HTML coverage report: ${COVERAGE_DIR}/html/index.html")
    message(STATUS "HTML coverage directory: ${COVERAGE_DIR}/html")

elseif(REPORT_MODE STREQUAL "console")
    execute_process(
        COMMAND ${COV_COMMAND}
        RESULT_VARIABLE RES
        ERROR_VARIABLE ERR
    )
    if(NOT RES EQUAL 0)
        message(FATAL_ERROR "llvm-cov report failed:\n${ERR}")
    endif()

elseif(REPORT_MODE STREQUAL "json")
    execute_process(
        COMMAND ${COV_COMMAND}
        OUTPUT_FILE "${COVERAGE_DIR}/coverage.json"
        RESULT_VARIABLE RES
        ERROR_VARIABLE ERR
    )
    if(NOT RES EQUAL 0)
        message(FATAL_ERROR "llvm-cov export failed:\n${ERR}")
    endif()
    message(STATUS "JSON coverage export: ${COVERAGE_DIR}/coverage.json")

elseif(REPORT_MODE STREQUAL "markdown")
    include("${CMAKE_CURRENT_LIST_DIR}/write_markdown_summary.cmake")
    write_markdown_summary(
        COVERAGE_DIR       "${COVERAGE_DIR}"
        PRESET             "${CTEST_PRESET}"
        PROJECT_SOURCE_DIR "${PROJECT_SOURCE_DIR}"
        COMMAND            ${COV_COMMAND}
    )

elseif(REPORT_MODE STREQUAL "shieldsio")
    include("${CMAKE_CURRENT_LIST_DIR}/write_shieldsio_badge.cmake")
    write_shieldsio_coverage_badges(
        COVERAGE_DIR "${COVERAGE_DIR}"
        COMMAND      ${COV_COMMAND}
    )
endif()
