cmake_minimum_required(VERSION 3.20)
project(Lab11)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(VCPKG_ROOT "C:/Users/Lyzhn/vcpkg" CACHE PATH "Path to vcpkg")
set(VCPKG_TRIPLET "x64-mingw-dynamic" CACHE STRING "vcpkg target triplet")
list(PREPEND CMAKE_PREFIX_PATH
        "${VCPKG_ROOT}/installed/${VCPKG_TRIPLET}")

find_package(SFML 3 CONFIG REQUIRED COMPONENTS Window System)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)

add_executable(Lab11 main.cpp)

target_link_libraries(Lab11 PRIVATE
        SFML::Window
        SFML::System
        OpenGL::GL
        GLEW::GLEW
)

file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/shaders
        DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

if(WIN32)
    add_custom_command(TARGET Lab11 POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:Lab11>
            $<TARGET_FILE_DIR:Lab11>
            COMMAND_EXPAND_LISTS
    )
endif()