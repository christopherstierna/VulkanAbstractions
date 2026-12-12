#include <VulkanAbstractions/Context.hpp>

namespace vka {

unsigned int GetPhysicalDeviceScore(const vk::PhysicalDevice physicalDevice) noexcept {
  unsigned int score = 0;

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
  static const vk::StructureChain features = { vk::PhysicalDeviceFeatures2{} };
  return features.get<vk::PhysicalDeviceFeatures2>();
}

}