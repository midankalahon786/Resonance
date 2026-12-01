cmake_minimum_required(VERSION 3.20)
project(SimpleVisualizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(SimpleVisualizer WIN32
    src/main.cpp
    src/Renderer.cpp
    src/Audio.cpp
)
target_compile_definitions(SimpleVisualizer PRIVATE 
    UNICODE
    _UNICODE
)

if(MSVC)
    target_link_options(SimpleVisualizer PRIVATE "/ENTRY:wWinMainCRTStartup")
endif()

target_include_directories(SimpleVisualizer PRIVATE src)

target_link_libraries(SimpleVisualizer PRIVATE 
    user32
    shell32
    d2d1
    dwmapi
    ole32
    uuid
)