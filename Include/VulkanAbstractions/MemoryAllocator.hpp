#pragma once

#include <vulkan/vulkan.hpp>
#include <vk_mem_alloc.h>

namespace vka {

class Context;
class Buffer;
class Image;

enum class MemoryAccessMode {
  DeviceLocal,
  HostSequentialWrite,
  HostRandomReadAndWrite,
};

struct BufferAllocationInfo {
  vk::DeviceSize size;
  vk::BufferUsageFlags usage;
  MemoryAccessMode memoryAccessMode;
};

struct ImageAllocationInfo {
  vk::ImageType imageType;
  vk::Format format;
  vk::Extent3D extent;
  std::uint32_t mipLevels;
  std::uint32_t arrayLayers;
  vk::SampleCountFlagBits sampleCount;
  vk::ImageUsageFlags usage;
  vk::ImageTiling tiling;
  vk::ImageLayout initialLayout;
  MemoryAccessMode memoryAccessMode;
};

class MemoryAllocator {
public:

  explicit MemoryAllocator(Context& vulkanContext);
  ~MemoryAllocator() noexcept;

  MemoryAllocator(const MemoryAllocator&) = delete;
  MemoryAllocator& operator=(const MemoryAllocator&) = delete;

  MemoryAllocator(MemoryAllocator&&) noexcept = delete;
  MemoryAllocator& operator=(MemoryAllocator&&) noexcept = delete;

  Buffer AllocateBuffer(const BufferAllocationInfo& bufferAllocationInfo);
  Image AllocateImage(const ImageAllocationInfo& imageAllocationInfo);

private:

  VmaAllocator allocator{ nullptr };

};

}