# Build the simplerandom library statically for testing
add_library(simplerandom_static STATIC
    ../simplerandom.c
    ../simplerandom-discard.c
    ../bitcolumnmatrix.c
    ../maths.c
)
target_include_directories(simplerandom_static PUBLIC ..)

# Basic test
add_executable(test_simple test_simple.c)
target_link_libraries(test_simple simplerandom_static)
add_test(NAME test_simple COMMAND test_simple)

# Optional cxxtest unit tests
if(WITH_CXXTEST)
    enable_language(CXX)
    find_program(CXXTESTGEN cxxtestgen REQUIRED)
    find_path(CXXTEST_INCLUDE_DIR cxxtest/TestSuite.h REQUIRED)

    set(test_runner_cpp "${CMAKE_CURRENT_BINARY_DIR}/runner.cpp")
    add_custom_command(
        OUTPUT "${test_runner_cpp}"
        COMMAND "${CXXTESTGEN}" -o "${test_runner_cpp}" --error-printer
            "${CMAKE_CURRENT_SOURCE_DIR}/test_runner.h"
        DEPENDS test_runner.h
        COMMENT "Generating cxxtest runner"
    )
    add_executable(test_runner "${test_runner_cpp}")
    target_include_directories(test_runner PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CXXTEST_INCLUDE_DIR}"
    )
    target_link_libraries(test_runner simplerandom_static)
    add_test(NAME test_runner COMMAND test_runner)
endif()
