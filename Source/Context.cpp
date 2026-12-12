#include <vector>
#include <format>
#include <utility>

#ifndef VKA_ONLY_COMPUTE
#include <SDL3/SDL_vulkan.h>
#endif

#include "Context.hpp"
#include "Config.hpp"

#if !(defined(VK_VERSION_1_4) || defined(VK_API_VERSION_1_4))
    #error "Vulkan 1.4 headers are not available. Please update your Vulkan SDK or vulkan-headers."
#endif

namespace {

#ifndef VKA_ONLY_COMPUTE
std::expected<std::vector<std::string>, std::string> GetRequiredSdlExtensions() noexcept {
  std::uint32_t sdlExtensionCount = 0;
  const char* const* sdlExtensions = SDL_Vulkan_GetInstanceExtensions(&sdlExtensionCount);

  if (!sdlExtensions || sdlExtensionCount == 0) {
    return std::unexpected{
      std::format(
        "Failed to get required SDL3 instance extensions: {}",
        SDL_GetError())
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

std::expected<std::vector<std::string>, std::string> GetRequiredExtensions() noexcept {
  std::vector<std::string> requiredExtensions;

#ifndef VKA_ONLY_COMPUTE
  const auto requiredSdlExtensions = GetRequiredSdlExtensions();
  if (!requiredSdlExtensions) {
    return std::unexpected{ requiredSdlExtensions.error() };
  }

  for (const std::string_view extension : *requiredSdlExtensions) {
    requiredExtensions.emplace_back(extension);
  }
#endif

  for (const auto& extension : vka::GetRequiredInstanceExtensions()) {
    requiredExtensions.emplace_back(extension);
  }

  return requiredExtensions;
}

std::expected<vk::raii::Instance, std::string> CreateInstance(const vka::ApplicationInfo& appInfo, const vk::raii::Context& context) noexcept {
  const auto requiredExtensions = GetRequiredExtensions();
  if (!requiredExtensions) {
    return std::unexpected{ requiredExtensions.error() };
  }

  std::vector<const char*> rawExtensions;
  for (const std::string_view extension : *requiredExtensions) {
    rawExtensions.emplace_back(extension.data());
  }

  const std::span validationLayers = vka::GetRequiredValidationLayers();

  const vk::ApplicationInfo applicationInfo{
    .pApplicationName = appInfo.applicationName.c_str(),
    .applicationVersion = appInfo.applicationVersion,
    .pEngineName = appInfo.engineName.c_str(),
    .engineVersion = appInfo.engineVersion,
    .apiVersion = vka::VulkanVersion,
  };

  const vk::InstanceCreateInfo instanceInfo{
    .pApplicationInfo = &applicationInfo,
    .enabledLayerCount = vka::ValidationLayersEnabled ? static_cast<std::uint32_t>(validationLayers.size()) : 0,
    .ppEnabledLayerNames = validationLayers.data(),
    .enabledExtensionCount = static_cast<std::uint32_t>(rawExtensions.size()),
    .ppEnabledExtensionNames = rawExtensions.data(),
  };

  const auto instanceResult = vk::createInstance(instanceInfo);
  if (!instanceResult.has_value()) {
    return std::unexpected{ std::format("Failed to create instance: {}", vk::to_string(instanceResult.result)) };
  }

  return vk::raii::Instance{ context, instanceResult.value };
}

std::expected<vk::raii::PhysicalDevice, std::string> SelectPhysicalDevice(vk::raii::Instance& instance) noexcept {
  if (instance == nullptr) {
    return std::unexpected{ "Failed to select physical device because instance is null" };
  }

  std::vector<std::uint32_t> scores;
  const auto candidates = instance.enumeratePhysicalDevices();

  if (!candidates.has_value()) {
    return std::unexpected{ "Failed to enumerate physical devices" };
  }

  for (const vk::PhysicalDevice candidate : *candidates) {
    scores.emplace_back(vka::GetPhysicalDeviceScore(candidate));
  }

  if (scores.size() == 0) {
    return std::unexpected{ "Failed to find suitable physical device" };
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
    return std::unexpected{ "Failed to find suitable physical device" };
  }

  return std::move((*candidates)[highestScoreIndex]);
}

std::expected<std::uint32_t, std::string> SelectQueueFamilyIndex(vk::PhysicalDevice physicalDevice) noexcept {
  const std::vector queueFamiliesProperties = physicalDevice.getQueueFamilyProperties();

  for (std::size_t i = 0; i < queueFamiliesProperties.size(); ++i) {
    const vk::QueueFamilyProperties properties = queueFamiliesProperties[i];
    const vk::QueueFlags flags = properties.queueFlags;

#ifndef VKA_ONLY_COMPUTE
    constexpr vk::QueueFlagBits requiredQueueFlags = vk::QueueFlagBits::eGraphics;
#else
    constexpr vk::QueueFlagBits requiredQueueFlags = vk::QueueFlagBits::eCompute;
#endif

    if ((flags & requiredQueueFlags) == requiredQueueFlags) {
      return i;
    }
  }

  return std::unexpected{ "Failed to find valid queue family" };
}

std::expected<vk::raii::Device, std::string> CreateDevice(
  vk::raii::PhysicalDevice& physicalDevice,
  const std::uint32_t queueFamilyIndex) noexcept
{
  constexpr float queuePriority{ 1.0F };

  const vk::DeviceQueueCreateInfo deviceQueueInfo{
    .queueFamilyIndex = queueFamilyIndex,
    .queueCount = 1,
    .pQueuePriorities = &queuePriority
  };

  const std::span deviceExtensions = vka::GetRequiredDeviceExtensions();

  const vk::DeviceCreateInfo deviceInfo{
    .pNext = &vka::GetRequiredDeviceFeatures(),
    .queueCreateInfoCount = 1,
    .pQueueCreateInfos = &deviceQueueInfo,
    .enabledExtensionCount = static_cast<std::uint32_t>(deviceExtensions.size()),
    .ppEnabledExtensionNames = deviceExtensions.data()
  };

  auto deviceResult = physicalDevice.createDevice(deviceInfo);
  if (!deviceResult.has_value()) {
    return std::unexpected{ std::format("Failed to create device: {}", vk::to_string(deviceResult.result)) };
  }

  return std::move(deviceResult.value);
}

}

namespace vka {

Context::operator bool() noexcept {
  return instance != nullptr &&
         physicalDevice != nullptr &&
         device != nullptr &&
         queue != nullptr;
}

std::expected<Context, std::string> CreateContext(const ApplicationInfo& appInfo) noexcept {
  Context context;

  auto instanceResult = CreateInstance(appInfo, context.context);
  if (!instanceResult) {
    return std::unexpected{ instanceResult.error() };
  }

  context.instance = std::move(instanceResult.value());

  auto physicalDeviceResult = SelectPhysicalDevice(context.instance);
  if (!physicalDeviceResult) {
    return std::unexpected{ physicalDeviceResult.error() };
  }

  context.physicalDevice = std::move(physicalDeviceResult.value());

  const auto queueFamilyIndexResult = SelectQueueFamilyIndex(context.physicalDevice);
  if (!queueFamilyIndexResult) {
    return std::unexpected{ queueFamilyIndexResult.error() };
  }

  context.queueFamilyIndex = queueFamilyIndexResult.value();

  auto deviceResult = CreateDevice(context.physicalDevice, context.queueFamilyIndex);
  if (!deviceResult) {
    return std::unexpected{ deviceResult.error() };
  }

  context.device = std::move(deviceResult.value());
  context.queue = context.device.getQueue(context.queueFamilyIndex, 0);

  return context;
}

std::optional<std::string> RecreateContextDeviceAndQueue(Context& context) noexcept {
  auto deviceResult = CreateDevice(context.physicalDevice, context.queueFamilyIndex);
  if (!deviceResult) {
    return deviceResult.error();
  }

  context.device = std::move(deviceResult.value());
  context.queue = context.device.getQueue(context.queueFamilyIndex, 0);

  return {};
}

}
