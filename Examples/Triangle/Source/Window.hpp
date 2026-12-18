#pragma once

#include <string_view>
#include <expected>
#include <string>
#include <utility>
#include <stdexcept>
#include <format>

#include <SDL3/SDL.h>

enum class WindowState {
  Restored,
  Minimized,
  Maximized,
};

class Window {
public:

  Window(const std::string_view title, const unsigned int width, const unsigned int height) {
    handle = SDL_CreateWindow(
      title.data(),
      width,
      height,
      SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN
    );

    if (!handle) {
      throw std::runtime_error{ std::format("Failed to create SDL window because of error: {}", SDL_GetError()) };
    }
  }

  ~Window() noexcept {
    SDL_DestroyWindow(handle);
  }

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;

  Window(Window&&) noexcept = delete;
  Window& operator=(Window&&) noexcept = delete;

  SDL_Window* handle{ nullptr };

  std::expected<std::pair<unsigned int, unsigned int>, std::string> GetFramebufferSize() const noexcept {
    int width, height;
    if (!SDL_GetWindowSize(handle, &width, &height)) {
      return std::unexpected{ std::format("Failed to get window framebuffer size because of error: {}", SDL_GetError()) };
    }
    return std::pair{ width, height };
  }

  WindowState GetState() const noexcept {
    const SDL_WindowFlags flags = SDL_GetWindowFlags(handle);

    if (flags & SDL_WINDOW_MINIMIZED) {
      return WindowState::Minimized;
    }

    if (flags & SDL_WINDOW_MAXIMIZED) {
      return WindowState::Maximized;
    }

    return WindowState::Restored;
  }

};