#include <unordered_map>

#include "Pipeline.hpp"
#include "Context.hpp"
#include "ReadFile.hpp"

namespace {

struct PipelineLayoutResult {
  std::vector<vk::DescriptorSetLayout> descriptorSetLayoutHandles;
  std::unordered_map<vk::DescriptorType, std::size_t> descriptorTypeCounts;
};

std::expected<vk::raii::ShaderModule, std::string> CreateShaderModule(
  vka::Context& vulkanContext,
  const std::filesystem::path& shaderPath
) noexcept
{
  const auto readResult = ReadShaderFile(shaderPath);

  if (!readResult) {
    return std::unexpected{
      std::format(
        "Failed to create shader module for shader \"{}\" because: {}",
        shaderPath.string(),
        readResult.error()
      )
    };
  }

  const auto& shaderCode = readResult.value();

  vk::ShaderModuleCreateInfo shaderModuleInfo{
    .codeSize = shaderCode.size() * sizeof(shaderCode.front()),
    .pCode = shaderCode.data(),
  };

  auto shaderModuleResult = vulkanContext.device.createShaderModule(shaderModuleInfo);
  if (!shaderModuleResult.has_value()) {
    return std::unexpected{ std::format("Failed to create shader module: {}", vk::to_string(shaderModuleResult.result)) };
  }

  return std::move(shaderModuleResult.value);
}

std::expected<PipelineLayoutResult, std::string> CreatePipelineLayout(
  vka::Context& vulkanContext,
  vka::Pipeline& pipeline,
  const std::span<const vka::DescriptorSet> descriptorSets,
  const std::span<const vk::PushConstantRange> pushConstantRanges
) noexcept
{
  using namespace vka;

  PipelineLayoutResult result;

  pipeline.descriptorSetOffsets.emplace_back(0);

  for (const DescriptorSet& descriptorSet : descriptorSets) {
    for (const vk::DescriptorSetLayoutBinding& binding : descriptorSet.bindings) {

      const std::uint32_t count = binding.descriptorCount * descriptorSet.numInstances;
      if (result.descriptorTypeCounts.contains(binding.descriptorType)) {
        result.descriptorTypeCounts.at(binding.descriptorType) += count;
      } else {
        result.descriptorTypeCounts.try_emplace(binding.descriptorType, count);
      }

    }

    for (unsigned int i = 0; i < descriptorSet.numInstances; ++i) {
      auto descriptorSetLayoutResult = vulkanContext.device.createDescriptorSetLayout(
        vk::DescriptorSetLayoutCreateInfo{
         .bindingCount = static_cast<std::uint32_t>(descriptorSet.bindings.size()),
         .pBindings = descriptorSet.bindings.data()
       }
      );

      if (!descriptorSetLayoutResult.has_value()) {
        return std::unexpected{
          std::format(
            "Failed to create descriptor set layout: {}",
            vk::to_string(descriptorSetLayoutResult.result)
          )
        };
      }

      pipeline.descriptorSetLayouts.emplace_back(std::move(descriptorSetLayoutResult.value));
      result.descriptorSetLayoutHandles.emplace_back(pipeline.descriptorSetLayouts.back());
    }

    pipeline.descriptorSetOffsets.emplace_back(pipeline.descriptorSetOffsets.back() + descriptorSet.numInstances);
  }

  auto pipelineLayoutResult = vulkanContext.device.createPipelineLayout(
    vk::PipelineLayoutCreateInfo{
      .setLayoutCount = static_cast<std::uint32_t>(result.descriptorSetLayoutHandles.size()),
      .pSetLayouts = result.descriptorSetLayoutHandles.data(),
      .pushConstantRangeCount = static_cast<std::uint32_t>(pushConstantRanges.size()),
      .pPushConstantRanges = pushConstantRanges.data()
    }
  );

  if (!pipelineLayoutResult.has_value()) {
    return std::unexpected{
      std::format(
        "Failed to create pipeline layout: {}",
        vk::to_string(pipelineLayoutResult.result)
      )
    };
  }

  pipeline.layout = std::move(pipelineLayoutResult.value);

  return result;
}

std::expected<void, std::string> AllocateDescriptorSets(
  vka::Context& vulkanContext,
  vka::Pipeline& pipeline,
  const std::span<const vk::DescriptorSetLayout> descriptorSetLayoutHandles,
  const std::unordered_map<vk::DescriptorType, std::size_t>& descriptorTypeCounts
) noexcept {
  using namespace vka;

  if (descriptorSetLayoutHandles.size() == 0 || descriptorTypeCounts.size() == 0) {
    return {};
  }

  std::vector<vk::DescriptorPoolSize> descriptorPoolSizes;
  for (const auto& [type, count] : descriptorTypeCounts) {
    descriptorPoolSizes.emplace_back(type, count);
  }

  auto descriptorPoolResult = vulkanContext.device.createDescriptorPool(
    vk::DescriptorPoolCreateInfo{
      .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
      .maxSets = static_cast<std::uint32_t>(descriptorSetLayoutHandles.size()),
      .poolSizeCount = static_cast<std::uint32_t>(descriptorPoolSizes.size()),
      .pPoolSizes = descriptorPoolSizes.data(),
    }
  );

  if (!descriptorPoolResult.has_value()) {
    return std::unexpected{
      std::format(
        "Failed to create descriptor pool: {}",
        vk::to_string(descriptorPoolResult.result)
      )
    };
  }

  pipeline.descriptorPool = std::move(descriptorPoolResult.value);

  const vk::DescriptorSetAllocateInfo descriptorSetAllocateInfo{
    .descriptorPool = pipeline.descriptorPool,
    .descriptorSetCount = static_cast<std::uint32_t>(descriptorSetLayoutHandles.size()),
    .pSetLayouts = descriptorSetLayoutHandles.data(),
  };

  auto descriptorSetAllocationResult = vulkanContext.device.allocateDescriptorSets(descriptorSetAllocateInfo);

  if (!descriptorSetAllocationResult.has_value()) {
    return std::unexpected{
      std::format(
        "Failed to allocate descriptor sets: {}",
        vk::to_string(descriptorSetAllocationResult.result)
      )
    };
  }

  pipeline.descriptorSets = std::move(descriptorSetAllocationResult.value);

  return {};
}

}

