cmake_minimum_required(VERSION 3.25.0)

option(VKA_ONLY_COMPUTE "Build VulkanAbstractions with only compute capabilities" OFF)
option(VKA_BUILD_EXAMPLES "Build VulkanAbstractions examples" OFF)

project(VulkanAbstractions)

add_library(
    VulkanAbstractions
    STATIC
    Source/Context.cpp
    Source/Pipeline.cpp
    Source/VmaImplementation.cpp
    Source/MemoryAllocator.cpp
    Source/Buffer.cpp
    Source/Image.cpp
)

set_target_properties(
    VulkanAbstractions
    PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

target_compile_features(
    VulkanAbstractions
    PUBLIC
    cxx_std_23
)

target_include_directories(
    VulkanAbstractions
    PRIVATE
    Source
    Include
    Include/VulkanAbstractions
    INTERFACE
    Include
)

target_compile_definitions(
    VulkanAbstractions
    PUBLIC
    VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
    VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS
    VULKAN_HPP_NO_SETTERS
)

find_package(Vulkan REQUIRED)
find_package(VulkanMemoryAllocator CONFIG REQUIRED)

target_link_libraries(
    VulkanAbstractions
    PUBLIC
    Vulkan::Vulkan
    GPUOpen::VulkanMemoryAllocator
)

if(VKA_ONLY_COMPUTE)
    target_compile_definitions(
        VulkanAbstractions
        PRIVATE
        VKA_ONLY_COMPUTE
    )
else()
    find_package(SDL3 CONFIG REQUIRED)
    target_link_libraries(
        VulkanAbstractions
        PUBLIC
        SDL3::SDL3
    )
endif()

if(VKA_BUILD_EXAMPLES)
    if(VKA_ONLY_COMPUTE)
        message(FATAL_ERROR "VKA_BUILD_EXAMPLES=ON requires VKA_ONLY_COMPUTE=OFF")
    endif()
    add_subdirectory(Examples/GpuInfo)
    add_subdirectory(Examples/PiEstimation)
    add_subdirectory(Examples/Triangle)
endif()