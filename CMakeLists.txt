cmake_minimum_required(VERSION 3.20)
project(Resonance LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(Resonance WIN32
    src/main.cpp
    src/Renderer.cpp
    src/Audio.cpp
    src/Config.cpp
    src/Resonance.rc
)
target_compile_definitions(Resonance PRIVATE 
    UNICODE
    _UNICODE
)

if(MSVC)
    target_link_options(Resonance PRIVATE "/ENTRY:wWinMainCRTStartup")
endif()

target_include_directories(Resonance PRIVATE src)

target_link_libraries(Resonance PRIVATE 
    user32
    shell32
    d2d1
    d3d11
    dxgi
    dcomp
    dwrite
    dwmapi
    ole32
    uuid
)