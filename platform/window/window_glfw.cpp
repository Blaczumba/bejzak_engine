#include "window_glfw.h"

#include <cstdint>
#include <expected>
#include <GLFW/glfw3.h>
#include <memory>
#include <mutex>
#include <span>
#include <string_view>
#include <utility>

#include "common/util/types.h"
#include "platform/input_manager/mouse_keyboard_manager.h"
#include "platform/input_manager/mouse_keyboard_manager_glfw.h"

namespace platform {
namespace {

class GlfwLibraryState {
public:
  GlfwLibraryState() = default;

  ~GlfwLibraryState() {
    if (_initialized) {
      glfwTerminate();
    }
  }

  bool tryInitialize() {
    std::lock_guard<std::mutex> lock(_mutex);
    if (!_initialized) {
      if (glfwInit() == GLFW_FALSE) {
        return false;
      }
      glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
      _initialized = true;
    }
    return true;
  }

private:
  std::mutex _mutex;
  bool _initialized{false};
} glfwGlobalState;

std::expected<GLFWwindow*, WindowGlfw::Error> createGlfwWindow(
    std::string_view windowName, uint32_t width, uint32_t height, bool fullscreen) {
  if (!glfwGlobalState.tryInitialize()) {
    return std::unexpected(WindowGlfw::Error::LIBRARY_INIT_FAILED);
  }
  GLFWwindow* window = glfwCreateWindow(
      width, height, windowName.data(), fullscreen ? glfwGetPrimaryMonitor() : nullptr, nullptr);
  if (!window) {
    return std::unexpected(WindowGlfw::Error::WINDOW_CREATION_FAILED);
  }
  return window;
}

}  // namespace

WindowGlfw::WindowGlfw(GLFWwindow* window) noexcept : _window(window) {
  glfwSetWindowUserPointer(_window, this);
}

WindowGlfw::~WindowGlfw() {
  if (_window) {
    glfwDestroyWindow(_window);
  }
}

WindowGlfw::WindowGlfw(WindowGlfw&& other) noexcept
  : _window(std::exchange(other._window, nullptr)) {}

WindowGlfw& WindowGlfw::operator=(WindowGlfw&& other) noexcept {
  if (this == &other) {
    return *this;
  }

  if (_window) {
    glfwDestroyWindow(_window);
  }

  _window = std::exchange(other._window, nullptr);
  return *this;
}

std::expected<WindowGlfw, WindowGlfw::Error> WindowGlfw::create(
    std::string_view windowName, uint32_t width, uint32_t height, bool fullscreen) {
  std::expected<GLFWwindow*, Error> windowOrError =
      createGlfwWindow(windowName, width, height, fullscreen);
  if (windowOrError.has_value()) {
    return WindowGlfw(windowOrError.value());
  }
  return std::unexpected(windowOrError.error());
}

std::expected<std::unique_ptr<WindowGlfw>, WindowGlfw::Error> WindowGlfw::createPtr(
    std::string_view windowName, uint32_t width, uint32_t height, bool fullscreen) {
  std::expected<GLFWwindow*, Error> windowOrError =
      createGlfwWindow(windowName, width, height, fullscreen);
  if (windowOrError.has_value()) {
    return std::unique_ptr<WindowGlfw>(new WindowGlfw(windowOrError.value()));
  }
  return std::unexpected(windowOrError.error());
}

bool WindowGlfw::shouldClose() const {
  return glfwWindowShouldClose(_window);
}

Extent2D WindowGlfw::getFramebufferSize() const {
  int width, height;
  glfwWaitEvents();
  glfwGetFramebufferSize(_window, &width, &height);
  return {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
}

std::span<const char* const> WindowGlfw::getVulkanExtensions() const {
  uint32_t glfwExtensionCount;
  const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
  return std::span<const char* const>{glfwExtensions, glfwExtensionCount};
}

void* WindowGlfw::getNativeHandler() const {
  return _window;
}

std::unique_ptr<const MouseKeyboardManager> WindowGlfw::createMouseKeyboardManager() const {
  return std::make_unique<const MouseKeyboardManagerGlfw>(*this);
}

}  // namespace platform
