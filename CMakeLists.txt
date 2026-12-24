cmake_minimum_required(VERSION 3.20)
project("simplerandom"
LANGUAGES C
DESCRIPTION "Simple pseudo-random number generators library"
VERSION 0.14.0)

include(GNUInstallDirs)
include(CTest)
include(CMakePackageConfigHelpers)

option(WITH_CXXTEST "Build cxxtest unit tests (requires cxxtest)" OFF)

set(simplerandom_sources
    simplerandom.c
    simplerandom-discard.c
    bitcolumnmatrix.c
    maths.c
)
set(simplerandom_private_headers
    bitcolumnmatrix.h
    maths.h
)
set(simplerandom_public_headers
    simplerandom.h
    simplerandom-c.h
    simplerandom-cpp.h
)

add_library(simplerandom SHARED "")
target_sources(simplerandom PRIVATE
    ${simplerandom_sources}
    ${simplerandom_private_headers}
    ${simplerandom_public_headers}
)
target_include_directories(simplerandom PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/simplerandom>
)
set_target_properties(simplerandom PROPERTIES
    PUBLIC_HEADER "${simplerandom_public_headers}"
    VERSION 8.0.2
    SOVERSION 8
    WINDOWS_EXPORT_ALL_SYMBOLS ON
)

configure_file(simplerandom.pc.in simplerandom.pc @ONLY)

set(simplerandom_cmake_config_dir "${CMAKE_INSTALL_LIBDIR}/cmake/simplerandom")
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/simplerandomConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/simplerandomConfig.cmake"
    INSTALL_DESTINATION "${simplerandom_cmake_config_dir}"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/simplerandomConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

install(TARGETS simplerandom
    EXPORT simplerandomTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME}
)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)

install(EXPORT simplerandomTargets
    FILE simplerandomTargets.cmake
    NAMESPACE simplerandom::
    DESTINATION "${simplerandom_cmake_config_dir}"
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/simplerandomConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/simplerandomConfigVersion.cmake"
    DESTINATION "${simplerandom_cmake_config_dir}"
)
