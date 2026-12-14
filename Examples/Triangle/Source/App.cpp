#include <format>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#include "App.hpp"

App::App() {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    throw std::runtime_error{ std::format("Failed to initialize SDL3: {}", SDL_GetError()) };
  }

  window = SDL_CreateWindow(
    "Triangle",
    1000,
    1000,
    SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_VULKAN
  );

  if (!window) {
    throw std::runtime_error{ std::format("Failed to create window: {}", SDL_GetError()) };
  }

  auto vulkanContextResult = vka::Context::Create({
    .applicationName = "Triangle",
    .applicationVersion = vk::makeVersion(1, 0, 0),
    .engineName = "No Engine",
    .engineVersion = vk::makeVersion(1, 0, 0),
  });

  if (!vulkanContextResult) {
    throw std::runtime_error{ vulkanContextResult.error() };
  }

  vulkanContext = std::move(vulkanContextResult.value());

  CreateCommandsBuffers();
  CreateSynchronizationResources();
  CreateSwapchainSurface();
}

App::~App() noexcept {
  if (vulkanContext.device != nullptr) {
    vulkanContext.device.waitIdle();
  }

  SDL_DestroyWindow(window);
  SDL_Quit();
}

void App::Run() {
  running = true;

  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
      case SDL_EVENT_QUIT:
      case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        running = false;
        break;
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        swapchainIsDirty = true;
        break;
      default:
        break;
      }
    }

    SDL_WindowFlags windowFlags = SDL_GetWindowFlags(window);

    if ((SDL_WINDOW_MINIMIZED & windowFlags) == SDL_WINDOW_MINIMIZED) {
      continue;
    }

    if (swapchainIsDirty) {
      vulkanContext.device.waitIdle();
      CreateSwapchain();
    }

    Render();
  }
}

