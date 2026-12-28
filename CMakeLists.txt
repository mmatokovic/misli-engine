cmake_minimum_required(VERSION 3.28)

project(MisliEngine
    VERSION 0.2.0
    DESCRIPTION "A cozy little C++23 game engine for Windows"
    LANGUAGES CXX RC)

if(NOT WIN32)
    message(FATAL_ERROR "Misli currently supports Windows only (Win32 + Direct3D 12).")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Games and tests land next to each other so content and DLLs are easy to find.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin)

option(MISLI_BUILD_TESTS "Build the Misli unit and integration tests" ${PROJECT_IS_TOP_LEVEL})
option(MISLI_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# Compiler settings shared by every Misli target (not applied to third-party code).
add_library(misli_project_options INTERFACE)
add_library(Misli::ProjectOptions ALIAS misli_project_options)
target_compile_options(misli_project_options INTERFACE
    $<$<COMPILE_LANG_AND_ID:CXX,MSVC>:
        /W4 /permissive- /utf-8 /Zc:__cplusplus /Zc:preprocessor
        /external:anglebrackets /external:W0
        /GS /guard:cf
        $<$<BOOL:${MISLI_WARNINGS_AS_ERRORS}>:/WX>>
    $<$<COMPILE_LANG_AND_ID:CXX,Clang,GNU>:
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion
        $<$<BOOL:${MISLI_WARNINGS_AS_ERRORS}>:-Werror>>)

# Opt in to Windows exploit mitigations on the final executable or DLL as well.
target_link_options(misli_project_options INTERFACE
    $<$<LINK_LANG_AND_ID:CXX,MSVC>:/GUARD:CF>
    $<$<LINK_LANG_AND_ID:CXX,MSVC>:/DYNAMICBASE>
    $<$<LINK_LANG_AND_ID:CXX,MSVC>:/NXCOMPAT>)

list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
include(MisliGame)

if(MISLI_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(Misli)
add_subdirectory(Games)
