#include <VulkanAbstractions/Context.hpp>

namespace vka {

unsigned int GetPhysicalDeviceScore(const vk::PhysicalDevice physicalDevice) noexcept {
  unsigned int score = 0;

  const auto features = physicalDevice.getFeatures2<
    vk::PhysicalDeviceFeatures2,
    vk::PhysicalDeviceVulkan11Features,
    vk::PhysicalDeviceVulkan13Features
  >();

  const auto& vk11 = features.get<vk::PhysicalDeviceVulkan11Features>();
  const auto& vk13 = features.get<vk::PhysicalDeviceVulkan13Features>();

  if (!vk11.shaderDrawParameters) {
    return 0;
  }

  if (!vk13.synchronization2) {
    return 0;
  }

  if (!vk13.dynamicRendering) {
    return 0;
  }

  switch (physicalDevice.getProperties().deviceType) {
  case vk::PhysicalDeviceType::eDiscreteGpu:
    score += 1000;
    break;
  case vk::PhysicalDeviceType::eIntegratedGpu:
    score += 500;
    break;
  default:
    score += 100;
    break;
  }

  return score;
}

const vk::PhysicalDeviceFeatures2& GetRequiredDeviceFeatures() noexcept {
  static const vk::StructureChain features = {
    vk::PhysicalDeviceFeatures2{},
    vk::PhysicalDeviceVulkan11Features{
      .shaderDrawParameters = true,
    },
    vk::PhysicalDeviceVulkan13Features{
      .synchronization2 = true,
      .dynamicRendering = true,
    },
  };
  return features.get<vk::PhysicalDeviceFeatures2>();
}

}