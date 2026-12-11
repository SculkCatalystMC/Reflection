cmake_minimum_required(VERSION 3.20)

project(Reflection VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(REFLECTION_BUILD_TESTS "Build test executable" OFF)
option(REFLECTION_ENABLE_JSONC "Enable JSONC reflection with libjsonc" OFF)
option(REFLECTION_ENABLE_JSON "Enable JSON reflection with Glaze" OFF)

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
)

target_compile_features(reflection INTERFACE cxx_std_23)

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

if(REFLECTION_ENABLE_JSON)
    if(CMAKE_VERSION VERSION_LESS 3.31)
        message(FATAL_ERROR "The Glaze JSON backend requires CMake 3.31 or newer")
    endif()

    include(FetchContent)
    FetchContent_Declare(
        glaze
        GIT_REPOSITORY https://github.com/stephenberry/glaze.git
        GIT_TAG 43b175e7446862b84ed07b2e5f5138433777680e
    )
    FetchContent_MakeAvailable(glaze)

    add_library(reflection_json INTERFACE)
    add_library(reflection::json ALIAS reflection_json)
    set_target_properties(reflection_json PROPERTIES EXPORT_NAME json)
    target_link_libraries(reflection_json INTERFACE reflection::reflection $<BUILD_INTERFACE:glaze::glaze>)
    target_include_directories(reflection_json INTERFACE $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/reflection-deps>)

    target_compile_options(reflection_json INTERFACE
        $<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/Zc:preprocessor>
        $<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/permissive->
        $<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/Zc:lambda>
    )
endif()

if(REFLECTION_ENABLE_JSONC)
    include(FetchContent)
    add_library(reflection_jsonc INTERFACE)
    add_library(reflection::jsonc ALIAS reflection_jsonc)
    set_target_properties(reflection_jsonc PROPERTIES EXPORT_NAME jsonc)
    target_link_libraries(reflection_jsonc INTERFACE reflection::reflection)
    target_include_directories(reflection_jsonc INTERFACE
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/reflection-deps>
    )
    target_compile_definitions(reflection_jsonc INTERFACE $<INSTALL_INTERFACE:JSONC_USE_EXPECTED>)

    # Disable JSONC C API in this project; only C++ API is needed.
    set(JSONC_BUILD_C_API OFF CACHE BOOL "Build the JSONC C API")

    if(DEFINED JSONC_USE_EXPECTED AND NOT JSONC_USE_EXPECTED)
        message(FATAL_ERROR "Reflection requires JSONC_USE_EXPECTED=ON")
    endif()

    set(JSONC_USE_EXPECTED ON CACHE BOOL "Use explicit JSONC errors")
    FetchContent_Declare(
        libjsonc
        GIT_REPOSITORY https://github.com/SculkCatalystMC/libjsonc.git
        GIT_TAG 4e11506ea6dabbeca8d83c8a61b57a381de28caf
    )
    FetchContent_MakeAvailable(libjsonc)

    if(NOT TARGET libjsonc::libjsonc AND NOT TARGET libjsonc)
        message(FATAL_ERROR "libjsonc fetch failed or target is unavailable.")
    endif()

    if(NOT JSONC_MAX_PARSE_DEPTH STREQUAL "")
        target_compile_definitions(reflection_jsonc INTERFACE "$<INSTALL_INTERFACE:JSONC_MAX_PARSE_DEPTH=${JSONC_MAX_PARSE_DEPTH}>")
    endif()

    target_link_libraries(reflection_jsonc INTERFACE $<BUILD_INTERFACE:libjsonc::libjsonc>)
endif()

if(REFLECTION_BUILD_TESTS)
    enable_testing()
    add_executable(reflection_tests test/main.cpp)

    target_include_directories(reflection_tests PRIVATE test)
    target_link_libraries(reflection_tests PRIVATE reflection::reflection)

    if(REFLECTION_ENABLE_JSONC)
        target_sources(reflection_tests PRIVATE test/test_jsonc.cpp)
        target_compile_definitions(reflection_tests PRIVATE REFLECTION_TEST_JSONC)
        target_link_libraries(reflection_tests PRIVATE reflection::jsonc)
    endif()

    if(REFLECTION_ENABLE_JSON)
        target_sources(reflection_tests PRIVATE test/test_json.cpp)
        target_compile_definitions(reflection_tests PRIVATE REFLECTION_TEST_JSON)
        target_link_libraries(reflection_tests PRIVATE reflection::json)
    endif()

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

if(REFLECTION_ENABLE_JSONC)
    install(TARGETS reflection_jsonc EXPORT reflectionTargets)
    install(DIRECTORY "${libjsonc_SOURCE_DIR}/include/sculk/jsonc"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/reflection-deps/sculk"
    )

    if(JSONC_USE_TSL_ORDERED_MAP)
        target_compile_definitions(reflection_jsonc INTERFACE $<INSTALL_INTERFACE:JSONC_USE_TSL_ORDERED_MAP>)
        install(DIRECTORY "${tsl_ordered_map_SOURCE_DIR}/include/tsl"
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/reflection-deps"
        )
    endif()

    install(FILES "${libjsonc_SOURCE_DIR}/LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/reflection/licenses" RENAME libjsonc.txt)

    if(JSONC_USE_TSL_ORDERED_MAP)
        install(FILES "${tsl_ordered_map_SOURCE_DIR}/LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/reflection/licenses" RENAME tsl-ordered-map.txt)
    endif()
endif()

if(REFLECTION_ENABLE_JSON)
    install(TARGETS reflection_json EXPORT reflectionTargets)
    install(DIRECTORY "${glaze_SOURCE_DIR}/include/glaze"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/reflection-deps"
    )
    install(FILES "${glaze_SOURCE_DIR}/LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/reflection/licenses" RENAME glaze.txt)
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
