cmake_minimum_required(VERSION 3.16)
project(Silt. CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Generates compile_commands.json so clangd understands your headers/libraries
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(X11 REQUIRED COMPONENTS Xi)
find_package(Freetype REQUIRED)

add_executable(app
    src/main.cpp
    src/Platform/window.cpp
    src/Graphics/renderer.cpp
    src/Graphics/framebuffer.cpp
    src/Graphics/shapes.cpp
    src/Core/SceneManager.cpp
    src/Input/Input.cpp
    src/UI/UIElement.cpp
    src/UI/UIManager.cpp
)

target_link_libraries(app PRIVATE
    X11::X11
    X11::Xext
    X11::Xi
    Freetype::Freetype
)
