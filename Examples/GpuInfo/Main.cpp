#include <cstdlib>
#include <print>
#include <iostream>

#include <SDL3/SDL.h>
#include <VulkanAbstractions/Context.hpp>

int main() {
  SDL_Init(SDL_INIT_VIDEO); // Hack because VKA_ONLY_COMPUTE is OFF when building examples

  auto vulkanContextResult = vka::CreateContext(vka::ApplicationInfo{
      .applicationName = "GpuInfo",
      .applicationVersion = vk::makeVersion(1, 0, 0),
      .engineName = "No Engine",
      .engineVersion = vk::makeVersion(1, 0, 0),
  });

  if (!vulkanContextResult) {
    std::println(std::cerr, "{}", vulkanContextResult.error());
    return EXIT_FAILURE;
  }

  vka::Context vulkanContext = std::move(vulkanContextResult.value());

  const auto properties = vulkanContext.physicalDevice.getProperties();
  const auto version = properties.apiVersion;
  const auto memory = vulkanContext.physicalDevice.getMemoryProperties();
  const auto queue_families = vulkanContext.physicalDevice.getQueueFamilyProperties();
  const auto& limits = properties.limits;

  vk::DeviceSize deviceLocalBytes = 0;
  for (std::size_t index = 0; index < memory.memoryHeapCount; ++index) {
    const auto& heap = memory.memoryHeaps[index];
    if (heap.flags & vk::MemoryHeapFlagBits::eDeviceLocal) {
      deviceLocalBytes += heap.size;
    }
  }

  std::println("Name: {}", properties.deviceName.data());
  std::println("Type: {}", vk::to_string(properties.deviceType));
  std::println("Vendor ID: {:#x}", properties.vendorID);
  std::println("Device ID: {:#x}", properties.deviceID);
  std::println("Driver version (raw): {:#010x}", properties.driverVersion);

  std::println(
    "Vulkan API: {}.{}.{}",
    VK_API_VERSION_MAJOR(version),
    VK_API_VERSION_MINOR(version),
    VK_API_VERSION_PATCH(version)
  );

  constexpr double BytesPerGib = 1024.0 * 1024.0 * 1024.0;

  std::println("Device-local memory: {:.2f} GiB", deviceLocalBytes / BytesPerGib);
  std::println("Max 2D image dimension: {} texels", limits.maxImageDimension2D);

  std::println(
    "Max compute workgroup size per axis (X, Y, Z): {}, {}, {}",
    limits.maxComputeWorkGroupSize[0],
    limits.maxComputeWorkGroupSize[1],
    limits.maxComputeWorkGroupSize[2]
  );

  std::println("Max compute invocations per workgroup: {}", limits.maxComputeWorkGroupInvocations);
  std::println("Queue families:");

  for (std::size_t index = 0; index < queue_families.size(); ++index) {
    const auto& family = queue_families[index];

    std::println(
      "\t[{}] Queue count: {}, capabilities: {}",
      index,
      family.queueCount,
      vk::to_string(family.queueFlags)
    );
  }

  SDL_Quit();

  return EXIT_SUCCESS;
}