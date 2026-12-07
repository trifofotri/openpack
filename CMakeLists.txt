cmake_minimum_required(VERSION 3.16)
project(openpack C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SDL2 REQUIRED)
find_package(Libinput)

add_subdirectory(vendor/spdlog)

add_library(imgui
    vendor/imgui/imgui.cpp
    vendor/imgui/imgui_draw.cpp
    vendor/imgui/imgui_widgets.cpp
    vendor/imgui/imgui_tables.cpp
    vendor/imgui/backends/imgui_impl_sdl2.cpp
    vendor/imgui/backends/imgui_impl_sdlrenderer2.cpp
)

target_link_libraries(imgui PUBLIC SDL2::SDL2)

add_subdirectory(vendor/lua-5.5.1)

add_executable(openpack
    src/openpack.cc
    src/interface/sdl.cc
    src/interface/imgui.cc
    src/script/script_manager.cc
    src/input/common.cc
    src/input/linux.cc
    src/script/api.cc
    src/config/config.cc
    src/script/script.cc
)

include_directories(openpack include/ vendor/spdlog/include vendor/imgui vendor/lua-5.5.1/src)
target_link_libraries(openpack
    spdlog::spdlog SDL2::SDL2main SDL2::SDL2 imgui lua::lib Libinput::Libinput udev
)