# clang-tidy target: lints the C++ sources of the project, following .clang-tidy.
#
# Each source file gets its own build rule, which runs clang-tidy on it and then touches an empty <file>.tidy
# stamp in build/linting/. The build tool runs these rules in parallel, and only for the files changed since
# their last successful run.
#
# clang-tidy needs the compile flags of each file (include directories, C++ standard...):
# - the Ninja and Makefile generators export them to compile_commands.json, given to clang-tidy with -p;
# - the other generators (Visual Studio, Xcode) cannot export that file, so the flags are passed after "--".
#   Without them, clang-tidy reports "file not found" errors and bogus diagnostics.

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
        # The tests need the GoogleTest headers, only found when the tests are configured
        file(GLOB_RECURSE CLANG_TIDY_TEST_SOURCES
            "${CMAKE_SOURCE_DIR}/tests/*.cpp"
            "${CMAKE_SOURCE_DIR}/tests/*.hpp"
        )
        list(APPEND CLANG_TIDY_SOURCES ${CLANG_TIDY_TEST_SOURCES})
    endif()

    # Options of clang-tidy itself (before "--")
    set(CLANG_TIDY_EXTRA_ARGS)
    if(APPLE)
        # Unlike Apple Clang, the clang-tidy of LLVM does not know where the macOS SDK is: give it its system headers
        execute_process(
            COMMAND xcrun --show-sdk-path
            OUTPUT_VARIABLE MACOS_SDK
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        list(APPEND CLANG_TIDY_EXTRA_ARGS "--extra-arg=-isysroot" "--extra-arg=${MACOS_SDK}")
    endif()

    # Compile flags of the linted files (see the top of this file)
    if(CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
        set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
        set(CLANG_TIDY_COMPILE_ARGS "-p=${CMAKE_BINARY_DIR}")
    else()
        # Generator expressions are evaluated at generation time, once every target exists, and the resulting
        # lists are split into separate arguments by COMMAND_EXPAND_LISTS.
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
                # Third-party headers are system headers, as in compile_commands.json: the diagnostics coming from
                # GoogleTest macro expansions are not reported
                "$<LIST:TRANSFORM,$<TARGET_PROPERTY:GTest::gtest,INTERFACE_INCLUDE_DIRECTORIES>,PREPEND,-isystem>"
            )
        endif()
        if(MSVC)
            # clang-tidy comes from a separate LLVM install whose version is unrelated to the MSVC toolset: the MSVC
            # standard library refuses older Clang versions unless this check is disabled
            list(APPEND CLANG_TIDY_COMPILE_ARGS "-D_ALLOW_COMPILER_AND_STL_VERSION_MISMATCH")
        endif()
    endif()

    set(TIDY_OUTPUT_FILES)
    foreach(SRC IN LISTS CLANG_TIDY_SOURCES)
        file(RELATIVE_PATH REL_SRC ${CMAKE_SOURCE_DIR} ${SRC})
        set(TIDY_OUT "${CMAKE_BINARY_DIR}/linting/${REL_SRC}.tidy")
        get_filename_component(TIDY_DIR ${TIDY_OUT} DIRECTORY)
        file(MAKE_DIRECTORY ${TIDY_DIR})

        add_custom_command(
            OUTPUT ${TIDY_OUT}
            COMMAND ${CLANG_TIDY_BIN} ${SRC} ${CLANG_TIDY_EXTRA_ARGS} ${CLANG_TIDY_COMPILE_ARGS}
            COMMAND ${CMAKE_COMMAND} -E touch ${TIDY_OUT}
            DEPENDS ${SRC}
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
            COMMENT "Tidying ${REL_SRC}"
            VERBATIM
            COMMAND_EXPAND_LISTS
        )
        list(APPEND TIDY_OUTPUT_FILES ${TIDY_OUT})
    endforeach()

    add_custom_target(clang-tidy
        DEPENDS ${TIDY_OUTPUT_FILES}
        COMMENT "Running clang-tidy"
    )
else()
    message(STATUS "clang-tidy not found. Skipping clang-tidy target.")
endif()
