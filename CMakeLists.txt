cmake_minimum_required(VERSION 3.14)
project(Spinning3D LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include FetchContent to automatically download cross-platform dependencies
include(FetchContent)

# 1. Download and build GLFW for the current OS
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.3.8
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# 2. Download GLM (Header only math library)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 0.9.9.8
)
set(GLM_TEST_ENABLE OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glm)

# 3. Find system OpenGL
find_package(OpenGL REQUIRED)

# 4. Create the executable (including our local GLAD file)
add_executable(${PROJECT_NAME} main.cpp glad/glad.c)

# 5. Bring in our local include folder (for GLAD and Shader class)
target_include_directories(${PROJECT_NAME} PRIVATE include)

# 6. Link dependencies
target_link_libraries(${PROJECT_NAME} PRIVATE 
    glfw 
    glm::glm 
    OpenGL::GL
)
