# VulkanAbstractions (VKA)

VulkanAbstractions is a C++ library I use in my own Vulkan projects. I'm sharing it in case others find it useful. I don't plan to maintain it actively, and the API may change as my projects evolve.

## Requirements

- A compiler with C++23 support
- CMake 3.25.0 or later
- Vulkan with Vulkan 1.4 headers
- GPUOpen's Vulkan Memory Allocator (VMA)
- SDL3 with Vulkan support for graphics builds

## Build

Both CMake options default to `OFF`.

| Option | `OFF` | `ON` |
| --- | --- | --- |
| `VKA_ONLY_COMPUTE` | Build with graphics support and require SDL3. | Build with compute support only. The library depends on Vulkan and VMA. |
| `VKA_BUILD_EXAMPLES` | Build the library only. | Build the library and the examples. Requires `VKA_ONLY_COMPUTE=OFF`. |

To build and run the examples:

```sh
cmake -S . -B Build -DVKA_BUILD_EXAMPLES=ON
cmake --build Build
Build/Examples/Triangle/VulkanAbstractionsTriangle.exe
Build/Examples/PiEstimation/VulkanAbstractionsPiEstimation.exe
```

## Examples

There is no standalone API documentation. The [Examples](Examples/) directory is the starting point for learning how to use VKA.

- [PiEstimation](Examples/PiEstimation/) estimates π with a Vulkan compute shader.
- [Triangle](Examples/Triangle/) renders a triangle in an SDL3 window.

## License

VKA is available under the [MIT License](LICENSE).
