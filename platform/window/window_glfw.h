#pragma once

#include <GLFW/glfw3.h>
#include <memory>
#include <span>
#include <string_view>

#include "platform/input_manager/mouse_keyboard_manager.h"
#include "platform/window/window.h"

namespace platform {

class WindowGlfw : public Window, public std::enable_shared_from_this<const WindowGlfw> {
  GLFWwindow* _window;

public:
  WindowGlfw(std::string_view windowName, uint32_t width, uint32_t height, bool fullscreen);

  ~WindowGlfw() override;

  bool shouldClose() const override;

  void pollEvents() override;

  Extent2D getFramebufferSize() const override;

  std::span<const char* const> getVulkanExtensions() const override;

  void* getNativeHandler() const override;

  std::unique_ptr<const MouseKeyboardManager> createMouseKeyboardManager() const;
};

}  // namespace platform
