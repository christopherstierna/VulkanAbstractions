#pragma once

#include <cstdint>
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

  Context() = delete;
  ~Context() = default;

  Context(const Context&) = delete;
  Context& operator=(const Context&) = delete;

  Context(Context&&) noexcept = delete;
  Context& operator=(Context&&) noexcept = delete;

  explicit Context(const ApplicationInfo& appInfo);

  vk::raii::Context context;
  vk::raii::Instance instance{ nullptr };
  vk::raii::PhysicalDevice physicalDevice{ nullptr };
  std::uint32_t queueFamilyIndex{ 0 };
  vk::raii::Device device{ nullptr };
  vk::raii::Queue queue{ nullptr };

private:

  void CreateInstance(const ApplicationInfo& appInfo);
  void SelectPhysicalDevice();
  void SelectQueueFamilyIndex();
  void CreateDeviceAndQueue();

};


}