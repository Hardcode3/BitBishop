# Helpers of write_markdown_summary.cmake and write_shieldsio_badge.cmake, which read the coverage table printed by
# "llvm-cov report": one row per file, then a TOTAL row, with these columns:
#   Filename | Regions Missed Cover | Functions Missed Executed | Lines Missed Cover | Branches Missed Cover

# Runs the llvm-cov command COMMAND (a list) and returns the lines of its output in OUT_LINES
function(_cov_execute_command COMMAND OUT_LINES)
    if(NOT COMMAND)
        message(FATAL_ERROR "No llvm-cov command given")
    endif()

    execute_process(
        COMMAND ${COMMAND}
        OUTPUT_VARIABLE OUTPUT
        ERROR_VARIABLE ERR
        RESULT_VARIABLE RES
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(NOT RES EQUAL 0)
        message(FATAL_ERROR "llvm-cov report failed:\n${ERR}")
    endif()

    string(REPLACE "\n" ";" LINES "${OUTPUT}")
    set(${OUT_LINES} "${LINES}" PARENT_SCOPE)
endfunction()

# Regex of a row of the table, capturing the file name (1) and the region (2), function (3), line (4) and branch
# (5) coverage: a percentage, or "-" when there is nothing to cover
function(_cov_row_regex OUT_REGEX)
    set(SEP "[ \t]+")
    set(NUM "[0-9]+")
    set(PCT "([0-9.]+%|-)")
    set(COLUMNS "${SEP}${NUM}${SEP}${NUM}${SEP}${PCT}")
    set(${OUT_REGEX} "^(.+)${COLUMNS}${COLUMNS}${COLUMNS}${COLUMNS}$" PARENT_SCOPE)
endfunction()

# Reads the total coverage from the TOTAL row of COVERAGE_LINES. OUT_PARSED is FALSE when there is no such row.
function(_cov_parse_totals COVERAGE_LINES OUT_PARSED OUT_REGION OUT_FUNC OUT_LINE OUT_BRANCH)
    _cov_row_regex(ROW_REGEX)
    set(PARSED FALSE)
    foreach(LINE IN LISTS COVERAGE_LINES)
        if(LINE MATCHES "^TOTAL")
            if(LINE MATCHES "${ROW_REGEX}")
                set(PARSED TRUE)
                set(${OUT_REGION} "${CMAKE_MATCH_2}" PARENT_SCOPE)
                set(${OUT_FUNC}   "${CMAKE_MATCH_3}" PARENT_SCOPE)
                set(${OUT_LINE}   "${CMAKE_MATCH_4}" PARENT_SCOPE)
                set(${OUT_BRANCH} "${CMAKE_MATCH_5}" PARENT_SCOPE)
            endif()
            break()
        endif()
    endforeach()
    set(${OUT_PARSED} "${PARSED}" PARENT_SCOPE)
endfunction()

# Rating of a coverage percentage: shields.io color, icon and text
function(_cov_coverage_to_color COVERAGE OUT_NAMED_COLOR OUT_ICON OUT_TEXT)
    string(REGEX MATCH "[0-9]+" NUM "${COVERAGE}")

    if(NUM GREATER 90)
        set(NAMED_COLOR "brightgreen")
        set(ICON "🟢")
        set(TEXT "Good")
    elseif(NUM GREATER 70)
        set(NAMED_COLOR "yellow")
        set(ICON "🟡")
        set(TEXT "Fair")
    else()
        set(NAMED_COLOR "red")
        set(ICON "🔴")
        set(TEXT "Needs Improvement")
    endif()

    set(${OUT_NAMED_COLOR} "${NAMED_COLOR}" PARENT_SCOPE)
    set(${OUT_ICON} "${ICON}" PARENT_SCOPE)
    set(${OUT_TEXT} "${TEXT}" PARENT_SCOPE)
endfunction()
