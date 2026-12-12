#include <format>

#include "MemoryAllocator.hpp"
#include "Config.hpp"
#include "Context.hpp"
#include "Buffer.hpp"
#include "Image.hpp"

namespace vka {

MemoryAllocator::~MemoryAllocator() noexcept {
  if (allocator != nullptr) {
    vmaDestroyAllocator(allocator);
  }
}

MemoryAllocator::MemoryAllocator(MemoryAllocator&& otherAllocator) noexcept
  :
  allocator{ otherAllocator.allocator }
{
  otherAllocator.allocator = nullptr;
}

MemoryAllocator& MemoryAllocator::operator=(MemoryAllocator&& otherAllocator) noexcept {
  allocator = otherAllocator.allocator;
  otherAllocator.allocator = nullptr;
  return *this;
}

MemoryAllocator::MemoryAllocator(VmaAllocator& allocator)
  :
  allocator{ allocator }
{}

MemoryAllocator::operator bool() noexcept {
  return allocator != nullptr;
}

std::expected<MemoryAllocator, std::string> CreateMemoryAllocator(Context& vulkanContext) noexcept {
  const VmaAllocatorCreateInfo allocatorCreateInfo{
    .flags = {},
    .physicalDevice = *vulkanContext.physicalDevice,
    .device = *vulkanContext.device,
    .pVulkanFunctions = nullptr,
    .instance = *vulkanContext.instance,
    .vulkanApiVersion = VulkanVersion,
  };

  VmaAllocator allocator;
  const VkResult result = vmaCreateAllocator(&allocatorCreateInfo, &allocator);

  if (result != VK_SUCCESS) {
    return std::unexpected{
      std::format(
        "Failed to create VMA allocator: {}",
        vk::to_string(static_cast<vk::Result>(result))
      )
    };
  }

  return MemoryAllocator{ allocator };
}

std::expected<Buffer, std::string> AllocateBuffer(
  MemoryAllocator& memoryAllocator,
  const BufferAllocationInfo& bufferAllocationInfo
)
{
  const VkBufferCreateInfo bufferCreateInfo{
    .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
    .size = bufferAllocationInfo.size,
    .usage = static_cast<VkBufferUsageFlags>(bufferAllocationInfo.usage),
    .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
  };

  VmaAllocationCreateInfo allocationCreateInfo{};
  allocationCreateInfo.usage = VMA_MEMORY_USAGE_AUTO;

  switch (bufferAllocationInfo.memoryAccessMode) {
  case MemoryAccessMode::HostSequentialWrite:
    allocationCreateInfo.flags =
      VMA_ALLOCATION_CREATE_MAPPED_BIT |
      VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
    break;

  case MemoryAccessMode::HostRandomReadAndWrite:
    allocationCreateInfo.flags =
      VMA_ALLOCATION_CREATE_MAPPED_BIT |
      VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
    break;

  default:
    allocationCreateInfo.flags = {};
    break;
  }

  VkBuffer buffer;
  VmaAllocation allocation;
  VmaAllocationInfo allocationInfo;

  const VkResult result = vmaCreateBuffer(
    memoryAllocator.allocator,
    &bufferCreateInfo,
    &allocationCreateInfo,
    &buffer,
    &allocation,
    &allocationInfo
  );

  if (result != VK_SUCCESS) {
    return std::unexpected{
      std::format(
        "Failed to allocate buffer: {}",
        vk::to_string(static_cast<vk::Result>(result))
      )
    };
  }

  return Buffer{
    buffer,
    bufferAllocationInfo.size,
    bufferAllocationInfo.memoryAccessMode == MemoryAccessMode::DeviceLocal ? nullptr : allocationInfo.pMappedData,
    memoryAllocator.allocator,
    allocation,
  };
}

std::expected<Image, std::string> AllocateImage(
  MemoryAllocator& memoryAllocator,
  const ImageAllocationInfo& imageAllocationInfo
)
{
   const VkImageCreateInfo imageCreateInfo{
     .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
     .imageType = static_cast<VkImageType>(imageAllocationInfo.imageType),
     .format = static_cast<VkFormat>(imageAllocationInfo.format),
     .extent = static_cast<VkExtent3D>(imageAllocationInfo.extent),
     .mipLevels = imageAllocationInfo.mipLevels,
     .arrayLayers = imageAllocationInfo.arrayLayers,
     .samples = static_cast<VkSampleCountFlagBits>(imageAllocationInfo.sampleCount),
     .tiling = static_cast<VkImageTiling>(imageAllocationInfo.tiling),
     .usage = static_cast<VkImageUsageFlags>(imageAllocationInfo.usage),
     .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
     .initialLayout = static_cast<VkImageLayout>(imageAllocationInfo.initialLayout)
   };

   VmaAllocationCreateInfo allocationCreateInfo{};
   allocationCreateInfo.usage = VMA_MEMORY_USAGE_AUTO;

   switch (imageAllocationInfo.memoryAccessMode) {
   case MemoryAccessMode::HostSequentialWrite:
     allocationCreateInfo.flags =
       VMA_ALLOCATION_CREATE_MAPPED_BIT |
       VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
     break;

   case MemoryAccessMode::HostRandomReadAndWrite:
     allocationCreateInfo.flags =
       VMA_ALLOCATION_CREATE_MAPPED_BIT |
       VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
     break;

   default:
     allocationCreateInfo.flags = {};
     break;
   }

   VkImage image;
   VmaAllocation allocation;
   VmaAllocationInfo allocationInfo;
   allocationInfo.pMappedData = nullptr;

   const VkResult result = vmaCreateImage(
     memoryAllocator.allocator,
     &imageCreateInfo,
     &allocationCreateInfo,
     &image,
     &allocation,
     &allocationInfo
   );

   if (result != VK_SUCCESS) {
    return std::unexpected{
      std::format(
        "Failed to allocate image: {}",
        vk::to_string(static_cast<vk::Result>(result))
      )
    };
   }

   return Image{
     image,
     imageAllocationInfo.memoryAccessMode == MemoryAccessMode::DeviceLocal ? nullptr : allocationInfo.pMappedData,
     imageAllocationInfo.extent,
     memoryAllocator.allocator,
     allocation,
   };
}

}
