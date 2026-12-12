#pragma once

#include <expected>

#include <vulkan/vulkan.hpp>
#include <vk_mem_alloc.h>

namespace vka {

struct Context;
struct Buffer;
struct Image;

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

struct MemoryAllocator {
  explicit MemoryAllocator(VmaAllocator& allocator);

  MemoryAllocator() = default;
  ~MemoryAllocator() noexcept;

  MemoryAllocator(const MemoryAllocator&) = delete;
  MemoryAllocator& operator=(const MemoryAllocator&) = delete;

  MemoryAllocator(MemoryAllocator&& otherAllocator) noexcept;
  MemoryAllocator& operator=(MemoryAllocator&& otherAllocator) noexcept;

  operator bool() noexcept;

  VmaAllocator allocator{ nullptr };
};

std::expected<MemoryAllocator, std::string> CreateMemoryAllocator(Context& vulkanContext) noexcept;

std::expected<Buffer, std::string> AllocateBuffer(
  MemoryAllocator& memoryAllocator,
  const BufferAllocationInfo& bufferAllocationInfo
);

std::expected<Image, std::string> AllocateImage(
  MemoryAllocator& memoryAllocator,
  const ImageAllocationInfo& imageAllocationInfo
);

}