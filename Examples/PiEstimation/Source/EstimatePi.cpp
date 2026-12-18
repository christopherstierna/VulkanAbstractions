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

  vka::Context vulkanContext{
    vka::ApplicationInfo{
      .applicationName = "Pi Estimation",
      .applicationVersion = vk::makeVersion(1, 0, 0),
      .engineName = "No Engine",
      .engineVersion = vk::makeVersion(1, 0, 0),
    }
  };

  vka::MemoryAllocator vulkanMemoryAllocator{ vulkanContext };

  vka::Buffer workerPiBuffer = *vulkanMemoryAllocator.AllocateBuffer({
    .size = sizeof(float) * numWorkers,
    .usage = vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eTransferSrc,
    .memoryAccessMode = vka::MemoryAccessMode::DeviceLocal,
  });

  vka::Buffer hostPiBuffer = *vulkanMemoryAllocator.AllocateBuffer({
    .size = workerPiBuffer.size,
    .usage = vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eTransferDst,
    .memoryAccessMode = vka::MemoryAccessMode::HostRandomReadAndWrite,
  });

  vka::Pipeline estimatePiPipeline = vka::Pipeline{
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
  };

  const vk::CommandPoolCreateInfo commandPoolInfo{
    .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
    .queueFamilyIndex = vulkanContext.queueFamilyIndex
  };

  auto commandPool =  vk::raii::CommandPool{ vulkanContext.device, commandPoolInfo };

  const vk::CommandBufferAllocateInfo commandBufferAllocateInfo{
    .commandPool = commandPool,
    .level = vk::CommandBufferLevel::ePrimary,
    .commandBufferCount = 1,
  };

  vk::raii::CommandBuffer commandBuffer = std::move(
    vulkanContext.device.allocateCommandBuffers(commandBufferAllocateInfo).front()
  );

  commandBuffer.reset();
  commandBuffer.begin({});

  estimatePiPipeline.WriteDescriptors(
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
    estimatePiPipeline.GetDescriptorSet(0),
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