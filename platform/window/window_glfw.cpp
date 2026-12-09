#include "window_glfw.h"

#include <span>

#include "platform/input_manager/mouse_keyboard_manager_glfw.h"

namespace platform {

WindowGlfw::WindowGlfw(
    std::string_view windowName, uint32_t width, uint32_t height, bool fullscreen) {
  glfwInit();
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  _window = glfwCreateWindow(
      width, height, windowName.data(), fullscreen ? glfwGetPrimaryMonitor() : nullptr, nullptr);

  glfwSetWindowUserPointer(_window, this);
}

WindowGlfw::~WindowGlfw() {
  glfwDestroyWindow(_window);
  glfwTerminate();
}

bool WindowGlfw::shouldClose() const {
  return glfwWindowShouldClose(_window);
}

void WindowGlfw::pollEvents() {
  glfwPollEvents();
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
  return std::make_unique<const MouseKeyboardManagerGlfw>(shared_from_this());
}

}  // namespace platform
