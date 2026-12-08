#pragma once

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
  );

  Image() = default;
  ~Image() noexcept;

  Image(const Image&) = delete;
  Image& operator=(const Image&) = delete;

  Image(Image&& otherImage) noexcept;
  Image& operator=(Image&& otherImage) noexcept;

  Image& operator=(std::nullptr_t) noexcept;
  bool operator==(std::nullptr_t) const noexcept;

  explicit operator bool() const noexcept;

  void Write(const MemoryWriteConfiguration& writeConfiguration) noexcept;

  vk::Image image{ nullptr };
  void* mappedData{ nullptr };
  vk::Extent3D extent{ .width = 0, .height = 0, .depth = 0 };

private:

  VmaAllocator allocator{ nullptr };
  VmaAllocation allocation{ nullptr };

};

}