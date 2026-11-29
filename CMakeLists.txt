cmake_minimum_required(VERSION 3.27)

project(
    BitBishop
    VERSION 0.1.3
    LANGUAGES CXX
    DESCRIPTION "BitBishop is a modern chess engine written in C++23, built as a personal learning project around bitboards, move generation, search, and engine architecture."
    HOMEPAGE_URL "https://github.com/Hardcode3/BitBishop"
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Group targets in folders in the IDEs that support it (Visual Studio, Xcode)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(COMPILE_EXEC "Compile executable targets or discard them" ON)
option(COMPILE_TESTS "Compile tests or discard them" ON)
option(COMPILE_PACKAGE "Enable packaging with CPack (the install rules are always defined)" ON)

# Version header (BitBishop.h), generated in the build directory: each preset has its own copy, and configuring
# never writes to the source tree
set(BITBISHOP_GENERATED_INCLUDE_DIR "${PROJECT_BINARY_DIR}/generated")
configure_file(cmake/BitBishop.h.in "${BITBISHOP_GENERATED_INCLUDE_DIR}/BitBishop.h")

include(cmake/llvm_tools.cmake)
include(cmake/clang_format.cmake)
include(cmake/clang_tidy.cmake)
include(cmake/compile_options.cmake)
include(cmake/coverage/define_coverage_targets.cmake)

add_subdirectory(src/bitbishop)

if(COMPILE_EXEC)
    add_subdirectory(main)
endif()

if(COMPILE_TESTS)
    enable_testing()
    find_package(GTest CONFIG REQUIRED)
    add_subdirectory(tests)
endif()

if(COMPILE_PACKAGE)
    # CPack names and versions the package after the project
    set(CPACK_GENERATOR "TGZ" CACHE STRING "Package generators (TGZ, DEB, RPM...)")
    include(CPack)
endif()
