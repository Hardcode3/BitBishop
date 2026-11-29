# clang-format target: formats the C++ sources of the project in place, following .clang-format.
#
# A single clang-format process formats the files one after the other. Its command line lists every file, so a
# much larger project could hit the command line length limit.

bitbishop_find_llvm_tool(CLANG_FORMAT_BIN clang-format)

if(CLANG_FORMAT_BIN)
    # Can be set when configuring, to format other files
    if(NOT CLANG_FORMAT_SOURCES)
        file(GLOB_RECURSE CLANG_FORMAT_SOURCES
            "${CMAKE_SOURCE_DIR}/src/*.cpp"
            "${CMAKE_SOURCE_DIR}/include/*.hpp"
            "${CMAKE_SOURCE_DIR}/main/*.cpp"
            "${CMAKE_SOURCE_DIR}/tests/*.cpp"
            "${CMAKE_SOURCE_DIR}/tests/*.hpp"
        )
    endif()

    add_custom_target(clang-format
        COMMAND ${CLANG_FORMAT_BIN} -i -style=file ${CLANG_FORMAT_SOURCES}
        COMMENT "Running clang-format"
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        VERBATIM
    )
else()
    message(STATUS "clang-format not found. clang-format target will not be available.")
endif()
