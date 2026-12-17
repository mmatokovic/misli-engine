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

# Compile the renderer's HLSL during the build and place the bytecode beside executables.
file(GLOB _windows_sdk_dxc_hints LIST_DIRECTORIES true
    "C:/Program Files (x86)/Windows Kits/10/bin/*/x64"
    "$ENV{WindowsSdkDir}/bin/*/x64")
list(SORT _windows_sdk_dxc_hints COMPARE NATURAL ORDER DESCENDING)
find_program(DXC_EXECUTABLE NAMES dxc HINTS ${_windows_sdk_dxc_hints} REQUIRED)

set(MISLI_SHADER_OUTPUT_DIR "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Shaders")
set(_triangle_vs "${MISLI_SHADER_OUTPUT_DIR}/TriangleVS.cso")
set(_triangle_ps "${MISLI_SHADER_OUTPUT_DIR}/TrianglePS.cso")
add_custom_command(
    OUTPUT "${_triangle_vs}" "${_triangle_ps}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${MISLI_SHADER_OUTPUT_DIR}"
    COMMAND "${DXC_EXECUTABLE}" -T vs_6_0 -E VSMain
            -Fo "${_triangle_vs}" "${CMAKE_CURRENT_SOURCE_DIR}/src/Graphics/Shaders/Triangle.hlsl"
    COMMAND "${DXC_EXECUTABLE}" -T ps_6_0 -E PSMain
            -Fo "${_triangle_ps}" "${CMAKE_CURRENT_SOURCE_DIR}/src/Graphics/Shaders/Triangle.hlsl"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/Graphics/Shaders/Triangle.hlsl"
    COMMENT "Compiling triangle shaders with DXC"
    VERBATIM)
add_custom_target(MisliShaders DEPENDS "${_triangle_vs}" "${_triangle_ps}")
add_dependencies(Misli MisliShaders)

set(MISLI_ENGINE_CONTENT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Content" CACHE INTERNAL "Engine content folder")

# The engine owns its tests: they may include private headers from src/.
if(MISLI_BUILD_TESTS)
    add_subdirectory(tests)
endif()