void App::CreateCommandsBuffers() {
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

  commandPool = std::move(commandPoolResult.value);

  const vk::CommandBufferAllocateInfo commandBufferAllocateInfo{
    .commandPool = commandPool,
    .level = vk::CommandBufferLevel::ePrimary,
    .commandBufferCount = MaxFramesInFlightLimit,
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

  commandBuffers = std::move(commandBufferAllocateResult.value);
}

void App::CreateSynchronizationResources() {
  for (std::size_t i = 0; i < MaxFramesInFlightLimit + 1; ++i) {
    auto semaphoreResult = vulkanContext.device.createSemaphore(vk::SemaphoreCreateInfo{});
    if (!semaphoreResult.has_value()) {
      throw std::runtime_error{
        std::format(
          "Failed to create render finished semaphore: {}",
          vk::to_string(semaphoreResult.result)
        )
      };
    }

    semaphoresRenderFinished.emplace_back(std::move(semaphoreResult.value));
  }

  for (std::size_t i = 0; i < MaxFramesInFlightLimit; ++i) {
    auto semaphoreResult = vulkanContext.device.createSemaphore(vk::SemaphoreCreateInfo{});
    if (!semaphoreResult.has_value()) {
      throw std::runtime_error{
        std::format(
          "Failed to create image available semaphore: {}",
          vk::to_string(semaphoreResult.result)
        )
      };
    }

    semaphoresImageAvailable.emplace_back(std::move(semaphoreResult.value));

    auto fenceResult = vulkanContext.device.createFence(vk::FenceCreateInfo{ .flags = vk::FenceCreateFlagBits::eSignaled });
    if (!fenceResult.has_value()) {
      throw std::runtime_error{
        std::format(
          "Failed to create frame in flight fence: {}",
          vk::to_string(fenceResult.result)
        )
      };
    }

    fencesFrameInFlight.emplace_back(std::move(fenceResult.value));
  }
}

void App::CreateSwapchainSurface() {
  VkSurfaceKHR rawSurface;

  if (!SDL_Vulkan_CreateSurface(window, *vulkanContext.instance, nullptr, &rawSurface)) {
    throw std::runtime_error{ std::format("Failed to create window surface: {}", SDL_GetError()) };
  }

  swapchainSurface = vk::raii::SurfaceKHR{ vulkanContext.instance, rawSurface };
}

void App::CreateSwapchain() {
  swapchainFormat = SelectSwapchainSurfaceFormat();
  swapchainPresentMode = SelectSwapchainPresentMode();
  swapchainExtent = SelectSwapchainExtent();
  swapchainImageCount = SelectSwapchainImageCount();
  maxFramesInFlight = swapchainImageCount - 1;

  const vk::SurfaceCapabilitiesKHR surfaceCapabilities =
    std::move(vulkanContext.physicalDevice.getSurfaceCapabilitiesKHR(swapchainSurface).value);

  const vk::SwapchainCreateInfoKHR swapchainInfo{
    .surface = swapchainSurface,
    .minImageCount = swapchainImageCount,
    .imageFormat = swapchainFormat.format,
    .imageColorSpace = swapchainFormat.colorSpace,
    .imageExtent = swapchainExtent,
    .imageArrayLayers = 1,
    .imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
    .imageSharingMode = vk::SharingMode::eExclusive,
    .preTransform = surfaceCapabilities.currentTransform,
    .compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
    .presentMode = swapchainPresentMode,
    .clipped = true,
    .oldSwapchain = *swapchain,
  };

  swapchainImageViews.clear();
  swapchainImages.clear();

  auto swapchainResult = vulkanContext.device.createSwapchainKHR(swapchainInfo);
  if (!swapchainResult.has_value()) {
    throw std::runtime_error{
      std::format(
        "Failed to create swapchain: {}",
        vk::to_string(swapchainResult.result)
      )
    };
  }

  swapchain = std::move(swapchainResult.value);

  auto swapchainImagesResult = swapchain.getImages();
  if (!swapchainImagesResult.has_value()) {
    throw std::runtime_error{
      std::format(
        "Failed to get swapchain images: {}",
        vk::to_string(swapchainImagesResult.result)
      )
    };
  }

  swapchainImages = std::move(swapchainImagesResult.value);

  vk::ImageViewCreateInfo imageViewInfo{
    .viewType = vk::ImageViewType::e2D,
    .format = swapchainFormat.format,
    .subresourceRange = {
      .aspectMask = vk::ImageAspectFlagBits::eColor,
      .levelCount = 1,
      .layerCount = 1
    }
  };

  for (const vk::Image& image : swapchainImages) {
    imageViewInfo.image = image;

    auto imageViewResult = vulkanContext.device.createImageView(imageViewInfo);
    if (!imageViewResult.has_value()) {
      throw std::runtime_error{
        std::format(
          "Failed to create swapchain image view: {}",
          vk::to_string(imageViewResult.result)
        )
      };
    }

    swapchainImageViews.emplace_back(std::move(imageViewResult.value));
  }

  frameIndex = 0;
  swapchainImageIndex = 0;
  swapchainIsDirty = false;
}

vk::SurfaceFormatKHR App::SelectSwapchainSurfaceFormat() const {
  const std::vector availableFormats =
    std::move(vulkanContext.physicalDevice.getSurfaceFormatsKHR(swapchainSurface).value);

  if (availableFormats.size() == 0) {
    throw std::runtime_error{ "Failed to select a surface format" };
  }

  for (const vk::SurfaceFormatKHR& format : availableFormats) {
    if (format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear) {
      return format;
    }

    if (format.format == vk::Format::eR8G8B8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear) {
      return format;
   }
  }

  return availableFormats[0];
}

vk::PresentModeKHR App::SelectSwapchainPresentMode() const {
  constexpr vk::PresentModeKHR PreferredMode = vk::PresentModeKHR::eMailbox;

  const std::vector availableModes =
    std::move(vulkanContext.physicalDevice.getSurfacePresentModesKHR(swapchainSurface).value);

  const bool supportsPreferredMode = std::ranges::any_of(
    availableModes,
    [](const vk::PresentModeKHR mode) -> bool {
      return mode == PreferredMode;
    }
  );

  if (supportsPreferredMode) {
    return PreferredMode;
  }

  return vk::PresentModeKHR::eFifo;
}

vk::Extent2D App::SelectSwapchainExtent() const {
  const vk::SurfaceCapabilitiesKHR surfaceCapabilities =
    std::move(vulkanContext.physicalDevice.getSurfaceCapabilitiesKHR(swapchainSurface).value);

  if (surfaceCapabilities.currentExtent.width != std::numeric_limits<std::uint32_t>::max()) {
    return surfaceCapabilities.currentExtent;
  }

  int framebufferWidth, framebufferHeight;
  SDL_GetWindowSizeInPixels(window, &framebufferWidth, &framebufferHeight);

  return vk::Extent2D{
    .width = std::clamp<std::uint32_t>(
      framebufferWidth,
      surfaceCapabilities.minImageExtent.width,
      surfaceCapabilities.maxImageExtent.width
    ),

    .height = std::clamp<std::uint32_t>(
      framebufferHeight,
      surfaceCapabilities.minImageExtent.height,
      surfaceCapabilities.maxImageExtent.height
    )
  };
}

std::uint32_t App::SelectSwapchainImageCount() const {
  constexpr std::uint32_t PreferredMaxFramesInFlight{ 2 };

  if constexpr (PreferredMaxFramesInFlight > MaxFramesInFlightLimit) {
    throw std::runtime_error{ "Preferred max frames in flight is over the limit" };
  }

  const vk::SurfaceCapabilitiesKHR surfaceCapabilities =
    std::move(vulkanContext.physicalDevice.getSurfaceCapabilitiesKHR(swapchainSurface).value);

  const std::uint32_t minimum = surfaceCapabilities.minImageCount;
  const std::uint32_t maximum = surfaceCapabilities.maxImageCount;

  if (maximum == 0) {
    return PreferredMaxFramesInFlight + 1;
  }

  return std::max(std::min(PreferredMaxFramesInFlight + 1, maximum), minimum);
}

void App::Render() {
  WaitForFrameFence();

  if (!GetNextSwapchainImage()) {
    return;
  }

  vulkanContext.device.resetFences(*fencesFrameInFlight[frameIndex]);

  vk::raii::CommandBuffer& commandBuffer = commandBuffers[frameIndex];
  commandBuffer.reset();
  commandBuffer.begin({});

  MakeSwapchainImageDrawOptimal();
  DrawTriangle();
  MakeSwapchainImagePresentOptimal();

  commandBuffer.end();

  SubmitCommandBuffer();
  IncrementFrameIndex();
}

void App::WaitForFrameFence() {
  vk::raii::Fence& fenceFrameInFlight = fencesFrameInFlight[frameIndex];

  const vk::Result fenceResult = vulkanContext.device.waitForFences(
    *fenceFrameInFlight,
    vk::True,
    std::numeric_limits<std::uint64_t>::max()
  );

  if (fenceResult != vk::Result::eSuccess) {
    throw std::runtime_error{ "Failed to wait for fence frame in flight" };
  }
}

bool App::GetNextSwapchainImage() {
  vk::raii::Semaphore& semaphoreImageAvailable = semaphoresImageAvailable[frameIndex];

  const auto [acquireImageResult, imageIndex] = swapchain.acquireNextImage(
    std::numeric_limits<std::uint64_t>::max(),
    semaphoreImageAvailable,
    nullptr
  );

  if (acquireImageResult == vk::Result::eErrorOutOfDateKHR) {
    swapchainIsDirty = true;
    return false;
  }

  if (acquireImageResult != vk::Result::eSuccess && acquireImageResult != vk::Result::eSuboptimalKHR) {
    throw std::runtime_error{ "Failed to acquire swapchain image" };
  }

  swapchainImageIndex = imageIndex;

  return true;
}

void App::MakeSwapchainImageDrawOptimal() {
  vk::raii::CommandBuffer& commandBuffer = commandBuffers[frameIndex];

  vk::ImageMemoryBarrier2 swapchainBarrierWrite{
    .srcStageMask = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
    .srcAccessMask = vk::AccessFlagBits2::eNone,
    .dstStageMask = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
    .dstAccessMask = vk::AccessFlagBits2::eColorAttachmentWrite,
    .oldLayout = vk::ImageLayout::eUndefined,
    .newLayout = vk::ImageLayout::eColorAttachmentOptimal,
    .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
    .dstQueueFamilyIndex = vk::QueueFamilyIgnored,
    .image = swapchainImages[swapchainImageIndex],
    .subresourceRange = {
      .aspectMask = vk::ImageAspectFlagBits::eColor,
      .baseMipLevel = 0,
      .levelCount = 1,
      .baseArrayLayer = 0,
      .layerCount = 1
    }
  };

  commandBuffer.pipelineBarrier2({
    .dependencyFlags = {},
    .imageMemoryBarrierCount = 1,
    .pImageMemoryBarriers = &swapchainBarrierWrite
  });
}

vka::Pipeline& App::GetTrianglePipeline() {
  if (!trianglePipelines.contains(swapchainFormat.format)) {
    trianglePipelines.try_emplace(
      swapchainFormat.format,
      std::move(*vka::Pipeline::Create(
        vulkanContext,
        vka::GraphicsPipelineInfo{
          .shaderStageInfos = std::array{
            vka::ShaderStageInfo{
              .stage = vk::ShaderStageFlagBits::eVertex,
              .shaderPath = "Resource/Triangle.spv",
              .entryPoint = "VertexMain",
            },
            vka::ShaderStageInfo{
              .stage = vk::ShaderStageFlagBits::eFragment,
              .shaderPath = "Resource/Triangle.spv",
              .entryPoint = "FragmentMain",
            },
          },
          .vertexInputStateInfo = vka::VertexInputStateInfo{},
          .inputAssemblyInfo = vka::InputAssemblyInfo{
            .topology = vk::PrimitiveTopology::eTriangleList,
          },
          .viewportStateInfo = vka::ViewportStateInfo{
            .viewports = std::array{ vk::Viewport{} },
            .scissors = std::array{ vk::Rect2D{} },
          },
          .rasterizationStateInfo = vka::RasterizationStateInfo{
            .depthClampEnable = vk::False,
            .rasterizerDiscardEnable = vk::False,
            .polygonMode = vk::PolygonMode::eFill,
            .cullMode = vk::CullModeFlagBits::eNone,
            .frontFace = vk::FrontFace::eClockwise,
            .depthBiasEnable = vk::False,
            .lineWidth = 1.0F,
          },
          .multisampleStateInfo = vka::MultisampleStateInfo{
            .rasterizationSamples = vk::SampleCountFlagBits::e1,
            .sampleShadingEnable = vk::False,
          },
          .depthStencilStateInfo = vka::DepthStencilStateInfo{
            .depthTestEnable = vk::False,
            .depthWriteEnable = vk::False,
            .depthBoundsTestEnable = vk::False,
            .stencilTestEnable = vk::False,
          },
          .colorBlendStateInfo = vka::ColorBlendStateCreateInfo{
            .logicOpEnable = vk::False,
            .attachments = std::array{
              vka::ColorBlendAttachmentState{
                .blendEnable = vk::False,
                .colorWriteMask = vk::ColorComponentFlagBits::eR |
                                  vk::ColorComponentFlagBits::eG |
                                  vk::ColorComponentFlagBits::eB |
                                  vk::ColorComponentFlagBits::eA
              },
            },
          },
          .dynamicStates = std::array{
            vk::DynamicState::eViewport,
            vk::DynamicState::eScissor
          },
          .descriptorSets = {},
          .pushConstantRanges = {},
        },
        vka::RenderingInfo{
          .colorAttachmentFormats = std::array{ swapchainFormat.format },
        }
      ))
    );
  }

  return trianglePipelines.at(swapchainFormat.format);
}

void App::DrawTriangle() {
  vk::raii::CommandBuffer& commandBuffer = commandBuffers[frameIndex];

  vk::RenderingAttachmentInfo colorAttachmentInfo{
    .imageView = swapchainImageViews[swapchainImageIndex],
    .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
    .loadOp = vk::AttachmentLoadOp::eClear,
    .storeOp = vk::AttachmentStoreOp::eStore,
    .clearValue = vk::ClearColorValue{ 0.0F, 0.0F, 0.0F, 1.0F },
  };

  vk::RenderingInfo renderingInfo{
    .renderArea = {
      .offset = { .x = 0, .y = 0 },
      .extent = swapchainExtent,
    },
    .layerCount = 1,
    .colorAttachmentCount = 1,
    .pColorAttachments = &colorAttachmentInfo,
  };

  commandBuffer.beginRendering(renderingInfo);

  commandBuffer.setViewport(
    0,
    vk::Viewport(
      0.0F,
      0.0F,
      static_cast<float>(swapchainExtent.width),
      static_cast<float>(swapchainExtent.height),
      0.0F,
      1.0F
    )
  );

  commandBuffer.setScissor(
    0,
    vk::Rect2D{
      .offset = vk::Offset2D{ .x = 0, .y = 0 },
      .extent = swapchainExtent,
    }
  );

  vka::Pipeline& pipeline = GetTrianglePipeline();

  commandBuffer.bindPipeline(
    vk::PipelineBindPoint::eGraphics,
    pipeline.pipeline
  );

  commandBuffer.draw(3, 1, 0, 0);

  commandBuffer.endRendering();
}

void App::MakeSwapchainImagePresentOptimal() {
  vk::raii::CommandBuffer& commandBuffer = commandBuffers[frameIndex];

  vk::ImageMemoryBarrier2 swapchainBarrierPresent{
    .srcStageMask = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
    .srcAccessMask = vk::AccessFlagBits2::eColorAttachmentWrite,
    .dstStageMask = vk::PipelineStageFlagBits2::eBottomOfPipe,
    .dstAccessMask = {},
    .oldLayout = vk::ImageLayout::eColorAttachmentOptimal,
    .newLayout = vk::ImageLayout::ePresentSrcKHR,
    .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
    .dstQueueFamilyIndex = vk::QueueFamilyIgnored,
    .image = swapchainImages[swapchainImageIndex],
    .subresourceRange = {
      .aspectMask = vk::ImageAspectFlagBits::eColor,
      .baseMipLevel = 0,
      .levelCount = 1,
      .baseArrayLayer = 0,
      .layerCount = 1
    }
  };

  commandBuffer.pipelineBarrier2({
    .dependencyFlags = {},
    .imageMemoryBarrierCount = 1,
    .pImageMemoryBarriers = &swapchainBarrierPresent
  });
}

void App::SubmitCommandBuffer() {
  vk::raii::CommandBuffer& commandBuffer = commandBuffers[frameIndex];
  vk::raii::Fence& fenceFrameInFlight = fencesFrameInFlight[frameIndex];
  vk::raii::Semaphore& semaphoreRenderFinished = semaphoresRenderFinished[swapchainImageIndex];
  vk::raii::Semaphore& semaphoreImageAvailable = semaphoresImageAvailable[frameIndex];
  vk::PipelineStageFlags waitDestinationStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput;

  const vk::SubmitInfo submitInfo{
    .waitSemaphoreCount = 1,
    .pWaitSemaphores = &*semaphoreImageAvailable,
    .pWaitDstStageMask = &waitDestinationStageMask,
    .commandBufferCount = 1,
    .pCommandBuffers = &*commandBuffer,
    .signalSemaphoreCount = 1,
    .pSignalSemaphores = &*semaphoreRenderFinished
  };

  vulkanContext.queue.submit(submitInfo, *fenceFrameInFlight);

  const vk::PresentInfoKHR presentInfo{
    .waitSemaphoreCount = 1,
    .pWaitSemaphores = &*semaphoreRenderFinished,
    .swapchainCount = 1,
    .pSwapchains = &*swapchain,
    .pImageIndices = &swapchainImageIndex
  };

  const vk::Result presentResult = vulkanContext.queue.presentKHR(presentInfo);

  if (presentResult == vk::Result::eSuboptimalKHR || presentResult == vk::Result::eErrorOutOfDateKHR) {
    swapchainIsDirty = true;
  }
}

void App::IncrementFrameIndex() noexcept {
  frameIndex = (frameIndex + 1) % maxFramesInFlight;
}
