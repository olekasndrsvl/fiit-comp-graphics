cmake_minimum_required(VERSION 3.20)
project(Lab10)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# CLion is using MinGW without the vcpkg toolchain file. Point CMake to the
# packages installed for that compiler so find_package() works out of the box.
set(VCPKG_ROOT "C:/Users/Lyzhn/vcpkg" CACHE PATH "Path to vcpkg")
set(VCPKG_TRIPLET "x64-mingw-dynamic" CACHE STRING "vcpkg target triplet")
list(PREPEND CMAKE_PREFIX_PATH
        "${VCPKG_ROOT}/installed/${VCPKG_TRIPLET}")

find_package(SFML 3 CONFIG REQUIRED COMPONENTS Window System)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)

add_executable(Lab10 main.cpp)

target_link_libraries(Lab10 PRIVATE
        SFML::Window
        SFML::System
        OpenGL::GL
        GLEW::GLEW
)

# Put imported DLLs next to the executable, including SFML and GLEW.
add_custom_command(TARGET Lab10 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:Lab10>
                $<TARGET_FILE_DIR:Lab10>
        COMMAND_EXPAND_LISTS
)
