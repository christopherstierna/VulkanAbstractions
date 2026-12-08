#include <exception>
#include <print>
#include <iostream>
#include <cstdlib>

#include "App.hpp"

int main() {
  try {
    App app;
    app.Run();
  } catch (const std::exception& exception) {
    std::println(std::cerr, "Exception caught: {}", exception.what());
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}