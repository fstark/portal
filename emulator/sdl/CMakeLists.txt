# The Portal front end: portal/emulator's emulator, its 32 DL1416T cells
# drawn and its keyboard typed, with SDL3 and Dear ImGui.
# The boot ROM (PORTAL_ROM, from ../../roms) and the built-in disks (the
# PC-1211's, from disks/, and images of ../../disks: make_assets.py) are
# embedded; disk
# images given on the command line go in drives 0-3. Native, or the
# browser through Emscripten (the `web` preset).
cmake_minimum_required(VERSION 3.28)
project(portal LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# The repository's root; the ROM is its roms/'s.
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(PORTAL_ROM ${ROOT}/roms/portal.bin CACHE FILEPATH "The Portal's boot ROM")
find_package(Python3 REQUIRED COMPONENTS Interpreter)

include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.4.18
)
FetchContent_Declare(imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG v1.93.0-docking
)
FetchContent_MakeAvailable(SDL3 imgui)

add_library(portal_imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp
)
target_include_directories(portal_imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(portal_imgui PUBLIC SDL3::SDL3-static)

file(READ "${imgui_SOURCE_DIR}/misc/fonts/Cousine-Regular.ttf" font_hex HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," font_bytes "${font_hex}")
configure_file(font.cpp.in ${CMAKE_CURRENT_BINARY_DIR}/font.cpp @ONLY)

add_custom_command(
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/assets.cpp ${CMAKE_CURRENT_BINARY_DIR}/assets.hpp
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/make_assets.py
          ${PORTAL_ROM} ${CMAKE_CURRENT_BINARY_DIR}
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/make_assets.py ${PORTAL_ROM}
          ${CMAKE_CURRENT_SOURCE_DIR}/disks/pc1211.img
          ${ROOT}/disks/images/0010.img ${ROOT}/disks/images/0022.img
          ${CMAKE_CURRENT_SOURCE_DIR}/sheets/pc1211.txt ${CMAKE_CURRENT_SOURCE_DIR}/sheets/prologue.txt
  COMMENT "Embedding the Portal ROM and the built-in disks"
)

add_executable(portal main.cpp ${ROOT}/emulator/portal.cpp ${ROOT}/emulator/i8085/i8085.c
               ${CMAKE_CURRENT_BINARY_DIR}/assets.cpp ${CMAKE_CURRENT_BINARY_DIR}/font.cpp)
target_include_directories(portal PRIVATE ${ROOT}/emulator/i8085 ${ROOT}/emulator
                           ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(portal PRIVATE portal_imgui)
target_compile_options(portal PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wpedantic>)

if(EMSCRIPTEN)
  set_target_properties(portal PROPERTIES SUFFIX ".html")
  target_link_options(portal PRIVATE -sALLOW_MEMORY_GROWTH
    "SHELL:--shell-file ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html")
  set_property(TARGET portal APPEND PROPERTY LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html)
endif()
