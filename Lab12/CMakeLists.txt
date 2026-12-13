cmake_minimum_required(VERSION 3.20)
project(Lab12)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(VCPKG_ROOT "C:/Users/Lyzhn/vcpkg" CACHE PATH "Path to vcpkg")
set(VCPKG_TRIPLET "x64-mingw-dynamic" CACHE STRING "vcpkg target triplet")
list(PREPEND CMAKE_PREFIX_PATH "${VCPKG_ROOT}/installed/${VCPKG_TRIPLET}")

find_package(SFML 3 CONFIG REQUIRED COMPONENTS Window System)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)

add_executable(Lab12 main.cpp)
target_link_libraries(Lab12 PRIVATE SFML::Window SFML::System OpenGL::GL GLEW::GLEW)

if(WIN32)
    add_custom_command(TARGET Lab12 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:Lab12>
                $<TARGET_FILE_DIR:Lab12>
        COMMAND_EXPAND_LISTS
    )
endif()

# Copy shaders on every build, including changes made without recompiling C++.
add_custom_target(Lab12Shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
            "${CMAKE_CURRENT_BINARY_DIR}/shaders"
)
add_dependencies(Lab12 Lab12Shaders)

add_custom_target(Lab12Textures
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/textures"
        "${CMAKE_CURRENT_BINARY_DIR}/textures"
)

add_dependencies(Lab12 Lab12Textures)

