# Merges the raw coverage profiles (*.profraw) written by the tests into a single profile (.profdata).
#
# Run in script mode by the _coverage-merge target (see define_coverage_targets.cmake):
#   cmake -DCOVERAGE_DIR=... -DPROFDATA_FILE=... -DLLVM_PROFDATA=... -P target_coverage_merge.cmake
#
# Inputs:
#   COVERAGE_DIR   directory of the *.profraw files
#   PROFDATA_FILE  merged profile to write
#   LLVM_PROFDATA  path to llvm-profdata

file(GLOB PROFRAW_FILES "${COVERAGE_DIR}/*.profraw")

list(LENGTH PROFRAW_FILES NUM_FILES)
if(NUM_FILES EQUAL 0)
    message(FATAL_ERROR "No .profraw files found in ${COVERAGE_DIR}. Did you run the tests with the correct preset?")
endif()

message(STATUS "Merging ${NUM_FILES} coverage profile(s)...")

execute_process(
    COMMAND ${LLVM_PROFDATA} merge --sparse ${PROFRAW_FILES} -o ${PROFDATA_FILE}
    RESULT_VARIABLE RES
    ERROR_VARIABLE ERR
)

if(NOT RES EQUAL 0)
    message(FATAL_ERROR "llvm-profdata merge failed:\n${ERR}")
endif()

message(STATUS "Coverage data merged successfully: ${PROFDATA_FILE}")
