#pragma once

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "platform/input_manager/mouse_keyboard_manager.h"
#include "platform/window/window_glfw.h"

namespace platform {

class MouseKeyboardManagerGlfw final : public MouseKeyboardManager {
public:
  MouseKeyboardManagerGlfw(const WindowGlfw& window);

  bool isPressed(Keyboard::Key key) const override;

  glm::vec2 getMousePosition() const override;

  void setKeyboardCallback(Keyboard::Callback callback) const override;

  void setMouseMoveCallback(Mouse::MoveCallback callback) const override;

  void absorbCursor() const override;

  void freeCursor() const override;

private:
  GLFWwindow* _window;
};

}  // namespace platform
