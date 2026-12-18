#include <unordered_map>
#include <stdexcept>

#include "Pipeline.hpp"
#include "Context.hpp"
#include "ReadFile.hpp"

namespace vka {

Pipeline::Pipeline(
  Context& vulkanContext,
  const GraphicsPipelineInfo& graphicsPipelineInfo,
  const RenderingInfo& renderingInfo
)
  :
  device{ vulkanContext.device }
{
  std::vector<vk::raii::ShaderModule> shaderModules;
  std::vector<vk::SpecializationInfo> specializationInfos;
  std::vector<vk::PipelineShaderStageCreateInfo> shaderStageInfos;
  specializationInfos.reserve(graphicsPipelineInfo.shaderStageInfos.size());

  for (const ShaderStageInfo& shaderStageInfo : graphicsPipelineInfo.shaderStageInfos) {
    shaderModules.emplace_back(CreateShaderModule(shaderStageInfo.shaderPath));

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

  CreatePipelineLayout(
    graphicsPipelineInfo.descriptorSets,
    graphicsPipelineInfo.pushConstantRanges
  );

  vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineInfo{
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
      .layout = layout,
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

  pipeline = vk::raii::Pipeline{ device, nullptr, pipelineInfo.get<vk::GraphicsPipelineCreateInfo>() };

  AllocateDescriptorSets(
    graphicsPipelineInfo.descriptorSets
  );
}

Pipeline::Pipeline(
  Context& vulkanContext,
  const ComputePipelineInfo& computePipelineInfo
)
  :
  device{ vulkanContext.device }
{
  vk::raii::ShaderModule shaderModule = CreateShaderModule(computePipelineInfo.shaderStageInfo.shaderPath);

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

  CreatePipelineLayout(
    computePipelineInfo.descriptorSets,
    computePipelineInfo.pushConstantRanges
  );

  pipeline = vk::raii::Pipeline{
    device,
    nullptr,
    vk::ComputePipelineCreateInfo{
      .flags = {},
      .stage = shaderStageInfo,
      .layout = layout
    }
  };

  AllocateDescriptorSets(
    computePipelineInfo.descriptorSets
  );
}

vk::DescriptorSet Pipeline::GetDescriptorSet(const std::size_t setIndex, const std::size_t instanceIndex) const {
  return descriptorSets[descriptorSetOffsets[setIndex] + instanceIndex];
}

void Pipeline::WriteDescriptors(const std::span<const DescriptorWrite> descriptorWrites) {
  if (descriptorWrites.empty()) {
    return;
  }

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

vk::raii::ShaderModule Pipeline::CreateShaderModule(const std::filesystem::path& shaderPath) const {
  const auto readResult = ReadShaderFile(shaderPath);

  if (!readResult) {
    throw std::runtime_error{
      std::format(
        "Failed to create shader module for shader \"{}\" because: {}",
        shaderPath.string(),
        readResult.error()
      )
    };
  }

  const auto& shaderCode = readResult.value();

  const vk::ShaderModuleCreateInfo shaderModuleInfo{
    .codeSize = shaderCode.size() * sizeof(shaderCode.front()),
    .pCode = shaderCode.data(),
  };

  return vk::raii::ShaderModule{ device, shaderModuleInfo };
}

void Pipeline::CreatePipelineLayout(
  const std::span<const DescriptorSet> descriptorSets_,
  const std::span<const vk::PushConstantRange> pushConstantRanges
)
{
  descriptorSetOffsets.clear();
  descriptorSetOffsets.emplace_back(0);

  std::vector<vk::DescriptorSetLayout> descriptorSetLayoutHandles;
  for (const DescriptorSet& descriptorSet : descriptorSets_) {
    descriptorSetLayouts.emplace_back(vk::raii::DescriptorSetLayout{
      device,
      vk::DescriptorSetLayoutCreateInfo{
        .bindingCount = static_cast<std::uint32_t>(descriptorSet.bindings.size()),
        .pBindings = descriptorSet.bindings.data()
      }
    });

    descriptorSetLayoutHandles.emplace_back(descriptorSetLayouts.back());
    descriptorSetOffsets.emplace_back(descriptorSet.numInstances + descriptorSetOffsets.back());
  }

  layout = vk::raii::PipelineLayout{
    device,
    vk::PipelineLayoutCreateInfo{
      .setLayoutCount = static_cast<std::uint32_t>(descriptorSetLayoutHandles.size()),
      .pSetLayouts = descriptorSetLayoutHandles.data(),
      .pushConstantRangeCount = static_cast<std::uint32_t>(pushConstantRanges.size()),
      .pPushConstantRanges = pushConstantRanges.data()
    }
  };
}

void Pipeline::AllocateDescriptorSets(const std::span<const DescriptorSet> descriptorSets_) {
  if (descriptorSets_.empty()) {
    return;
  }

  std::unordered_map<vk::DescriptorType, std::size_t> descriptorTypeCounts;
  std::size_t numSets = 0;

  for (const auto& [numInstances, bindings] : descriptorSets_) {
    numSets += numInstances;
    for (const auto& binding : bindings) {
      if (!descriptorTypeCounts.contains(binding.descriptorType)) {
        descriptorTypeCounts.try_emplace(binding.descriptorType, 0);
      }
      descriptorTypeCounts.at(binding.descriptorType) += binding.descriptorCount * numInstances;
    }
  }

  if (descriptorTypeCounts.size() == 0) {
    return;
  }

  std::vector<vk::DescriptorPoolSize> descriptorPoolSizes;
  for (const auto& [type, count] : descriptorTypeCounts) {
    descriptorPoolSizes.emplace_back(type, count);
  }

  descriptorPool = device.createDescriptorPool(
    vk::DescriptorPoolCreateInfo{
      .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
      .maxSets = static_cast<std::uint32_t>(numSets),
      .poolSizeCount = static_cast<std::uint32_t>(descriptorPoolSizes.size()),
      .pPoolSizes = descriptorPoolSizes.data(),
    }
  );

  std::vector<vk::DescriptorSetLayout> setLayoutHandles;
  for (std::size_t i = 0; i < descriptorSets_.size(); ++i) {
    const auto& descriptorSet = descriptorSets_[i];
    for (std::size_t j = 0; j < descriptorSet.numInstances; ++j) {
      setLayoutHandles.emplace_back(descriptorSetLayouts[i]);
    }
  }

  const vk::DescriptorSetAllocateInfo descriptorSetAllocateInfo{
    .descriptorPool = descriptorPool,
    .descriptorSetCount = static_cast<std::uint32_t>(setLayoutHandles.size()),
    .pSetLayouts = setLayoutHandles.data(),
  };

  descriptorSets = device.allocateDescriptorSets(descriptorSetAllocateInfo);
}

}
