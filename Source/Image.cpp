#include <cstring>
#include <cstddef>
#include <format>

#include "Image.hpp"

namespace vka {

Image::Image(
  vk::Image image,
  void* mappedData,
  const vk::Extent3D extent,
  VmaAllocator allocator,
  VmaAllocation allocation
) noexcept
  :
  image{ image },
  extent{ extent },
  mappedData{ mappedData },
  allocator{ allocator },
  allocation{ allocation }
{}

Image::~Image() noexcept {
  if (image != nullptr) {
    vmaDestroyImage(allocator, image, allocation);
  }
}

Image::Image(Image&& otherImage) noexcept
  :
  image{ otherImage.image },
  extent{ otherImage.extent },
  mappedData{ otherImage.mappedData },
  allocator{ otherImage.allocator },
  allocation{ otherImage.allocation }
{
  otherImage.image = nullptr;
  otherImage.extent = vk::Extent3D{ .width = 0, .height = 0, .depth = 0 };
  otherImage.mappedData = nullptr;
  otherImage.allocator = nullptr;
  otherImage.allocation = nullptr;
}

Image& Image::operator=(Image&& otherImage) noexcept {
  if (this == &otherImage) {
    return *this;
  }

  if (image != nullptr) {
    vmaDestroyImage(allocator, image, allocation);
  }

  image = otherImage.image;
  extent = otherImage.extent;
  mappedData = otherImage.mappedData;
  allocator = otherImage.allocator;
  allocation = otherImage.allocation;

  otherImage.image = nullptr;
  otherImage.extent = vk::Extent3D{ .width = 0, .height = 0, .depth = 0 };
  otherImage.mappedData = nullptr;
  otherImage.allocator = nullptr;
  otherImage.allocation = nullptr;

  return *this;
}

Image& Image::operator=(std::nullptr_t) noexcept {
  if (image != nullptr) {
    vmaDestroyImage(allocator, image, allocation);
  }

  image = nullptr;
  extent = vk::Extent3D{ .width = 0, .height = 0, .depth = 0 };
  mappedData = nullptr;
  allocator = nullptr;
  allocation = nullptr;

  return *this;
}

bool Image::operator==(std::nullptr_t) const noexcept {
  return image == nullptr;
}

std::expected<void, std::string> Image::Write(const MemoryWriteConfiguration& writeConfiguration) noexcept {
  if (mappedData == nullptr) {
    return std::unexpected{ "Failed to write to image because mapped data is nullptr" };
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
        "Failed to flush image memory write: {}",
        vk::to_string(static_cast<vk::Result>(flushResult)
      ))
    };
  }

  return {};
}

bool Image::IsValid() const noexcept {
  return image != nullptr;
}

}
