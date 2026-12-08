#include <cstring>
#include <cstddef>

#include "Image.hpp"

namespace vka {

Image::Image(
  vk::Image image,
  void* mappedData,
  const vk::Extent3D extent,
  VmaAllocator allocator,
  VmaAllocation allocation
)
  :
  image{ image },
  mappedData{ mappedData },
  extent{ extent },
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
  mappedData{ otherImage.mappedData },
  extent{ otherImage.extent },
  allocator{ otherImage.allocator },
  allocation{ otherImage.allocation }
{
  otherImage.image = nullptr;
  otherImage.mappedData = nullptr;
  otherImage.extent = vk::Extent3D{ .width = 0, .height = 0, .depth = 0 };
  otherImage.allocator = nullptr;
  otherImage.allocation = nullptr;
}

Image& Image::operator=(Image&& otherImage) noexcept {
  if (image != nullptr) {
    vmaDestroyImage(allocator, image, allocation);
  }

  image = otherImage.image;
  mappedData = otherImage.mappedData;
  extent = otherImage.extent;
  allocator = otherImage.allocator;
  allocation = otherImage.allocation;

  otherImage.image = nullptr;
  otherImage.mappedData = nullptr;
  otherImage.extent = vk::Extent3D{ .width = 0, .height = 0, .depth = 0 };
  otherImage.allocator = nullptr;
  otherImage.allocation = nullptr;

  return *this;
}

Image& Image::operator=(std::nullptr_t) noexcept {
  if (image != nullptr) {
    vmaDestroyImage(allocator, image, allocation);
  }

  image = nullptr;
  mappedData = nullptr;
  extent = vk::Extent3D{ .width = 0, .height = 0, .depth = 0 };
  allocator = nullptr;
  allocation = nullptr;

  return *this;
}

bool Image::operator==(std::nullptr_t) const noexcept {
  return image == nullptr;
}

Image::operator bool() const noexcept {
  return image != nullptr;
}

void Image::Write(const MemoryWriteConfiguration& writeConfiguration) noexcept {
  std::memcpy(
    static_cast<std::byte*>(mappedData) + writeConfiguration.dstOffset,
    static_cast<const std::byte*>(writeConfiguration.data) + writeConfiguration.srcOffset,
    writeConfiguration.size
  );

  switch (writeConfiguration.flushConfiguration) {
  case MemoryFlushConfiguration::FlushWhole:
    vmaFlushAllocation(
      allocator,
      allocation,
      0,
      vk::WholeSize
    );
    break;

  case MemoryFlushConfiguration::FlushSpecifiedRange:
    vmaFlushAllocation(
      allocator,
      allocation,
      writeConfiguration.flushOffset,
      writeConfiguration.flushSize
    );
    break;

  default:
    break;
  }
}

}