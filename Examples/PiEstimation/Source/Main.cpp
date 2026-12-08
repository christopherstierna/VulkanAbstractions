#include <exception>
#include <print>
#include <iostream>
#include <cstdlib>

float EstimatePi();

int main() {
  try {
    std::println("Pi is approximately {}", EstimatePi());
  } catch (const std::exception& exception) {
    std::println(std::cerr, "Exception caught: {}", exception.what());
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}