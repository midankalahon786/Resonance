cmake_minimum_required(VERSION 3.20)
project(Resonance LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
    src/main.cpp
    src/core/Audio.cpp
    src/core/Config.cpp
    src/graphics/GraphicsDevice.cpp
    src/graphics/TopBar.cpp
    src/graphics/Renderer.cpp
    src/visualizers/SpectrumVisualizer.cpp
    src/visualizers/OscilloscopeVisualizer.cpp
    src/visualizers/RadialVisualizer.cpp
    src/visualizers/NcsSphereVisualizer.cpp
    src/ui/AppWindow.cpp
    src/ui/TrayAndMenu.cpp
    src/Resonance.rc
)

add_executable(Resonance WIN32 ${SOURCES})

target_include_directories(Resonance PRIVATE src)

target_link_libraries(Resonance PRIVATE
    d2d1
    d3d11
    dxgi
    dcomp
    dwrite
    dwmapi
    ole32
    uuid
)

target_compile_definitions(Resonance PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
    UNICODE
    _UNICODE
)