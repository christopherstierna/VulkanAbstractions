cmake_minimum_required(VERSION 3.25.0)

project(VulkanAbstractionsPiEstimation)

add_executable(
    VulkanAbstractionsPiEstimation
    Source/Main.cpp
    Source/EstimatePi.cpp
    Source/VkaConfig.cpp
    Source/VkaPhysicalDevice.cpp
)

set_target_properties(
    VulkanAbstractionsPiEstimation
    PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

target_compile_definitions(
    VulkanAbstractionsPiEstimation
    PRIVATE
    VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
)

target_link_libraries(
    VulkanAbstractionsPiEstimation
    PRIVATE
    VulkanAbstractions
)

add_custom_command(
    TARGET VulkanAbstractionsPiEstimation POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/Resource"
    "${CMAKE_CURRENT_BINARY_DIR}/Resource"
)