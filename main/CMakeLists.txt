# bitbishop: the UCI engine. sandbox: a playground to try things out with the library.
add_executable(bitbishop bitbishop.cpp)
add_executable(sandbox sandbox.cpp)

target_link_libraries(bitbishop PRIVATE Bitbishop)
target_link_libraries(sandbox PRIVATE Bitbishop)

set_target_properties(bitbishop sandbox PROPERTIES FOLDER executables)
