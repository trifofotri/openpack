cmake_minimum_required(VERSION 3.16)
project(openpack C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SDL2 REQUIRED)
if(WIN32)
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

if(LINUX)
    find_package(Libinput REQUIRED)

    find_package(PkgConfig REQUIRED) 
    pkg_check_modules(GTK REQUIRED IMPORTED_TARGET gtk+-3.0) # needed for native file dialog
    pkg_check_modules(XKBCommon REQUIRED IMPORTED_TARGET xkbcommon)
    pkg_check_modules(XKBRegistry REQUIRED IMPORTED_TARGET xkbregistry)
endif()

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

add_library(nfd STATIC vendor/nfd/src/nfd_common.c)
if(LINUX)
    target_sources(nfd PRIVATE vendor/nfd/src/nfd_gtk.c)
    target_include_directories(nfd PRIVATE ${GTK_INCLUDE_DIR})
    target_link_libraries(nfd PkgConfig::GTK)
elseif(WIN32)
    target_sources(nfd PRIVATE vendor/nfd/src/nfd_win.cpp)
endif()

add_library(cJSON STATIC vendor/cJSON/cJSON.c)

add_executable(openpack
    src/openpack.cc
    src/interface/sdl.cc
    src/interface/imgui.cc
    src/script/script_manager.cc
    src/input/common.cc
    src/script/api.cc
    src/config/config.cc
    src/script/script.cc
    src/roblox/roblox.cc
    src/misc/clipboard.cc
)

if(LINUX)
    target_sources(openpack PRIVATE src/input/linux.cc src/roblox/linux.cc)
    target_link_libraries(openpack PRIVATE Libinput::Libinput udev PkgConfig::XKBCommon PkgConfig::XKBRegistry)
elseif(WIN32)
    target_compile_definitions(openpack PRIVATE NOMINMAX)
    target_sources(openpack PRIVATE src/input/windows.cc src/roblox/windows.cc res/app.rc)
    target_link_libraries(openpack PRIVATE SDL2::SDL2main)
endif()

include_directories(openpack include/ vendor/spdlog/include vendor/imgui vendor/lua-5.5.1/src vendor/nfd/src/include vendor/cJSON vendor/procctrl)
target_link_libraries(openpack PRIVATE
    spdlog::spdlog SDL2::SDL2 imgui lua::lib nfd cJSON
)