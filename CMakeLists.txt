cmake_minimum_required(VERSION 3.16)
project(SceneSim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source files
file(GLOB_RECURSE SOURCES src/*.cpp external/stb/stb_image_impl.cpp external/imgui/*.cpp)

add_executable(scene_sim ${SOURCES})

# Include paths
target_include_directories(scene_sim PRIVATE
    src
    external/stb
    external/imgui
    /usr/include/glm
)

# Find packages
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)

target_link_libraries(scene_sim
    OpenGL::GL
    glfw
    GLEW::GLEW
    dl
    pthread
)

# Copy shaders and assets to build dir
add_custom_command(TARGET scene_sim POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:scene_sim>/shaders
    COMMENT "Copying shaders..."
)