namespace vka {

Pipeline& Pipeline::operator=(Pipeline&& otherPipeline) noexcept {
  if (this == &otherPipeline) {
    return *this;
  }

  descriptorSets.clear();
  descriptorPool.clear();
  pipeline.clear();
  layout.clear();

  device = otherPipeline.device;
  descriptorSetLayouts = std::move(otherPipeline.descriptorSetLayouts);
  descriptorSetOffsets = std::move(otherPipeline.descriptorSetOffsets);
  layout = std::move(otherPipeline.layout);
  pipeline = std::move(otherPipeline.pipeline);
  descriptorPool = std::move(otherPipeline.descriptorPool);
  descriptorSets = std::move(otherPipeline.descriptorSets);

  return *this;
}

std::expected<Pipeline, std::string> Pipeline::Create(
  Context& vulkanContext,
  const GraphicsPipelineInfo& graphicsPipelineInfo,
  const RenderingInfo& renderingInfo
) noexcept
{
  Pipeline pipeline;
  pipeline.device = vulkanContext.device;

  std::vector<vk::raii::ShaderModule> shaderModules;
  std::vector<vk::SpecializationInfo> specializationInfos;
  std::vector<vk::PipelineShaderStageCreateInfo> shaderStageInfos;
  specializationInfos.reserve(graphicsPipelineInfo.shaderStageInfos.size());

  for (const ShaderStageInfo& shaderStageInfo : graphicsPipelineInfo.shaderStageInfos) {
    auto shaderModuleResult = CreateShaderModule(vulkanContext, shaderStageInfo.shaderPath);
    if (!shaderModuleResult) {
      return std::unexpected{ shaderModuleResult.error() };
    }

    shaderModules.emplace_back(std::move(shaderModuleResult.value()));

    specializationInfos.emplace_back(vk::SpecializationInfo{
      .mapEntryCount = static_cast<std::uint32_t>(shaderStageInfo.specializationInfo.entries.size()),
      .pMapEntries = shaderStageInfo.specializationInfo.entries.data(),
      .dataSize = shaderStageInfo.specializationInfo.dataSize,
      .pData = shaderStageInfo.specializationInfo.data,
    });

    shaderStageInfos.emplace_back(vk::PipelineShaderStageCreateInfo{
      .stage = shaderStageInfo.stage,
      .module = shaderModules.back(),
      .pName = shaderStageInfo.entryPoint.c_str(),
      .pSpecializationInfo = &specializationInfos.back(),
    });
  }

  const vk::PipelineVertexInputStateCreateInfo vertexInputStateInfo{
    .vertexBindingDescriptionCount = static_cast<std::uint32_t>(graphicsPipelineInfo.vertexInputStateInfo.vertexInputBindingDescriptions.size()),
    .pVertexBindingDescriptions = graphicsPipelineInfo.vertexInputStateInfo.vertexInputBindingDescriptions.data(),
    .vertexAttributeDescriptionCount = static_cast<std::uint32_t>(graphicsPipelineInfo.vertexInputStateInfo.vertexInputAttributeDescriptions.size()),
    .pVertexAttributeDescriptions = graphicsPipelineInfo.vertexInputStateInfo.vertexInputAttributeDescriptions.data(),
  };

  const vk::PipelineInputAssemblyStateCreateInfo inputAssemblyInfo{
    .topology = graphicsPipelineInfo.inputAssemblyInfo.topology,
    .primitiveRestartEnable = graphicsPipelineInfo.inputAssemblyInfo.primitiveRestartEnable,
  };

  const vk::PipelineViewportStateCreateInfo viewportStateInfo{
    .viewportCount = static_cast<std::uint32_t>(graphicsPipelineInfo.viewportStateInfo.viewports.size()),
    .pViewports = graphicsPipelineInfo.viewportStateInfo.viewports.data(),
    .scissorCount = static_cast<std::uint32_t>(graphicsPipelineInfo.viewportStateInfo.scissors.size()),
    .pScissors = graphicsPipelineInfo.viewportStateInfo.scissors.data(),
  };

  const vk::PipelineRasterizationStateCreateInfo rasterizationStateInfo{
    .depthClampEnable = graphicsPipelineInfo.rasterizationStateInfo.depthClampEnable,
    .rasterizerDiscardEnable = graphicsPipelineInfo.rasterizationStateInfo.rasterizerDiscardEnable,
    .polygonMode = graphicsPipelineInfo.rasterizationStateInfo.polygonMode,
    .cullMode = graphicsPipelineInfo.rasterizationStateInfo.cullMode,
    .frontFace = graphicsPipelineInfo.rasterizationStateInfo.frontFace,
    .depthBiasEnable = graphicsPipelineInfo.rasterizationStateInfo.depthBiasEnable,
    .depthBiasConstantFactor = graphicsPipelineInfo.rasterizationStateInfo.depthBiasConstantFactor,
    .depthBiasClamp = graphicsPipelineInfo.rasterizationStateInfo.depthBiasClamp,
    .depthBiasSlopeFactor = graphicsPipelineInfo.rasterizationStateInfo.depthBiasSlopeFactor,
    .lineWidth = graphicsPipelineInfo.rasterizationStateInfo.lineWidth,
  };

  const vk::PipelineMultisampleStateCreateInfo multisampleStateInfo{
    .rasterizationSamples = graphicsPipelineInfo.multisampleStateInfo.rasterizationSamples,
    .sampleShadingEnable = graphicsPipelineInfo.multisampleStateInfo.sampleShadingEnable,
    .minSampleShading = graphicsPipelineInfo.multisampleStateInfo.minSampleShading,
    .pSampleMask = graphicsPipelineInfo.multisampleStateInfo.pSampleMask,
    .alphaToCoverageEnable = graphicsPipelineInfo.multisampleStateInfo.alphaToCoverageEnable,
    .alphaToOneEnable = graphicsPipelineInfo.multisampleStateInfo.alphaToOneEnable,
  };

  const vk::PipelineDepthStencilStateCreateInfo depthStencilStateInfo{
    .depthTestEnable = graphicsPipelineInfo.depthStencilStateInfo.depthTestEnable,
    .depthWriteEnable = graphicsPipelineInfo.depthStencilStateInfo.depthWriteEnable,
    .depthCompareOp = graphicsPipelineInfo.depthStencilStateInfo.depthCompareOp,
    .depthBoundsTestEnable = graphicsPipelineInfo.depthStencilStateInfo.depthBoundsTestEnable,
    .stencilTestEnable = graphicsPipelineInfo.depthStencilStateInfo.stencilTestEnable,
    .front = graphicsPipelineInfo.depthStencilStateInfo.front,
    .back = graphicsPipelineInfo.depthStencilStateInfo.back,
    .minDepthBounds = graphicsPipelineInfo.depthStencilStateInfo.minDepthBounds,
    .maxDepthBounds = graphicsPipelineInfo.depthStencilStateInfo.maxDepthBounds,
  };

  std::vector<vk::PipelineColorBlendAttachmentState> colorBlendAttachmentStates;
  for (const ColorBlendAttachmentState& attachmentState : graphicsPipelineInfo.colorBlendStateInfo.attachments) {
    colorBlendAttachmentStates.emplace_back(vk::PipelineColorBlendAttachmentState{
      .blendEnable = attachmentState.blendEnable,
      .srcColorBlendFactor = attachmentState.srcColorBlendFactor,
      .dstColorBlendFactor = attachmentState.dstColorBlendFactor,
      .colorBlendOp = attachmentState.colorBlendOp,
      .srcAlphaBlendFactor = attachmentState.srcAlphaBlendFactor,
      .dstAlphaBlendFactor = attachmentState.dstAlphaBlendFactor,
      .alphaBlendOp = attachmentState.alphaBlendOp,
      .colorWriteMask = attachmentState.colorWriteMask,
    });
  }

  const vk::PipelineColorBlendStateCreateInfo colorBlendStateInfo{
    .logicOpEnable = graphicsPipelineInfo.colorBlendStateInfo.logicOpEnable,
    .logicOp = graphicsPipelineInfo.colorBlendStateInfo.logicOp,
    .attachmentCount = static_cast<std::uint32_t>(colorBlendAttachmentStates.size()),
    .pAttachments = colorBlendAttachmentStates.data(),
    .blendConstants = graphicsPipelineInfo.colorBlendStateInfo.blendConstants,
  };

  const vk::PipelineDynamicStateCreateInfo dynamicStateInfo{
    .dynamicStateCount = static_cast<std::uint32_t>(graphicsPipelineInfo.dynamicStates.size()),
    .pDynamicStates = graphicsPipelineInfo.dynamicStates.data(),
  };

  const auto pipelineLayoutResult = CreatePipelineLayout(
    vulkanContext,
    pipeline,
    graphicsPipelineInfo.descriptorSets,
    graphicsPipelineInfo.pushConstantRanges
  );

  if (!pipelineLayoutResult) {
    return std::unexpected{ pipelineLayoutResult.error() };
  }

  vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain{
    {
      .flags =  {},
      .stageCount = static_cast<std::uint32_t>(shaderStageInfos.size()),
      .pStages = shaderStageInfos.data(),
      .pVertexInputState = &vertexInputStateInfo,
      .pInputAssemblyState = &inputAssemblyInfo,
      .pViewportState = &viewportStateInfo,
      .pRasterizationState = &rasterizationStateInfo,
      .pMultisampleState = &multisampleStateInfo,
      .pDepthStencilState = &depthStencilStateInfo,
      .pColorBlendState = &colorBlendStateInfo,
      .pDynamicState = &dynamicStateInfo,
      .layout = pipeline.layout,
      .renderPass = nullptr,
    },
    {
      .viewMask = renderingInfo.viewMask,
      .colorAttachmentCount = static_cast<std::uint32_t>(renderingInfo.colorAttachmentFormats.size()),
      .pColorAttachmentFormats = renderingInfo.colorAttachmentFormats.data(),
      .depthAttachmentFormat = renderingInfo.depthAttachmentFormat,
      .stencilAttachmentFormat = renderingInfo.stencilAttachmentFormat,
    }
  };

  auto pipelineResult = vulkanContext.device.createGraphicsPipeline(
    nullptr,
    pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>()
  );

  if (!pipelineResult.has_value()) {
    return std::unexpected{
      std::format(
        "Failed to create graphics pipeline: {}",
        vk::to_string(pipelineResult.result)
      )
    };
  }

  pipeline.pipeline = std::move(pipelineResult.value);

  const auto descriptorSetAllocationResult = AllocateDescriptorSets(
    vulkanContext,
    pipeline,
    pipelineLayoutResult.value().descriptorSetLayoutHandles,
    pipelineLayoutResult.value().descriptorTypeCounts
  );

  if (!descriptorSetAllocationResult) {
    return std::unexpected{ descriptorSetAllocationResult.error() };
  }

  return pipeline;
}

std::expected<Pipeline, std::string> Pipeline::Create(
  Context& vulkanContext,
  const ComputePipelineInfo& computePipelineInfo
) noexcept
{
  Pipeline pipeline;
  pipeline.device = vulkanContext.device;

  auto shaderModuleResult = CreateShaderModule(vulkanContext, computePipelineInfo.shaderStageInfo.shaderPath);
  if (!shaderModuleResult) {
    return std::unexpected{ shaderModuleResult.error() };
  }

  vk::raii::ShaderModule shaderModule = std::move(shaderModuleResult.value());

  const vk::SpecializationInfo specializationInfo{
    .mapEntryCount = static_cast<std::uint32_t>(computePipelineInfo.shaderStageInfo.specializationInfo.entries.size()),
    .pMapEntries = computePipelineInfo.shaderStageInfo.specializationInfo.entries.data(),
    .dataSize = computePipelineInfo.shaderStageInfo.specializationInfo.dataSize,
    .pData = computePipelineInfo.shaderStageInfo.specializationInfo.data,
  };

  const vk::PipelineShaderStageCreateInfo shaderStageInfo{
    .stage = computePipelineInfo.shaderStageInfo.stage,
    .module = shaderModule,
    .pName = computePipelineInfo.shaderStageInfo.entryPoint.c_str(),
    .pSpecializationInfo = &specializationInfo,
  };

  const auto pipelineLayoutResult = CreatePipelineLayout(
    vulkanContext,
    pipeline,
    computePipelineInfo.descriptorSets,
    computePipelineInfo.pushConstantRanges
  );

  if (!pipelineLayoutResult.has_value()) {
    return std::unexpected{ pipelineLayoutResult.error() };
  }

  auto pipelineResult = vulkanContext.device.createComputePipeline(
     nullptr,
     vk::ComputePipelineCreateInfo{
      .flags = {},
      .stage = shaderStageInfo,
      .layout = pipeline.layout
    }
  );

  if (!pipelineResult.has_value()) {
    return std::unexpected{ std::format("Failed to create compute pipeline: {}", vk::to_string(pipelineResult.result)) };
  }

  pipeline.pipeline = std::move(pipelineResult.value);

  const auto descriptorSetAllocationResult = AllocateDescriptorSets(
    vulkanContext,
    pipeline,
    pipelineLayoutResult.value().descriptorSetLayoutHandles,
    pipelineLayoutResult.value().descriptorTypeCounts
  );

  if (!descriptorSetAllocationResult) {
    return std::unexpected{ descriptorSetAllocationResult.error() };
  }

  return pipeline;
}

vk::DescriptorSet Pipeline::GetDescriptorSet(std::size_t setIndex, std::size_t instanceIndex) noexcept {
  return descriptorSets[descriptorSetOffsets[setIndex] + instanceIndex];
}

void Pipeline::WriteDescriptors(const std::span<const DescriptorWrite> descriptorWrites) noexcept {
  std::vector<vk::WriteDescriptorSet> writes;

  for (const auto& descriptorWrite : descriptorWrites) {
    vk::WriteDescriptorSet write{
      .dstSet = GetDescriptorSet(descriptorWrite.set, descriptorWrite.instanceIndex),
      .dstBinding = descriptorWrite.binding,
      .dstArrayElement = descriptorWrite.arrayElement,
      .descriptorCount = 0,
      .descriptorType = descriptorWrite.descriptorType,
      .pImageInfo = nullptr,
      .pBufferInfo = nullptr,
    };

    using BufferWrites = std::span<const vk::DescriptorBufferInfo>;
    using ImageWrites = std::span<const vk::DescriptorImageInfo>;

    const bool isBufferWrite = std::holds_alternative<BufferWrites>(descriptorWrite.writes);

    if (isBufferWrite) {
      const auto& bufferWrites = std::get<BufferWrites>(descriptorWrite.writes);
      write.descriptorCount = bufferWrites.size();
      write.pBufferInfo = bufferWrites.data();
    } else {
      const auto& imageWrites = std::get<ImageWrites>(descriptorWrite.writes);
      write.descriptorCount = imageWrites.size();
      write.pImageInfo = imageWrites.data();
    }

    writes.emplace_back(write);
  }

  device.updateDescriptorSets(writes, {});
}

bool Pipeline::IsValid() const noexcept {
  return layout != nullptr &&
         pipeline != nullptr;
}

}