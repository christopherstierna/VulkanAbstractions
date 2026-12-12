#pragma once

#include <cstdint>
#include <optional>
#include <expected>
#include <string>

#include <vulkan/vulkan_raii.hpp>

namespace vka {

std::uint32_t GetPhysicalDeviceScore(vk::PhysicalDevice physicalDevice) noexcept;
const vk::PhysicalDeviceFeatures2& GetRequiredDeviceFeatures() noexcept;

struct ApplicationInfo {
  std::string applicationName;
  std::uint32_t applicationVersion;
  std::string engineName;
  std::uint32_t engineVersion;
};

struct Context {
  vk::raii::Context context;
  vk::raii::Instance instance{ nullptr };
  vk::raii::PhysicalDevice physicalDevice{ nullptr };
  std::uint32_t queueFamilyIndex{ 0 };
  vk::raii::Device device{ nullptr };
  vk::raii::Queue queue{ nullptr };

  operator bool() noexcept;
};

std::expected<Context, std::string> CreateContext(const ApplicationInfo& appInfo) noexcept;
std::optional<std::string> RecreateContextDeviceAndQueue(Context& context) noexcept;

}