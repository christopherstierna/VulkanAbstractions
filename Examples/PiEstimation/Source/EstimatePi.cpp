#include <cstdint>
#include <array>
#include <utility>
#include <stdexcept>

#include <SDL3/SDL.h>
#include <VulkanAbstractions/Context.hpp>
#include <VulkanAbstractions/Pipeline.hpp>
#include <VulkanAbstractions/MemoryAllocator.hpp>
#include <VulkanAbstractions/Buffer.hpp>

namespace {

struct PushConstant {
  std::uint32_t numWorkers;
  std::uint32_t samplesPerWorker;
};

}

float EstimatePi() {
  SDL_Init(SDL_INIT_VIDEO); // Hack because VKA_ONLY_COMPUTE is OFF when building VKA examples

  constexpr std::uint32_t numWorkers{ 10000 }; // 10 000
  constexpr std::uint32_t samplesPerWorker{ 1000000 }; // 1 000 000

  auto vulkanContextResult = vka::CreateContext(vka::ApplicationInfo{
    .applicationName = "Pi Estimation",
    .applicationVersion = vk::makeVersion(1, 0, 0),
    .engineName = "No Engine",
    .engineVersion = vk::makeVersion(1, 0, 0),
  });

  if (!vulkanContextResult) {
    throw std::runtime_error{ vulkanContextResult.error() };
  }

  vka::Context vulkanContext{ std::move(vulkanContextResult.value()) };

  auto memoryAllocatorResult = vka::CreateMemoryAllocator(vulkanContext);
  if (!memoryAllocatorResult) {
    throw std::runtime_error{ memoryAllocatorResult.error() };
  }

  vka::MemoryAllocator vulkanMemoryAllocator{ std::move(memoryAllocatorResult.value()) };

  vka::Buffer workerPiBuffer = *vka::AllocateBuffer(
    vulkanMemoryAllocator,
    {
    .size = sizeof(float) * numWorkers,
    .usage = vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eTransferSrc,
    .memoryAccessMode = vka::MemoryAccessMode::DeviceLocal,
    }
  );

  vka::Buffer hostPiBuffer = *vka::AllocateBuffer(
    vulkanMemoryAllocator,
    {
    .size = workerPiBuffer.size,
    .usage = vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eTransferDst,
    .memoryAccessMode = vka::MemoryAccessMode::HostRandomReadAndWrite,
    }
  );

  vka::Pipeline estimatePiPipeline = *vka::CreatePipeline(
    vulkanContext,
    vka::ComputePipelineInfo{
      .shaderStageInfo = vka::ShaderStageInfo{
        .stage = vk::ShaderStageFlagBits::eCompute,
        .shaderPath = "Resource/EstimatePi.spv",
        .entryPoint = "ComputeMain",
      },
      .descriptorSets = std::array{
        vka::DescriptorSet{
          .bindings = std::array{
            vk::DescriptorSetLayoutBinding{
              .binding = 0,
              .descriptorType = vk::DescriptorType::eStorageBuffer,
              .descriptorCount = 1,
              .stageFlags = vk::ShaderStageFlagBits::eCompute,
            }
          },
        },
      },
      .pushConstantRanges = std::array{
        vk::PushConstantRange{
          .stageFlags = vk::ShaderStageFlagBits::eCompute,
          .offset = 0,
          .size = sizeof(PushConstant),
        },
      },
    }
  );

  const vk::CommandPoolCreateInfo commandPoolInfo{
    .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
    .queueFamilyIndex = vulkanContext.queueFamilyIndex
  };

  auto commandPoolResult = vulkanContext.device.createCommandPool(commandPoolInfo);
  if (!commandPoolResult.has_value()) {
    throw std::runtime_error{
      std::format(
        "Failed to create command pool: {}",
        vk::to_string(commandPoolResult.result)
      )
    };
  }

  vk::raii::CommandPool commandPool = std::move(commandPoolResult.value);

  const vk::CommandBufferAllocateInfo commandBufferAllocateInfo{
    .commandPool = commandPool,
    .level = vk::CommandBufferLevel::ePrimary,
    .commandBufferCount = 1,
  };

  auto commandBufferAllocateResult = vulkanContext.device.allocateCommandBuffers(commandBufferAllocateInfo);
  if (!commandBufferAllocateResult.has_value()) {
    throw std::runtime_error{
      std::format(
        "Failed to create allocate command buffers: {}",
        vk::to_string(commandBufferAllocateResult.result)
      )
    };
  }

  vk::raii::CommandBuffer commandBuffer = std::move(commandBufferAllocateResult.value.front());

  commandBuffer.reset();
  commandBuffer.begin({});

  vka::PipelineWriteDescriptors(
    vulkanContext,
    estimatePiPipeline,
    std::array{
      vka::DescriptorWrite{
        .set = 0,
        .binding = 0,
        .arrayElement = 0,
        .descriptorType = vk::DescriptorType::eStorageBuffer,
        .writes = std::vector{
          vk::DescriptorBufferInfo{
            .buffer = workerPiBuffer.buffer,
            .offset = 0,
            .range = workerPiBuffer.size,
          },
        },
      },
    }
  );

  commandBuffer.bindPipeline(
    vk::PipelineBindPoint::eCompute,
    estimatePiPipeline.pipeline
  );

  commandBuffer.bindDescriptorSets(
    vk::PipelineBindPoint::eCompute,
    estimatePiPipeline.layout,
    0,
    vka::PipelineGetDescriptorSet(estimatePiPipeline, 0),
    nullptr
  );

  PushConstant pushConstant;
  pushConstant.numWorkers = numWorkers;
  pushConstant.samplesPerWorker = samplesPerWorker;

  commandBuffer.pushConstants(
    estimatePiPipeline.layout,
    vk::ShaderStageFlagBits::eCompute,
    0,
    sizeof(pushConstant),
    &pushConstant
  );

  commandBuffer.dispatch(
    static_cast<std::uint32_t>(std::ceil(numWorkers / 256.0F)),
    1,
    1
  );

  commandBuffer.end();

  vulkanContext.queue.submit(
    vk::SubmitInfo{
      .commandBufferCount = 1,
      .pCommandBuffers = &*commandBuffer
    },
    nullptr
  );

  vulkanContext.device.waitIdle();

  commandBuffer.reset();
  commandBuffer.begin({});

  commandBuffer.copyBuffer(
    workerPiBuffer.buffer,
    hostPiBuffer.buffer,
    vk::BufferCopy{
      .srcOffset = 0,
      .dstOffset = 0,
      .size = workerPiBuffer.size,
    }
  );

  commandBuffer.end();

  vulkanContext.queue.submit(
    vk::SubmitInfo{
      .commandBufferCount = 1,
      .pCommandBuffers = &*commandBuffer
    },
    nullptr
  );

  vulkanContext.device.waitIdle();

  float pi = 0;

  for (int i = 0; i < numWorkers; ++i) {
    const float threadEstimation = *(static_cast<float*>(hostPiBuffer.mappedData) + i);
    pi += threadEstimation / numWorkers;
  }

  SDL_Quit();

  return pi;
}