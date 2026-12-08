#include <VulkanAbstractions/Config.hpp>

namespace {

const constexpr char* const ValidationLayers[] = { "VK_LAYER_KHRONOS_validation" };
const constexpr char* const InstanceExtensions[] = {};
const constexpr char* const DeviceExtensions[] = { vk::KHRSwapchainExtensionName };

}

namespace vka {

#ifdef NDEBUG
constexpr bool ValidationLayersEnabled = false;
#else
constexpr bool ValidationLayersEnabled = true;
#endif

std::span<const char* const> GetRequiredValidationLayers() noexcept {
  return ValidationLayers;
}

std::span<const char* const> GetRequiredInstanceExtensions() noexcept {
  return { InstanceExtensions, 0 };
}

std::span<const char* const> GetRequiredDeviceExtensions() noexcept {
  return DeviceExtensions;
}

}