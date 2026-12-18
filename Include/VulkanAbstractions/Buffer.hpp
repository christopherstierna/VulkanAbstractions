#pragma once

#include <expected>
#include <string>

#include <vulkan/vulkan.hpp>
#include <vk_mem_alloc.h>

#include <VulkanAbstractions/MemoryWriteConfiguration.hpp>

namespace vka {

class Buffer {
public:

  Buffer(
    vk::Buffer buffer,
    vk::DeviceSize size,
    void* mappedData,
    VmaAllocator allocator,
    VmaAllocation allocation
  ) noexcept;

  Buffer() = default;
  ~Buffer() noexcept;

  Buffer(const Buffer&) = delete;
  Buffer& operator=(const Buffer&) = delete;

  Buffer(Buffer&& otherBuffer) noexcept;
  Buffer& operator=(Buffer&& otherBuffer) noexcept;

  Buffer& operator=(std::nullptr_t) noexcept;
  bool operator==(std::nullptr_t) const noexcept;

  std::expected<void, std::string> Write(const MemoryWriteConfiguration& writeConfiguration);
  std::expected<void, std::string> Flush(vk::DeviceSize offset = 0, vk::DeviceSize length = vk::WholeSize) const;
  std::expected<void, std::string> Invalidate(vk::DeviceSize offset = 0, vk::DeviceSize length = vk::WholeSize) const;
  bool IsValid() const noexcept;

  vk::Buffer buffer{ nullptr };
  vk::DeviceSize size{ 0 };
  void* mappedData{ nullptr };

private:

  VmaAllocator allocator{ nullptr };
  VmaAllocation allocation{ nullptr };

};

}
