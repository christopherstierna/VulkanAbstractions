#include "MemoryWrite.hpp"
#include "Buffer.hpp"
#include "Image.hpp"

namespace vka {

std::expected<void, std::string> WriteToBuffer(
  Buffer& buffer,
  const MemoryWriteConfiguration& writeConfiguration
) noexcept {
  std::memcpy(
    static_cast<std::byte*>(buffer.mappedData) + writeConfiguration.dstOffset,
    static_cast<const std::byte*>(writeConfiguration.data) + writeConfiguration.srcOffset,
    writeConfiguration.size
  );

  VkResult flushResult = VK_SUCCESS;

  switch (writeConfiguration.flushConfiguration) {
  case MemoryFlushConfiguration::FlushWhole:
    flushResult = vmaFlushAllocation(
      buffer.allocator,
      buffer.allocation,
      0,
      vk::WholeSize
    );
    break;

  case MemoryFlushConfiguration::FlushSpecifiedRange:
    flushResult = vmaFlushAllocation(
      buffer.allocator,
      buffer.allocation,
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

std::expected<void, std::string> WriteToImage(
  Image& image,
  const MemoryWriteConfiguration& writeConfiguration
) noexcept
{
  std::memcpy(
    static_cast<std::byte*>(image.mappedData) + writeConfiguration.dstOffset,
    static_cast<const std::byte*>(writeConfiguration.data) + writeConfiguration.srcOffset,
    writeConfiguration.size
  );

  VkResult flushResult = VK_SUCCESS;

  switch (writeConfiguration.flushConfiguration) {
  case MemoryFlushConfiguration::FlushWhole:
    flushResult = vmaFlushAllocation(
      image.allocator,
      image.allocation,
      0,
      vk::WholeSize
    );
    break;

  case MemoryFlushConfiguration::FlushSpecifiedRange:
    flushResult = vmaFlushAllocation(
      image.allocator,
      image.allocation,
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

}