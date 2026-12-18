#pragma once

#include <expected>
#include <string>

#include <vulkan/vulkan.hpp>
#include <vk_mem_alloc.h>

#include <VulkanAbstractions/MemoryWriteConfiguration.hpp>

namespace vka {

class Image {
public:

  Image(
    vk::Image image,
    void* mappedData,
    vk::Extent3D extent,
    VmaAllocator allocator,
    VmaAllocation allocation
  ) noexcept;

  Image() = default;
  ~Image() noexcept;

  Image(const Image&) = delete;
  Image& operator=(const Image&) = delete;

  Image(Image&& otherImage) noexcept;
  Image& operator=(Image&& otherImage) noexcept;

  Image& operator=(std::nullptr_t) noexcept;
  bool operator==(std::nullptr_t) const noexcept;

  std::expected<void, std::string> Write(const MemoryWriteConfiguration& writeConfiguration);
  std::expected<void, std::string> Flush(vk::DeviceSize offset = 0, vk::DeviceSize length = vk::WholeSize) const;
  std::expected<void, std::string> Invalidate(vk::DeviceSize offset = 0, vk::DeviceSize length = vk::WholeSize) const;
  bool IsValid() const noexcept;

  vk::Image image{ nullptr };
  vk::Extent3D extent{ .width = 0, .height = 0, .depth = 0 };
  void* mappedData{ nullptr };

private:

  VmaAllocator allocator{ nullptr };
  VmaAllocation allocation{ nullptr };
  vk::DeviceSize allocationSize{ 0 };

};

}
