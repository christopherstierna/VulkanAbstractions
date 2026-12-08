#include <stdexcept>
#include <format>

#ifndef VKA_ONLY_COMPUTE
#include <SDL3/SDL_vulkan.h>
#endif

#include "Context.hpp"
#include "Config.hpp"

#if !(defined(VK_VERSION_1_4) || defined(VK_API_VERSION_1_4))
    #error "Vulkan 1.4 headers are not available. Please update your Vulkan SDK or vulkan-headers."
#endif

namespace vka {

Context::Context(const ApplicationInfo& appInfo) {
  CreateInstance(appInfo);
  SelectPhysicalDevice();
  CreateDeviceAndQueue();
}

Context::~Context() noexcept {
  device.waitIdle();
}

#ifndef VKA_ONLY_COMPUTE
std::vector<std::string> Context::GetRequiredSdlExtensions() const {
  std::uint32_t sdlExtensionCount = 0;
  const char* const* sdlExtensions = SDL_Vulkan_GetInstanceExtensions(&sdlExtensionCount);

  if (!sdlExtensions || sdlExtensionCount == 0) {
    throw std::runtime_error{
      std::format("Failed to get required SDL Vulkan instance extensions with error {}", SDL_GetError())
    };
  }

  std::vector<std::string> requiredExtensions;
  requiredExtensions.reserve(sdlExtensionCount);

  for (std::uint32_t i = 0; i < sdlExtensionCount; ++i) {
    requiredExtensions.emplace_back(sdlExtensions[i]);
  }

  return requiredExtensions;
}
#endif

std::vector<std::string> Context::GetRequiredExtensions() const {
  std::vector<std::string> requiredExtensions;

#ifndef VKA_ONLY_COMPUTE
  for (const std::string_view extension : GetRequiredSdlExtensions()) {
    requiredExtensions.emplace_back(extension);
  }
#endif

  for (const auto& extension : GetRequiredInstanceExtensions()) {
    requiredExtensions.emplace_back(extension);
  }

  return requiredExtensions;
}

void Context::CreateInstance(const ApplicationInfo& appInfo) {
  const std::vector<std::string> requiredExtensions = GetRequiredExtensions();

  std::vector<const char*> rawExtensions;
  for (const std::string_view extension : requiredExtensions) {
    rawExtensions.emplace_back(extension.data());
  }

  const std::span ValidationLayers = GetRequiredValidationLayers();

  const vk::ApplicationInfo applicationInfo{
    .pApplicationName = appInfo.applicationName.c_str(),
    .applicationVersion = appInfo.applicationVersion,
    .pEngineName = appInfo.engineName.c_str(),
    .engineVersion = appInfo.engineVersion,
    .apiVersion = VulkanVersion,
  };

  const vk::InstanceCreateInfo instanceInfo{
    .pApplicationInfo = &applicationInfo,
    .enabledLayerCount = ValidationLayersEnabled ? static_cast<std::uint32_t>(ValidationLayers.size()) : 0,
    .ppEnabledLayerNames = ValidationLayers.data(),
    .enabledExtensionCount = static_cast<std::uint32_t>(rawExtensions.size()),
    .ppEnabledExtensionNames = rawExtensions.data(),
  };

  instance = vk::raii::Instance{ context, instanceInfo };
}

void Context::SelectPhysicalDevice() {
  std::vector<unsigned int> scores;
  std::vector candidates = instance.enumeratePhysicalDevices();

  for (const vk::PhysicalDevice candidate : candidates) {
    scores.emplace_back(GetPhysicalDeviceScore(candidate));
  }

  std::size_t highestScoreIndex = 0;
  unsigned int highestScore = scores[0];
  for (std::size_t i = 1; i < scores.size(); ++i) {
    if (scores[i] > highestScore) {
      highestScoreIndex = i;
      highestScore = scores[i];
    }
  }

  if (highestScore == 0) {
    throw std::runtime_error{ "Failed to find suitable physical device" };
  }

  physicalDevice = std::move(candidates[highestScoreIndex]);
}

void Context::CreateDeviceAndQueue() {
  const std::vector queueFamiliesProperties = physicalDevice.getQueueFamilyProperties();
  std::optional<std::uint32_t> validQueueFamily;

  for (std::size_t i = 0; i < queueFamiliesProperties.size(); ++i) {
    const vk::QueueFamilyProperties properties = queueFamiliesProperties[i];
    const vk::QueueFlags flags = properties.queueFlags;

#ifndef VKA_ONLY_COMPUTE
    constexpr vk::QueueFlagBits requiredQueueFlags =vk::QueueFlagBits::eGraphics;
#else
    constexpr vk::QueueFlagBits requiredQueueFlags =vk::QueueFlagBits::eCompute;
#endif

    if ((flags & requiredQueueFlags) == requiredQueueFlags) {
      validQueueFamily = i;
      break;
    }
  }

  if (!validQueueFamily) {
    throw std::runtime_error{ "Failed to find capable queue family" };
  }

  queueFamilyIndex = validQueueFamily.value();

  constexpr float queuePriority{ 1.0F };
  const vk::DeviceQueueCreateInfo deviceQueueInfo{
    .queueFamilyIndex = queueFamilyIndex,
    .queueCount = 1,
    .pQueuePriorities = &queuePriority
  };

  const std::span DeviceExtensions = GetRequiredDeviceExtensions();

  const vk::DeviceCreateInfo logicalDeviceInfo{
    .pNext = &GetRequiredDeviceFeatures(),
    .queueCreateInfoCount = 1,
    .pQueueCreateInfos = &deviceQueueInfo,
    .enabledExtensionCount = static_cast<std::uint32_t>(DeviceExtensions.size()),
    .ppEnabledExtensionNames = DeviceExtensions.data()
  };

  device = vk::raii::Device{ physicalDevice, logicalDeviceInfo };
  queue = vk::raii::Queue{ device, queueFamilyIndex, 0 };
}

}
