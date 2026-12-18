#include "Buffer.hpp"
#include "MappedMemory.hpp"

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

std::expected<void, std::string> Buffer::Write(const MemoryWriteConfiguration& writeConfiguration) {
  return WriteMappedMemory(*this, size, writeConfiguration);
}

std::expected<void, std::string> Buffer::Flush(const vk::DeviceSize offset, const vk::DeviceSize length) const {
  return SyncMappedMemory(
    CacheOperation::Flush, allocator, allocation, mappedData, offset, length, size
  );
}

std::expected<void, std::string> Buffer::Invalidate(const vk::DeviceSize offset, const vk::DeviceSize length) const {
  return SyncMappedMemory(
    CacheOperation::Invalidate, allocator, allocation, mappedData, offset, length, size
  );
}

bool Buffer::IsValid() const noexcept {
  return buffer != nullptr;
}

}
