#pragma once

#include <cstdint>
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

class Context {
public:

  Context() = default;
  ~Context() noexcept = default;

  Context(const Context&) = delete;
  Context& operator=(const Context&) = delete;

  Context(Context&&) noexcept = default;
  Context& operator=(Context&& otherContext) noexcept;

  vk::raii::Context context;
  vk::raii::Instance instance{ nullptr };
  vk::raii::PhysicalDevice physicalDevice{ nullptr };
  std::uint32_t queueFamilyIndex{ 0 };
  vk::raii::Device device{ nullptr };
  vk::raii::Queue queue{ nullptr };

  static std::expected<Context, std::string> Create(const ApplicationInfo& appInfo) noexcept;
  std::expected<void, std::string> RecreateDeviceAndQueue() noexcept;
  bool IsValid() const noexcept;

private:

  std::expected<void, std::string> CreateInstance(const ApplicationInfo& appInfo) noexcept;
  std::expected<void, std::string> SelectPhysicalDevice() noexcept;
  std::expected<void, std::string> SelectQueueFamilyIndex() noexcept;
  std::expected<void, std::string> CreateDeviceAndQueue() noexcept;

};


}