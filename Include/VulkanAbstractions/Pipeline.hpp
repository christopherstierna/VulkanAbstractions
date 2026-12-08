#pragma once

#include <string>
#include <span>
#include <filesystem>
#include <array>
#include <unordered_map>
#include <variant>

#include <vulkan/vulkan_raii.hpp>

namespace vka {

class Context;

struct SpecializationInfo {
  std::span<const vk::SpecializationMapEntry> entries;
  std::size_t dataSize;
  void* data;
};

struct ShaderStageInfo {
  vk::ShaderStageFlagBits stage;
  std::filesystem::path shaderPath;
  std::string entryPoint;
  SpecializationInfo specializationInfo;
};

struct VertexInputStateInfo {
  std::span<const vk::VertexInputBindingDescription> vertexInputBindingDescriptions;
  std::span<const vk::VertexInputAttributeDescription> vertexInputAttributeDescriptions;
};

struct InputAssemblyInfo {
  vk::PrimitiveTopology topology;
  vk::Bool32 primitiveRestartEnable;
};

struct ViewportStateInfo {
  std::span<const vk::Viewport> viewports;
  std::span<const vk::Rect2D> scissors;
};

struct RasterizationStateInfo {
  vk::Bool32 depthClampEnable;
  vk::Bool32 rasterizerDiscardEnable;
  vk::PolygonMode polygonMode;
  vk::CullModeFlags cullMode;
  vk::FrontFace frontFace;
  vk::Bool32 depthBiasEnable;
  float depthBiasConstantFactor;
  float depthBiasClamp;
  float depthBiasSlopeFactor;
  float lineWidth;
};

struct MultisampleStateInfo {
  vk::SampleCountFlagBits rasterizationSamples;
  vk::Bool32 sampleShadingEnable;
  float minSampleShading;
  const VkSampleMask* pSampleMask;
  vk::Bool32 alphaToCoverageEnable;
  vk::Bool32 alphaToOneEnable;
};

struct DepthStencilStateInfo {
  vk::Bool32 depthTestEnable;
  vk::Bool32 depthWriteEnable;
  vk::CompareOp depthCompareOp;
  vk::Bool32 depthBoundsTestEnable;
  vk::Bool32 stencilTestEnable;
  vk::StencilOpState front;
  vk::StencilOpState back;
  float minDepthBounds;
  float maxDepthBounds;
};

struct ColorBlendAttachmentState {
  vk::Bool32 blendEnable;
  vk::BlendFactor srcColorBlendFactor;
  vk::BlendFactor dstColorBlendFactor;
  vk::BlendOp colorBlendOp;
  vk::BlendFactor srcAlphaBlendFactor;
  vk::BlendFactor dstAlphaBlendFactor;
  vk::BlendOp alphaBlendOp;
  vk::ColorComponentFlags colorWriteMask;
};

struct ColorBlendStateCreateInfo {
  vk::Bool32 logicOpEnable;
  vk::LogicOp logicOp;
  std::span<const ColorBlendAttachmentState> attachments;
  std::array<float, 4> blendConstants;
};

struct DescriptorSet {
  std::uint32_t numInstances{ 1 };
  std::span<const vk::DescriptorSetLayoutBinding> bindings;
};

struct GraphicsPipelineInfo {
  std::span<const ShaderStageInfo> shaderStageInfos;
  VertexInputStateInfo vertexInputStateInfo;
  InputAssemblyInfo inputAssemblyInfo;
  ViewportStateInfo viewportStateInfo;
  RasterizationStateInfo rasterizationStateInfo;
  MultisampleStateInfo multisampleStateInfo;
  DepthStencilStateInfo depthStencilStateInfo;
  ColorBlendStateCreateInfo colorBlendStateInfo;
  std::span<const vk::DynamicState> dynamicStates;
  std::span<const DescriptorSet> descriptorSets;
  std::span<const vk::PushConstantRange> pushConstantRanges;
};

struct RenderingInfo {
  std::uint32_t viewMask{ 0 };
  std::span<const vk::Format> colorAttachmentFormats;
  vk::Format depthAttachmentFormat;
  vk::Format stencilAttachmentFormat;
};

struct ComputePipelineInfo {
  ShaderStageInfo shaderStageInfo;
  std::span<const DescriptorSet> descriptorSets;
  std::span<const vk::PushConstantRange> pushConstantRanges;
};

struct DescriptorWrite {
  std::uint32_t instanceIndex{ 0 };
  std::uint32_t set;
  std::uint32_t binding;
  std::uint32_t arrayElement;
  vk::DescriptorType descriptorType;
  std::variant<std::span<const vk::DescriptorBufferInfo>, std::span<const vk::DescriptorImageInfo>> writes;
};

class Pipeline {
public:

  Pipeline(
    Context& vulkanContext,
    const GraphicsPipelineInfo& graphicsPipelineInfo,
    const RenderingInfo& renderingInfo
  );

  Pipeline(
    Context& vulkanContext,
    const ComputePipelineInfo& computePipelineInfo
  );

  Pipeline() = delete;
  ~Pipeline() noexcept = default;

  Pipeline(const Pipeline&) = delete;
  Pipeline& operator=(const Pipeline&) = delete;

  Pipeline(Pipeline&&) noexcept = delete;
  Pipeline& operator=(Pipeline&&) noexcept = delete;

private:

  Context& vulkanContext;

  vk::raii::ShaderModule CreateShaderModule(const std::filesystem::path& shaderPath) const;

  void CreatePipelineLayout(
    std::span<const DescriptorSet> descriptorSets_,
    std::span<const vk::PushConstantRange> pushConstantRanges_
  );

  void AllocateDescriptorSets();

  std::vector<vk::raii::DescriptorSetLayout> descriptorSetLayouts;
  std::vector<vk::DescriptorSetLayout> descriptorSetLayoutHandles;
  std::unordered_map<vk::DescriptorType, std::size_t> descriptorTypeCounts;
  std::vector<std::size_t> descriptorSetOffsets;

  vk::raii::PipelineLayout pipelineLayout{ nullptr };
  vk::raii::Pipeline pipeline{ nullptr };
  vk::raii::DescriptorPool descriptorPool{ nullptr };
  vk::raii::DescriptorSets descriptorSets{ nullptr };

public:

  vk::PipelineLayout GetLayout() const noexcept;
  vk::Pipeline GetPipeline() const noexcept;
  vk::DescriptorSet GetDescriptorSet(std::size_t setIndex, std::size_t instanceIndex = 0) const noexcept;

  void WriteDescriptors(std::span<const DescriptorWrite> descriptorWrites);

};

}