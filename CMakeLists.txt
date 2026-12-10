cmake_minimum_required(VERSION 3.20)

project(Reflection VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(REFLECTION_BUILD_TESTS "Build test executable" OFF)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # Match xmake default on Windows: /MD
    cmake_policy(SET CMP0091 NEW)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
endif()

# Header-only library target
add_library(reflection INTERFACE)
add_library(reflection::reflection ALIAS reflection)

target_include_directories(reflection
    INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/reflection-deps>
)

target_compile_features(reflection INTERFACE cxx_std_23)
target_compile_definitions(reflection INTERFACE $<INSTALL_INTERFACE:JSONC_USE_EXPECTED>)

if(WIN32)
    target_compile_definitions(reflection INTERFACE NOMINMAX UNICODE)
endif()

if(MSVC)
    target_compile_options(reflection INTERFACE /utf-8 /W4)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(reflection INTERFACE -Wall -Wextra)
endif()

if(NOT MSVC)
    target_compile_options(reflection INTERFACE -fvisibility=hidden)
endif()

include(FetchContent)

# Disable JSONC C API in this project; only C++ API is needed.
set(JSONC_BUILD_C_API OFF CACHE BOOL "Build the JSONC C API")

if(DEFINED JSONC_USE_EXPECTED AND NOT JSONC_USE_EXPECTED)
    message(FATAL_ERROR "Reflection requires JSONC_USE_EXPECTED=ON")
endif()

set(JSONC_USE_EXPECTED ON CACHE BOOL "Use explicit JSONC errors")
FetchContent_Declare(
    libjsonc
    GIT_REPOSITORY https://github.com/SculkCatalystMC/libjsonc.git
    GIT_TAG 3b6553f433b0bde414bf77d156fd59be8d9cf5b0
)
FetchContent_Declare(
    boost_pfr
    GIT_REPOSITORY https://github.com/boostorg/pfr.git
    GIT_TAG 2.2.0
)
FetchContent_Declare(
    magic_enum
    GIT_REPOSITORY https://github.com/Neargye/magic_enum.git
    GIT_TAG v0.9.7
)
FetchContent_MakeAvailable(libjsonc boost_pfr magic_enum)

if(NOT JSONC_MAX_PARSE_DEPTH STREQUAL "")
    target_compile_definitions(reflection INTERFACE "$<INSTALL_INTERFACE:JSONC_MAX_PARSE_DEPTH=${JSONC_MAX_PARSE_DEPTH}>")
endif()

if(TARGET magic_enum::magic_enum)
    target_link_libraries(reflection INTERFACE $<BUILD_INTERFACE:magic_enum::magic_enum>)
endif()

if(TARGET boost_pfr)
    target_link_libraries(reflection INTERFACE $<BUILD_INTERFACE:boost_pfr>)
elseif(TARGET Boost::pfr)
    target_link_libraries(reflection INTERFACE $<BUILD_INTERFACE:Boost::pfr>)
endif()

target_link_libraries(reflection INTERFACE $<BUILD_INTERFACE:libjsonc::libjsonc>)

if(NOT TARGET magic_enum::magic_enum)
    message(FATAL_ERROR "magic_enum fetch failed or target is unavailable.")
endif()

if(NOT TARGET boost_pfr AND NOT TARGET Boost::pfr)
    message(FATAL_ERROR "boost_pfr fetch failed or target is unavailable.")
endif()

if(NOT TARGET libjsonc::libjsonc AND NOT TARGET libjsonc)
    message(FATAL_ERROR "libjsonc fetch failed or target is unavailable.")
endif()

if(REFLECTION_BUILD_TESTS)
    enable_testing()
    add_executable(reflection_tests
        test/main.cpp
        test/test_jsonc.cpp
    )

    target_include_directories(reflection_tests PRIVATE test)
    target_link_libraries(reflection_tests PRIVATE reflection::reflection)
    add_test(NAME reflection_tests COMMAND reflection_tests)
    set_tests_properties(reflection_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

    if(MSVC)
        target_compile_options(reflection_tests PRIVATE /EHsc)

        if(CMAKE_CXX_CLANG_TIDY)
            # clang-tidy does not reliably inherit clang-cl's exception mode from the compile command.
            set_property(TARGET reflection_tests APPEND PROPERTY CXX_CLANG_TIDY
                "--extra-arg=/EHsc"
            )
        endif()
    elseif(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(reflection_tests PRIVATE -Wa,-mbig-obj)
    endif()

    if(MSVC)
        target_compile_options(reflection_tests PRIVATE $<$<CONFIG:Release>:/O2>)
    else()
        target_compile_options(reflection_tests PRIVATE $<$<CONFIG:Release>:-O3>)
    endif()
endif()

install(TARGETS reflection EXPORT reflectionTargets)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY "${libjsonc_SOURCE_DIR}/include/sculk/jsonc"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/reflection-deps/sculk"
)
install(DIRECTORY "${boost_pfr_SOURCE_DIR}/include/boost"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/reflection-deps"
)
install(DIRECTORY "${magic_enum_SOURCE_DIR}/include/magic_enum"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/reflection-deps"
)

if(JSONC_USE_TSL_ORDERED_MAP)
    target_compile_definitions(reflection INTERFACE $<INSTALL_INTERFACE:JSONC_USE_TSL_ORDERED_MAP>)
    install(DIRECTORY "${tsl_ordered_map_SOURCE_DIR}/include/tsl"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/reflection-deps"
    )
endif()

install(FILES "${libjsonc_SOURCE_DIR}/LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/reflection/licenses" RENAME libjsonc.txt)
install(FILES "${boost_pfr_SOURCE_DIR}/LICENSE_1_0.txt" DESTINATION "${CMAKE_INSTALL_DATADIR}/reflection/licenses" RENAME boost-pfr.txt)
install(FILES "${magic_enum_SOURCE_DIR}/LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/reflection/licenses" RENAME magic-enum.txt)

if(JSONC_USE_TSL_ORDERED_MAP)
    install(FILES "${tsl_ordered_map_SOURCE_DIR}/LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/reflection/licenses" RENAME tsl-ordered-map.txt)
endif()

install(EXPORT reflectionTargets
    FILE reflectionTargets.cmake
    NAMESPACE reflection::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/reflection
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/reflectionConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/reflectionConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/reflection"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/reflectionConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/reflectionConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/reflectionConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/reflection"
)
