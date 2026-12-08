#pragma once

#include <vector>
#include <string>

#include <vulkan/vulkan_raii.hpp>

namespace vka {

unsigned int GetPhysicalDeviceScore(const vk::PhysicalDevice& physicalDevice);
const vk::PhysicalDeviceFeatures2& GetRequiredDeviceFeatures() noexcept;

struct ApplicationInfo {
  std::string applicationName;
  std::uint32_t applicationVersion;
  std::string engineName;
  std::uint32_t engineVersion;
};

class Context {
public:

  explicit Context(const ApplicationInfo& appInfo);
  ~Context() noexcept;

  Context(const Context&) = delete;
  Context& operator=(const Context&) = delete;

  Context(Context&&) noexcept = delete;
  Context& operator=(Context&&) noexcept = delete;

  vk::raii::Context context;
  vk::raii::Instance instance{ nullptr };
  vk::raii::PhysicalDevice physicalDevice{ nullptr };
  vk::raii::Device device{ nullptr };
  vk::raii::Queue queue{ nullptr };
  std::uint32_t queueFamilyIndex{ 0 };

private:

#ifndef VKA_ONLY_COMPUTE
  std::vector<std::string> GetRequiredSdlExtensions() const;
#endif

  std::vector<std::string> GetRequiredExtensions() const;

  void CreateInstance(const ApplicationInfo& appInfo);
  void SelectPhysicalDevice();
  void CreateDeviceAndQueue();

};

}