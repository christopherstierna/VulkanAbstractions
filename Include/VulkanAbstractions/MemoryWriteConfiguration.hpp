#pragma once

#include <cstdint>

namespace vka {

struct Buffer;
struct Image;

enum class MemoryFlushConfiguration {
  DontFlush,
  FlushWhole,
  FlushSpecifiedRange,
};

struct MemoryWriteConfiguration {
  const void* data;
  std::uint64_t size;
  std::uint64_t dstOffset{ 0 };
  std::uint64_t srcOffset{ 0 };
  MemoryFlushConfiguration flushConfiguration;
  std::uint64_t flushOffset;
  std::uint64_t flushSize;
};

}