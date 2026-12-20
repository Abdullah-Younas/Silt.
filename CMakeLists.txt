cmake_minimum_required(VERSION 3.16)
project(Silt. CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Generates compile_commands.json so clangd understands your headers/libraries
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(X11 REQUIRED)
find_package(Freetype REQUIRED)

add_executable(app src/main.cpp src/Platform/window.cpp src/Graphics/renderer.cpp src/Graphics/framebuffer.cpp src/Graphics/shapes.cpp)
target_include_directories(app PRIVATE ${X11_INCLUDE_DIR})
target_link_libraries(app PRIVATE
    ${X11_LIBRARIES}
    Freetype::Freetype
)
