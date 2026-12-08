#pragma once

#include <string_view>
#include <expected>
#include <string>
#include <utility>
#include <stdexcept>
#include <format>

#include <SDL3/SDL.h>

struct Window {

  Window(const unsigned int width, const unsigned int height, std::string_view title) {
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

  enum class State {
    Restored,
    Minimized,
    Maximized,
  };

  State GetState() const noexcept {
    const SDL_WindowFlags flags = SDL_GetWindowFlags(handle);

    if (flags & SDL_WINDOW_MINIMIZED) {
      return State::Minimized;
    }

    if (flags & SDL_WINDOW_MAXIMIZED) {
      return State::Maximized;
    }

    return State::Restored;
  }

};