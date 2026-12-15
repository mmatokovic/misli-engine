add_library(Misli STATIC
    src/Application.cpp
    src/Core/CommandLine.cpp
    src/Core/Exception.cpp
    src/Core/FixedTimestep.cpp
    src/Core/Logger.cpp
    src/Core/TimeFormat.cpp
    src/Core/Utf8Path.cpp
    src/Graphics/D3D12Renderer.cpp
    src/Input/InputState.cpp
    src/Platform/Win32/DebugOutputSink.cpp
    src/Platform/Win32/GameWindow.cpp
    src/Platform/Win32/HResult.cpp
    src/Platform/Win32/MessageLoop.cpp
    src/Platform/Win32/MTail.cpp
    src/Platform/Win32/SplashWindow.cpp
    src/Platform/Win32/StringConvert.cpp
    src/Platform/Win32/System.cpp
    src/Platform/Win32/Window.cpp)
add_library(Misli::Misli ALIAS Misli)

target_include_directories(Misli
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_compile_features(Misli PUBLIC cxx_std_23)

target_compile_definitions(Misli PUBLIC
    UNICODE _UNICODE
    WIN32_LEAN_AND_MEAN NOMINMAX
    _WIN32_WINNT=0x0A00 WINVER=0x0A00)

target_link_libraries(Misli
    PUBLIC user32 gdi32 shell32 ole32 dwmapi d3d12 dxgi dxguid
    PRIVATE Misli::ProjectOptions)

set(MISLI_ENGINE_CONTENT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Content" CACHE INTERNAL "Engine content folder")

# The engine owns its tests: they may include private headers from src/.
if(MISLI_BUILD_TESTS)
    add_subdirectory(tests)
endif()
