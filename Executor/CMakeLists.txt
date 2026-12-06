cmake_minimum_required(VERSION 3.20)
project(RBXBench LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(rbx_injector WIN32
    src/injector.cpp
)
target_compile_definitions(rbx_injector PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(rbx_injector PRIVATE user32 kernel32 advapi32)
if (MSVC)
    target_compile_options(rbx_injector PRIVATE /W4 /permissive- /EHsc)
    target_link_options(rbx_injector PRIVATE /SUBSYSTEM:CONSOLE)
else()
    target_compile_options(rbx_injector PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(rbx_executor SHARED
    src/dllmain.cpp
    src/overlay.cpp
    src/esp.cpp
    src/script_engine.cpp
)
target_include_directories(rbx_executor PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(rbx_executor PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(rbx_executor PRIVATE user32 kernel32 d3d11 dxgi d3dcompiler d2d1 dwrite psapi dwmapi)
if (MSVC)
    target_compile_options(rbx_executor PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(rbx_executor PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(rbx_injector PROPERTIES OUTPUT_NAME "RBXExecutor")
set_target_properties(rbx_executor PROPERTIES OUTPUT_NAME "rbx_executor")
