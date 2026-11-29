# One test executable per tests/bitbishop/**/test_*.cpp file, registered in CTest with labels. The test presets
# select the tests to run by label (tier_quick, tier_intermediate, tier_deep): see CMakePresets.json and
# docs/cmake.md.

# Labels of the test executables that have no CTEST_ENTRIES
set(DEFAULT_TEST_LABELS unit tier_quick)

# Test executables split into several CTest tests, one per GoogleTest filter, each with its own labels.
# Format: "<test executable>|<gtest filter>|<comma-separated labels>"
set(CTEST_ENTRIES
    "test_perft|Smoke/PerftSmokeTest.*|perft,tier_quick"
    "test_perft|Validation/PerftValidationTest.*|perft,tier_intermediate"
    "test_perft|Exhaustive/PerftExhaustiveTest.*|perft,tier_deep"
)

# Registers the CTest tests of the test executable TEST_NAME: one per CTEST_ENTRIES entry, or a single one with
# the default labels
function(register_ctest_entries TEST_NAME)
    set(HAS_CUSTOM_ENTRIES FALSE)

    foreach(ENTRY IN LISTS CTEST_ENTRIES)
        string(REPLACE "|" ";" ENTRY_FIELDS "${ENTRY}")
        list(LENGTH ENTRY_FIELDS ENTRY_LEN)
        if(ENTRY_LEN LESS 3)
            message(FATAL_ERROR
                "Invalid CTEST_ENTRIES entry: '${ENTRY}' "
                "(expected: test|filter|labels with comma-separated labels)"
            )
        endif()
        list(GET ENTRY_FIELDS 0 ENTRY_TEST)
        list(GET ENTRY_FIELDS 1 ENTRY_FILTER)
        list(GET ENTRY_FIELDS 2 ENTRY_LABELS)

        if(NOT ENTRY_TEST STREQUAL TEST_NAME)
            continue()
        endif()
        set(HAS_CUSTOM_ENTRIES TRUE)

        # Test name made of the executable and the filter: test_perft_Smoke_PerftSmokeTest_star
        string(REPLACE "/" "_" CTEST_NAME "${TEST_NAME}_${ENTRY_FILTER}")
        string(REPLACE "." "_" CTEST_NAME "${CTEST_NAME}")
        string(REPLACE "*" "star" CTEST_NAME "${CTEST_NAME}")
        string(REPLACE "," ";" ENTRY_LABELS "${ENTRY_LABELS}")

        add_test(NAME ${CTEST_NAME} COMMAND ${TEST_NAME} --gtest_filter=${ENTRY_FILTER})
        set_tests_properties(${CTEST_NAME} PROPERTIES LABELS "${ENTRY_LABELS}")
    endforeach()

    if(NOT HAS_CUSTOM_ENTRIES)
        add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
        set_tests_properties(${TEST_NAME} PROPERTIES LABELS "${DEFAULT_TEST_LABELS}")
    endif()
endfunction()

file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bitbishop/test_*.cpp")
# Test helpers, header-only: listed in every test executable so that IDEs show them
file(GLOB_RECURSE TEST_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bitbishop/*.hpp")

foreach(TEST_SOURCE IN LISTS TEST_SOURCES)
    get_filename_component(TEST_NAME "${TEST_SOURCE}" NAME_WE)
    add_executable(${TEST_NAME} "${TEST_SOURCE}" ${TEST_HEADERS})
    target_link_libraries(${TEST_NAME} PRIVATE Bitbishop GTest::gtest_main)
    target_include_directories(${TEST_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    set_target_properties(${TEST_NAME} PROPERTIES FOLDER Tests)
    register_ctest_entries(${TEST_NAME})
endforeach()
