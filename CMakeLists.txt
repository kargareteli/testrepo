cmake_minimum_required(VERSION 3.10)
project(VulkanTwoCubes)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(Vulkan REQUIRED)
find_package(SDL2 REQUIRED)
find_package(glm REQUIRED)

# Add executable
add_executable(vulkan_app main.cpp)

# Include directories
target_include_directories(vulkan_app PRIVATE 
    ${Vulkan_INCLUDE_DIRS}
    ${SDL2_INCLUDE_DIRS}
    /usr/include/stb
)

# Link libraries
target_link_libraries(vulkan_app PRIVATE 
    Vulkan::Vulkan
    SDL2::SDL2
    glm::glm
)
