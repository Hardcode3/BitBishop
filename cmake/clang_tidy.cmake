# -----------------------------------------------------------------------------------
# Defines a CMake custom target 'clang-tidy' to run clang-tidy on project's sources.
#
# Strategy: Parallel & Incremental
# Instead of running one massive command, we define a dependency graph where:
# 1. Each source file corresponds to a dummy output file (*.tidy).
# 2. These outputs are generated in parallel by the build system (Ninja/Make/MSBuild).
# 3. Successful runs 'touch' the dummy file, enabling incremental builds (only
#    changed files are re-analyzed).
#
# Compile flags:
# clang-tidy must know the flags of each file (include directories, C++ standard...).
# - Ninja and Makefile generators export them to compile_commands.json, given to clang-tidy with -p.
# - Other generators (Visual Studio, Xcode) cannot export that file: the flags are then passed
#   explicitly after "--". Without them, clang-tidy would run without include paths and report
#   "file not found" errors and bogus diagnostics.
#
# It only works if clang-tidy is found.
# -----------------------------------------------------------------------------------

bitbishop_find_llvm_tool(CLANG_TIDY_BIN clang-tidy
    "On Windows, clang-tidy reads the Visual Studio standard library, which needs a recent LLVM "
    "(20 or newer for Visual Studio 2026). "
)

if(CLANG_TIDY_BIN)
    file(GLOB_RECURSE CLANG_TIDY_SOURCES
        "${CMAKE_SOURCE_DIR}/src/*.cpp"
        "${CMAKE_SOURCE_DIR}/include/*.hpp"
        "${CMAKE_SOURCE_DIR}/main/*.cpp"
    )
    if(COMPILE_TESTS)
        # Tests need GoogleTest headers, only available when the test suite is configured
        file(GLOB_RECURSE CLANG_TIDY_TEST_SOURCES
            "${CMAKE_SOURCE_DIR}/tests/*.cpp"
            "${CMAKE_SOURCE_DIR}/tests/*.hpp"
        )
        list(APPEND CLANG_TIDY_SOURCES ${CLANG_TIDY_TEST_SOURCES})
    endif()

    # Options given to clang-tidy itself (before "--")
    set(CLANG_TIDY_EXTRA_ARGS)
    if(APPLE)
        # Clang-Tidy requires extra arguments on macOS:
        # - It "reconstructs" the compilation process
        # - And depends on the flags provided by `compile_commands.json`
        # - Apple Clang needs an explicit mention of the standard lib and the sdk root
        # Linux does not need this because headers are in a standard location
        # Windows does not need this either
        # MacOS is stricter here
        execute_process(
            COMMAND xcrun --show-sdk-path
            OUTPUT_VARIABLE MACOS_SDK
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        list(APPEND CLANG_TIDY_EXTRA_ARGS "--extra-arg=-isysroot" "--extra-arg=${MACOS_SDK}")
    endif()

    # Compile flags of the analyzed files (see the header of this file)
    if(CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
        set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
        set(CLANG_TIDY_COMPILE_ARGS "-p=${CMAKE_BINARY_DIR}")
    else()
        # Generator expressions are evaluated at generation time, once every target exists, and the
        # resulting lists are split into separate arguments by COMMAND_EXPAND_LISTS.
        # (No literal ";" here: this list is expanded unquoted, which would split the expressions.)
        set(CLANG_TIDY_COMPILE_ARGS
            "--"
            "-std=c++${CMAKE_CXX_STANDARD}"
            # Library include directories (include/ and the generated BitBishop.h).
            # FILTER drops the empty entry left by $<INSTALL_INTERFACE:...>.
            "$<LIST:TRANSFORM,$<FILTER:$<TARGET_PROPERTY:Bitbishop,INCLUDE_DIRECTORIES>,INCLUDE,.+>,PREPEND,-I>"
        )
        if(COMPILE_TESTS)
            list(APPEND CLANG_TIDY_COMPILE_ARGS
                "-I${CMAKE_SOURCE_DIR}/tests"
                # Third-party headers are system headers, as in compile_commands.json: diagnostics coming from
                # GoogleTest macro expansions are not reported
                "$<LIST:TRANSFORM,$<TARGET_PROPERTY:GTest::gtest,INTERFACE_INCLUDE_DIRECTORIES>,PREPEND,-isystem>"
            )
        endif()
        if(MSVC)
            # clang-tidy comes from a separate LLVM install whose version is unrelated to the MSVC toolset:
            # the MSVC standard library refuses older Clang versions unless this check is disabled.
            list(APPEND CLANG_TIDY_COMPILE_ARGS "-D_ALLOW_COMPILER_AND_STL_VERSION_MISMATCH")
        endif()
    endif()

    set(TIDY_OUTPUT_FILES)
    foreach(SRC ${CLANG_TIDY_SOURCES})
        # Calculate a unique dummy output path for every source file
        file(RELATIVE_PATH REL_SRC ${CMAKE_SOURCE_DIR} ${SRC})
        set(TIDY_OUT "${CMAKE_BINARY_DIR}/linting/${REL_SRC}.tidy")

        get_filename_component(TIDY_DIR ${TIDY_OUT} DIRECTORY)
        file(MAKE_DIRECTORY ${TIDY_DIR})

        # Define an independent build rule for this specific source file.
        # This allows the build system to schedule these jobs in parallel across CPU cores.
        add_custom_command(
            OUTPUT ${TIDY_OUT}
            COMMAND ${CLANG_TIDY_BIN}
                    ${SRC}
                    ${CLANG_TIDY_EXTRA_ARGS}
                    ${CLANG_TIDY_COMPILE_ARGS}
            # Touch the timestamp file on success to mark this file as "done"
            COMMAND ${CMAKE_COMMAND} -E touch ${TIDY_OUT}
            DEPENDS ${SRC}
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
            COMMENT "Tidying ${REL_SRC}"
            VERBATIM
            COMMAND_EXPAND_LISTS
        )
        list(APPEND TIDY_OUTPUT_FILES ${TIDY_OUT})
    endforeach()

    # The master target depends on all the individual dummy files, triggering the parallel build
    add_custom_target(clang-tidy
        DEPENDS ${TIDY_OUTPUT_FILES}
        COMMENT "Running clang-tidy"
    )

else()
    message(STATUS "clang-tidy not found. Skipping clang-tidy target.")
endif()
