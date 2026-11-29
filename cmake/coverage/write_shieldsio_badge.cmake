# Defines write_shieldsio_coverage_badges(), which writes the total coverage of "llvm-cov report" as shields.io
# endpoint badges, published to GitHub Pages for the README: <COVERAGE_DIR>/shieldsio_<metric>_coverage_badge.json.
#
# Usage:
#   include("${CMAKE_CURRENT_LIST_DIR}/write_shieldsio_badge.cmake")
#   write_shieldsio_coverage_badges(
#       COVERAGE_DIR <directory of the badges>
#       COMMAND      <llvm-cov report command>
#   )

include(${CMAKE_CURRENT_LIST_DIR}/coverage_common.cmake)

# Writes the badge BADGE_FILE_NAME of a coverage value, from shieldsio_coverage_badge.json.in
function(_cov_write_badge COVERAGE_DIR COV_VALUE BADGE_LABEL BADGE_FILE_NAME)
    _cov_coverage_to_color("${COV_VALUE}" BADGE_NAMED_COLOR BADGE_ICON BADGE_TEXT)
    set(BADGE_FILE "${COVERAGE_DIR}/${BADGE_FILE_NAME}")
    configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/shieldsio_coverage_badge.json.in" "${BADGE_FILE}" @ONLY)
    message(STATUS "Shields.io ${BADGE_LABEL} badge written to: ${BADGE_FILE}")
endfunction()

function(write_shieldsio_coverage_badges)
    cmake_parse_arguments(ARG "" "COVERAGE_DIR" "COMMAND" ${ARGN})
    if(NOT ARG_COMMAND)
        message(FATAL_ERROR "No COMMAND passed to write_shieldsio_coverage_badges")
    endif()

    _cov_execute_command("${ARG_COMMAND}" COVERAGE_LINES)
    _cov_parse_totals("${COVERAGE_LINES}" PARSED REGION_COV FUNC_COV LINE_COV BRANCH_COV)
    message(STATUS "Extracted region coverage   ${REGION_COV}")
    message(STATUS "Extracted function coverage ${FUNC_COV}")
    message(STATUS "Extracted line coverage     ${LINE_COV}")
    message(STATUS "Extracted branch coverage   ${BRANCH_COV}")

    if(NOT PARSED)
        message(WARNING "Could not parse TOTAL line from coverage output.")
        return()
    endif()

    _cov_write_badge("${ARG_COVERAGE_DIR}" "${REGION_COV}" "Region Coverage" "shieldsio_region_coverage_badge.json")
    _cov_write_badge("${ARG_COVERAGE_DIR}" "${FUNC_COV}" "Function Coverage" "shieldsio_function_coverage_badge.json")
    _cov_write_badge("${ARG_COVERAGE_DIR}" "${LINE_COV}" "Line Coverage" "shieldsio_line_coverage_badge.json")
    _cov_write_badge("${ARG_COVERAGE_DIR}" "${BRANCH_COV}" "Branch Coverage" "shieldsio_branch_coverage_badge.json")
endfunction()
