
# Compiler warnings: the code base is kept warning-free on every supported compiler.
if (MSVC)
    add_compile_options(/W4)
else ()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif ()

if (MSVC)
    # Sources are UTF-8 encoded (some comments use non-ASCII characters such as arrows or dashes):
    # tell MSVC to read them as UTF-8 instead of the local code page.
    add_compile_options(/utf-8)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(
        "$<$<CONFIG:Debug>:-O0>"
        "$<$<CONFIG:Debug>:-g>"
        "$<$<CONFIG:Debug>:-fno-inline>"
        "$<$<CONFIG:Debug>:-fno-inline-functions>"
        "$<$<CONFIG:Debug>:-fno-omit-frame-pointer>"
    )

    # Debug builds (used for coverage) link the whole library into every executable, so that
    # library code that no test calls still shows up (as uncovered) in coverage reports.
    if(APPLE)
        # macOS specific: force_load
        add_link_options(
            "$<$<CONFIG:Debug>:-Wl,-force_load,$<TARGET_FILE:Bitbishop>>"
        )
    elseif(UNIX AND NOT APPLE)
        # Linux specific: --whole-archive
        # Note: Linux uses --whole-archive / --no-whole-archive pairs
        add_link_options(
            "$<$<CONFIG:Debug>:-Wl,--whole-archive>"
            "$<$<CONFIG:Debug>:-Wl,$<TARGET_FILE:Bitbishop>>"
            "$<$<CONFIG:Debug>:-Wl,--no-whole-archive>"
        )
    endif()
endif()
