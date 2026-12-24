# Build the simplerandom library statically for testing
add_library(simplerandom_static STATIC
    ../simplerandom.c
    ../simplerandom-discard.c
    ../bitcolumnmatrix.c
    ../maths.c
)
target_include_directories(simplerandom_static PUBLIC ..)

# Tests use Unity unit test framework
add_library(Unity STATIC unity/unity.c)
target_compile_definitions(Unity PUBLIC UNITY_INCLUDE_PRINT_FORMATTED UNITY_SUPPORT_64)
target_include_directories(Unity PUBLIC unity)

# Test of the random number generators
add_executable(test_simplerandom test_simplerandom.c)
target_link_libraries(test_simplerandom Unity simplerandom_static)
add_test(NAME test_simplerandom COMMAND test_simplerandom)

# Test of the integer maths functions
add_executable(test_maths test_maths.c)
target_link_libraries(test_maths Unity simplerandom_static)
add_test(NAME test_maths COMMAND test_maths)

# Test of the bit column matrix functions
add_executable(test_bitcolumnmatrix test_bitcolumnmatrix.c)
target_link_libraries(test_bitcolumnmatrix Unity simplerandom_static)
add_test(NAME test_bitcolumnmatrix COMMAND test_bitcolumnmatrix)
