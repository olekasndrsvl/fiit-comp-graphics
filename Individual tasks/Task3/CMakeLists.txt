cmake_minimum_required(VERSION 3.20)
project(Task3)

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

add_executable(Task3
    main.cpp
    game/Airship.cpp
    game/Delivery.cpp
    game/World.cpp
    render/ObjLoader.cpp
    render/GpuAssets.cpp
    render/ShaderProgram.cpp
    render/SceneRenderer.cpp
)

target_link_libraries(Task3 PRIVATE
        SFML::Window
        SFML::System
        OpenGL::GL
        GLEW::GLEW
)

# Put imported DLLs next to the executable, including SFML and GLEW.
add_custom_command(TARGET Task3 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:Task3>
                $<TARGET_FILE_DIR:Task3>
        COMMAND_EXPAND_LISTS
)

target_include_directories(Task3 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" third_party)
add_custom_target(Task3Assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:Task3>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:Task3>/assets"
)
add_dependencies(Task3 Task3Assets)
