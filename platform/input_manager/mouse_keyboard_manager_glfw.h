#pragma once

#include <memory>

#include "platform/input_manager/mouse_keyboard_manager.h"
#include "platform/window/window_glfw.h"

namespace platform {

class MouseKeyboardManagerGlfw : public MouseKeyboardManager {
  std::shared_ptr<const platform::Window> _window;

public:
  MouseKeyboardManagerGlfw(std::shared_ptr<const platform::WindowGlfw> window);

  bool isPressed(Keyboard::Key key) const override;

  glm::vec2 getMousePosition() const override;

  void setKeyboardCallback(Keyboard::Callback callback) const override;

  void setMouseMoveCallback(Mouse::MoveCallback callback) const override;

  void absorbCursor() const override;

  void freeCursor() const override;
};

}  // namespace platform
