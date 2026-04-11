cmake_minimum_required(VERSION 3.10)
project(VulkanCubes)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)
find_package(PNG REQUIRED)

add_executable(vulkan_cubes main.cpp)

target_include_directories(vulkan_cubes PRIVATE
    ${Vulkan_INCLUDE_DIRS}
    ${PNG_INCLUDE_DIRS}
)

target_link_libraries(vulkan_cubes PRIVATE
    Vulkan::Vulkan
    glfw
    glm::glm
    PNG::PNG
)
