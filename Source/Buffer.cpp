#include <cstring>
#include <cstddef>
#include <format>

#include "Buffer.hpp"

namespace vka {

Buffer::Buffer(
  vk::Buffer buffer,
  const vk::DeviceSize size,
  void* mappedData,
  VmaAllocator allocator,
  VmaAllocation allocation
) noexcept
  :
  buffer{ buffer },
  size{ size },
  mappedData{ mappedData },
  allocator{ allocator },
  allocation{ allocation }
{}

Buffer::~Buffer() noexcept {
  if (buffer != nullptr) {
    vmaDestroyBuffer(allocator, buffer, allocation);
  }
}

Buffer::Buffer(Buffer&& otherBuffer) noexcept
  :
  buffer{ otherBuffer.buffer },
  size{ otherBuffer.size },
  mappedData{ otherBuffer.mappedData },
  allocator{ otherBuffer.allocator },
  allocation{ otherBuffer.allocation }
{
  otherBuffer.buffer = nullptr;
  otherBuffer.size = 0;
  otherBuffer.mappedData = nullptr;
  otherBuffer.allocator = nullptr;
  otherBuffer.allocation = nullptr;
}

Buffer& Buffer::operator=(Buffer&& otherBuffer) noexcept {
  if (this == &otherBuffer) {
    return *this;
  }

  if (buffer != nullptr) {
    vmaDestroyBuffer(allocator, buffer, allocation);
  }

  buffer = otherBuffer.buffer;
  size = otherBuffer.size;
  mappedData = otherBuffer.mappedData;
  allocator = otherBuffer.allocator;
  allocation = otherBuffer.allocation;

  otherBuffer.buffer = nullptr;
  otherBuffer.size = 0;
  otherBuffer.mappedData = nullptr;
  otherBuffer.allocator = nullptr;
  otherBuffer.allocation = nullptr;

  return *this;
}

Buffer& Buffer::operator=(std::nullptr_t) noexcept {
  if (buffer != nullptr) {
    vmaDestroyBuffer(allocator, buffer, allocation);
  }

  buffer = nullptr;
  size = 0;
  mappedData = nullptr;
  allocator = nullptr;
  allocation = nullptr;

  return *this;
}

bool Buffer::operator==(std::nullptr_t) const noexcept {
  return buffer == nullptr;
}

std::expected<void, std::string> Buffer::Write(const MemoryWriteConfiguration& writeConfiguration) noexcept {
  if (mappedData == nullptr) {
    return std::unexpected{ "Failed to write to buffer because mapped data is nullptr" };
  }

  std::memcpy(
      static_cast<std::byte*>(mappedData) + writeConfiguration.dstOffset,
      static_cast<const std::byte*>(writeConfiguration.data) + writeConfiguration.srcOffset,
      writeConfiguration.size
    );

  VkResult flushResult = VK_SUCCESS;

  switch (writeConfiguration.flushConfiguration) {
  case MemoryFlushConfiguration::FlushWhole:
    flushResult = vmaFlushAllocation(
      allocator,
      allocation,
      0,
      vk::WholeSize
    );
    break;

  case MemoryFlushConfiguration::FlushSpecifiedRange:
    flushResult = vmaFlushAllocation(
      allocator,
      allocation,
      writeConfiguration.flushOffset,
      writeConfiguration.flushSize
    );
    break;

  default:
    break;
  }

  if (flushResult != VK_SUCCESS) {
    return std::unexpected{
      std::format(
        "Failed to flush buffer memory write: {}",
        vk::to_string(static_cast<vk::Result>(flushResult)
      ))
    };
  }

  return {};
}

bool Buffer::IsValid() const noexcept {
  return buffer != nullptr;
}

}
