#pragma once

#include <vulkan/vulkan.hpp>
#include <vk_mem_alloc.h>

namespace vka {

struct Buffer {

  Buffer(
    vk::Buffer buffer,
    vk::DeviceSize size,
    void* mappedData,
    VmaAllocator allocator,
    VmaAllocation allocation
  );

  Buffer() = default;
  ~Buffer() noexcept;

  Buffer(const Buffer&) = delete;
  Buffer& operator=(const Buffer&) = delete;

  Buffer(Buffer&& otherBuffer) noexcept;
  Buffer& operator=(Buffer&& otherBuffer) noexcept;

  Buffer& operator=(std::nullptr_t) noexcept;
  bool operator==(std::nullptr_t) const noexcept;

  explicit operator bool() const noexcept;

  vk::Buffer buffer{ nullptr };
  vk::DeviceSize size{ 0 };
  void* mappedData{ nullptr };
  VmaAllocator allocator{ nullptr };
  VmaAllocation allocation{ nullptr };

};

}