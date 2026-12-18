#pragma once

#include <unordered_map>

#include <VulkanAbstractions/Context.hpp>
#include <VulkanAbstractions/Pipeline.hpp>

#include "SdlContext.hpp"
#include "Window.hpp"

class App {
public:

  App();
  ~App() noexcept;

  App(const App&) = delete;
  App& operator=(const App&) = delete;

  App(App&&) noexcept = delete;
  App& operator=(App&&) noexcept = delete;

  void Run();

private:

  bool running{ false };

  SdlContext sdlContext;
  Window window;
  vka::Context vulkanContext;

  static constexpr std::uint32_t MaxFramesInFlightLimit{ 3 };

  vk::raii::CommandPool commandPool{ nullptr };
  vk::raii::CommandBuffers commandBuffers{ nullptr };
  std::vector<vk::raii::Fence> fencesFrameInFlight;
  std::vector<vk::raii::Semaphore> semaphoresImageAvailable;
  std::vector<vk::raii::Semaphore> semaphoresRenderFinished;
  std::uint32_t frameIndex{ 0 };

  vk::raii::SurfaceKHR swapchainSurface{ nullptr };
  vk::SurfaceFormatKHR swapchainFormat;
  vk::PresentModeKHR swapchainPresentMode;
  vk::Extent2D swapchainExtent;
  std::uint32_t swapchainImageCount;
  std::uint32_t swapchainMinimumImageCount;
  vk::raii::SwapchainKHR swapchain{ nullptr };
  std::vector<vk::Image> swapchainImages;
  std::vector<vk::raii::ImageView> swapchainImageViews;
  std::uint32_t maxFramesInFlight;
  bool swapchainIsDirty{ true };

  void CreateCommandsBuffers();
  void CreateSynchronizationResources();
  void CreateSwapchainSurface();
  void CreateSwapchain();

  vk::SurfaceFormatKHR SelectSwapchainSurfaceFormat()const ;
  vk::PresentModeKHR SelectSwapchainPresentMode() const;
  vk::Extent2D SelectSwapchainExtent() const;
  std::uint32_t SelectSwapchainImageCount() const;

  std::uint32_t swapchainImageIndex;
  std::unordered_map<vk::Format, vka::Pipeline> trianglePipelines;

  void Render();
  void WaitForFrameFence();
  bool GetNextSwapchainImage();
  void MakeSwapchainImageDrawOptimal();
  vka::Pipeline& GetTrianglePipeline();
  void DrawTriangle();
  void MakeSwapchainImagePresentOptimal();
  void SubmitCommandBuffer();
  void IncrementFrameIndex() noexcept;

};