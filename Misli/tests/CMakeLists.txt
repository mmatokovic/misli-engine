include(FetchContent)

# Pinned by hash so a changed upstream archive cannot sneak into the build.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
    URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    FIND_PACKAGE_ARGS NAMES GTest)
FetchContent_MakeAvailable(googletest)

add_executable(MisliTests
    ApplicationTests.cpp
    CommandLineTests.cpp
    DimensionsTests.cpp
    EngineModeTests.cpp
    ExceptionTests.cpp
    FixedTimestepTests.cpp
    InputStateTests.cpp
    LoggerTests.cpp
    MathTypesTests.cpp
    RendererTests.cpp
    StringConvertTests.cpp
    TestHelpers.h
    TimeFormatTests.cpp
    Utf8PathTests.cpp)

# Tests may reach into the engine's private headers (Platform/Win32/...).
target_include_directories(MisliTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)
target_link_libraries(MisliTests PRIVATE Misli::Misli Misli::ProjectOptions GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(MisliTests DISCOVERY_MODE PRE_TEST)
