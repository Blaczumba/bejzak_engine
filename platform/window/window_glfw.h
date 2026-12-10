#pragma once

#include <cstdint>
#include <expected>
#include <GLFW/glfw3.h>
#include <memory>
#include <span>
#include <string_view>

#include "platform/input_manager/mouse_keyboard_manager.h"
#include "platform/window/window.h"

namespace platform {

class WindowGlfw final : public Window {
  WindowGlfw(GLFWwindow* window) noexcept;

public:
  WindowGlfw() noexcept = default;

  ~WindowGlfw() override;

  WindowGlfw(WindowGlfw&& other) noexcept;

  WindowGlfw& operator=(WindowGlfw&& other) noexcept;

  enum class Error : uint8_t {
    LIBRARY_INIT_FAILED = 0,
    WINDOW_CREATION_FAILED = 1
  };

  static std::expected<WindowGlfw, Error> create(
      std::string_view windowName, uint32_t width, uint32_t height, bool fullscreen);

  static std::expected<std::unique_ptr<WindowGlfw>, Error> createPtr(
      std::string_view windowName, uint32_t width, uint32_t height, bool fullscreen);

  bool shouldClose() const override;

  void pollEvents() override;

  Extent2D getFramebufferSize() const override;

  std::span<const char* const> getVulkanExtensions() const override;

  void* getNativeHandler() const override;

  std::unique_ptr<const MouseKeyboardManager> createMouseKeyboardManager() const;

private:
  GLFWwindow* _window = nullptr;
};

}  // namespace platform
