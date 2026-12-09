cmake_minimum_required(VERSION 3.25.0)

project(VulkanAbstractionsGpuInfo)

add_executable(
    VulkanAbstractionsGpuInfo
    Main.cpp
    VkaConfig.cpp
    VkaPhysicalDevice.cpp
)

set_target_properties(
    VulkanAbstractionsGpuInfo
    PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

target_compile_definitions(
    VulkanAbstractionsGpuInfo
    PRIVATE
    VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
)

target_link_libraries(
    VulkanAbstractionsGpuInfo
    PRIVATE
    VulkanAbstractions
)