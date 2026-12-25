# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.25)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

project(
    Saturalia
    VERSION 1.0.0
    DESCRIPTION "The Twelve Gifts of Saturalia — Part 12 Grand Finale (SE/AE/VR)"
    LANGUAGES CXX RC
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

find_package(CommonLibSSE CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

set(SAT_WARNINGS /utf-8 /EHsc /Zc:preprocessor /permissive- /W4)

add_library(
    SaturaliaCore STATIC
    src/core/Config.cpp
    src/core/FestivalEngine.cpp
    src/core/EspValidator.cpp
)
target_include_directories(
    SaturaliaCore
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
target_compile_definitions(
    SaturaliaCore
    PUBLIC
        NOMINMAX
        WIN32_LEAN_AND_MEAN
)
target_compile_options(SaturaliaCore PUBLIC ${SAT_WARNINGS})

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/version.rc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/version.rc"
    @ONLY
)

add_commonlibsse_plugin(
    Saturalia
    AUTHOR "Saturalia Contributors"
    VERSION ${PROJECT_VERSION}
    SOURCES
        src/plugin/main.cpp
        src/plugin/FestivalRuntime.cpp
        "${CMAKE_CURRENT_BINARY_DIR}/version.rc"
)
target_precompile_headers(Saturalia PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/PCH.h")
target_include_directories(
    Saturalia
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
target_link_libraries(Saturalia PRIVATE SaturaliaCore spdlog::spdlog)
target_compile_options(Saturalia PRIVATE ${SAT_WARNINGS} /bigobj $<$<CONFIG:Release>:/Z7>)
target_link_options(
    Saturalia
    PRIVATE
        $<$<CONFIG:Release>:/DEBUG:FULL /OPT:REF /OPT:ICF /PDBALTPATH:%_PDB%>
)

if(BUILD_TESTING)
    find_package(Catch2 CONFIG REQUIRED)
    include(Catch)

    add_executable(
        SaturaliaTests
        tests/SaturaliaTests.cpp
    )
    target_include_directories(
        SaturaliaTests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )
    target_compile_definitions(
        SaturaliaTests
        PRIVATE
            SATR_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    )
    target_link_libraries(SaturaliaTests PRIVATE SaturaliaCore Catch2::Catch2WithMain)
    target_compile_options(SaturaliaTests PRIVATE ${SAT_WARNINGS})
    catch_discover_tests(SaturaliaTests)
endif()
