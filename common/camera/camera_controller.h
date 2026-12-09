#pragma once

#include "platform/input_manager/mouse_keyboard_manager.h"

class MouseKeyboardManager;

class MouseKeyboardCameraController {
public:
  virtual void updateFromKeyboard(
      const platform::MouseKeyboardManager& mouseKeyboardManager, float deltaTime) = 0;
};
