#pragma once

#include <cstddef>
#include <cstring>
#include <expected>
#include <format>
#include <limits>
#include <string>

#include <vulkan/vulkan.hpp>
#include <vk_mem_alloc.h>

#include "MemoryWriteConfiguration.hpp"

namespace vka {

enum class CacheOperation {
  Flush,
  Invalidate
};

inline bool IsValidCacheRange(
  const vk::DeviceSize offset,
  const vk::DeviceSize length,
  const vk::DeviceSize capacity
)
{
  return offset <= capacity && (length == vk::WholeSize || length <= capacity - offset);
}

template<typename Resource>
std::expected<void, std::string> WriteMappedMemory(
  const Resource& resource,
  const vk::DeviceSize capacity,
  const MemoryWriteConfiguration& write
)
{
  if (!resource.mappedData) {
    return std::unexpected{ "Memory is not mapped" };
  }

  if (!write.data) {
    return std::unexpected{ "Source data is nullptr" };
  }

  if (write.dstOffset > capacity || write.size > capacity - write.dstOffset) {
    return std::unexpected{ "Write exceeds mapped memory bounds" };
  }

  if (write.flushConfiguration == MemoryFlushConfiguration::FlushSpecifiedRange &&
      !IsValidCacheRange(write.flushOffset, write.flushSize, capacity)) {
    return std::unexpected{ "Flush range is out of bounds" };
  }

  if (write.size != 0) {
    std::memcpy(
      static_cast<std::byte*>(resource.mappedData) + write.dstOffset,
      static_cast<const std::byte*>(write.data) + write.srcOffset,
      write.size
    );
  }

  switch (write.flushConfiguration) {
  case MemoryFlushConfiguration::FlushWhole:
    return resource.Flush();
  case MemoryFlushConfiguration::FlushSpecifiedRange:
    return resource.Flush(write.flushOffset, write.flushSize);
  default:
    return {};
  }
}

inline std::expected<void, std::string> SyncMappedMemory(
  const CacheOperation operation,
  const VmaAllocator allocator,
  const VmaAllocation allocation,
  const void* mappedData,
  const vk::DeviceSize offset,
  const vk::DeviceSize length,
  const vk::DeviceSize capacity
)
{
  if (!mappedData || !allocator || !allocation) {
    return std::unexpected{ "Memory is not mapped" };
  }

  if (!IsValidCacheRange(offset, length, capacity)) {
    return std::unexpected{ "Mapped memory range is out of bounds" };
  }

  if (length == 0 || offset == capacity) {
    return {};
  }

  const VkResult result = operation == CacheOperation::Flush
    ? vmaFlushAllocation(allocator, allocation, offset, length)
    : vmaInvalidateAllocation(allocator, allocation, offset, length);

  if (result != VK_SUCCESS) {
    return std::unexpected{
      std::format(
        "Failed to {} mapped memory: {}",
        operation == CacheOperation::Flush ? "flush" : "invalidate",
        vk::to_string(static_cast<vk::Result>(result))
      )
    };
  }

  return {};
}

}
