cmake_minimum_required(VERSION 3.20)
project(oss_cad_launcher LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(fpga_ui STATIC
    ui/controls.cpp
    ui/window.cpp
)
target_include_directories(fpga_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(fpga_ui PUBLIC UNICODE _UNICODE)
target_compile_options(fpga_ui PRIVATE -Wall -Wextra -Werror)
target_link_libraries(fpga_ui PUBLIC dwmapi gdi32 user32 comctl32 ole32 uuid)

add_executable(OSS-CAD-Launcher WIN32
    app/main.cpp
)
target_link_libraries(OSS-CAD-Launcher PRIVATE fpga_ui shell32)
target_compile_options(OSS-CAD-Launcher PRIVATE -Wall -Wextra -Werror)
target_link_options(OSS-CAD-Launcher PRIVATE -static -municode)

set_target_properties(OSS-CAD-Launcher PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/.."
)

