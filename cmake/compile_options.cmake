# Compile and link options of every target

# Warnings: the code base is kept warning-free on every supported compiler
if(MSVC)
    # /utf-8: the sources are UTF-8 (some comments use arrows or dashes), not in the local code page
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    # Debug builds, also used for coverage: no optimization nor inlining, so that the debugger and the coverage
    # reports follow the source code
    add_compile_options("$<$<CONFIG:Debug>:-O0;-g;-fno-inline;-fno-inline-functions;-fno-omit-frame-pointer>")

    # Debug builds link the whole library into every executable, so that the library code no test calls still
    # shows up in coverage reports, as uncovered
    if(APPLE)
        add_link_options("$<$<CONFIG:Debug>:-Wl,-force_load,$<TARGET_FILE:Bitbishop>>")
    elseif(UNIX)
        add_link_options("$<$<CONFIG:Debug>:-Wl,--whole-archive,$<TARGET_FILE:Bitbishop>,--no-whole-archive>")
    endif()
endif()
