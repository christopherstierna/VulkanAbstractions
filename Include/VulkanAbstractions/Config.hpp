#pragma once

#include <span>

#include <vulkan/vulkan.hpp>

namespace vka {

constexpr std::uint32_t VulkanVersion = vk::ApiVersion14;

extern const bool ValidationLayersEnabled;

std::span<const char* const> GetRequiredValidationLayers() noexcept;
std::span<const char* const> GetRequiredInstanceExtensions() noexcept;
std::span<const char* const> GetRequiredDeviceExtensions() noexcept;

}