#include "Image.hpp"
#include "MappedMemory.hpp"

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
{
  if (allocator && allocation) {
    VmaAllocationInfo info{};
    vmaGetAllocationInfo(allocator, allocation, &info);
    allocationSize = info.size;
  }
}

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
  allocation{ otherImage.allocation },
  allocationSize{ otherImage.allocationSize }
{
  otherImage.image = nullptr;
  otherImage.extent = vk::Extent3D{ .width = 0, .height = 0, .depth = 0 };
  otherImage.mappedData = nullptr;
  otherImage.allocator = nullptr;
  otherImage.allocation = nullptr;
  otherImage.allocationSize = 0;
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
  allocationSize = otherImage.allocationSize;

  otherImage.image = nullptr;
  otherImage.extent = vk::Extent3D{ .width = 0, .height = 0, .depth = 0 };
  otherImage.mappedData = nullptr;
  otherImage.allocator = nullptr;
  otherImage.allocation = nullptr;
  otherImage.allocationSize = 0;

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
  allocationSize = 0;

  return *this;
}

bool Image::operator==(std::nullptr_t) const noexcept {
  return image == nullptr;
}

std::expected<void, std::string> Image::Write(const MemoryWriteConfiguration& writeConfiguration) {
  return WriteMappedMemory(*this, allocationSize, writeConfiguration);
}

std::expected<void, std::string> Image::Flush(vk::DeviceSize offset, vk::DeviceSize length) const {
  return SyncMappedMemory(
    CacheOperation::Flush, allocator, allocation, mappedData, offset, length, allocationSize
  );
}

std::expected<void, std::string> Image::Invalidate(const vk::DeviceSize offset, const vk::DeviceSize length) const {
  return SyncMappedMemory(
    CacheOperation::Invalidate, allocator, allocation, mappedData, offset, length, allocationSize
  );
}

bool Image::IsValid() const noexcept {
  return image != nullptr;
}

}
