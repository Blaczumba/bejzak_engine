#pragma once

#include <bitset>

#include "presentation/presentation.h"
#include "platform/input_manager/mouse_keyboard_manager.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace engine {

class InputManager {
public:
  InputManager(presentation::Presentation& presentation) noexcept;

  void setMouseKeyboardManager(
      std::unique_ptr<const platform::MouseKeyboardManager> mouseKeyboardManager) noexcept;

  const platform::MouseKeyboardManager* getMouseKeyboardManager() const noexcept;

  // TODO: Set and get other managers like gamepad, joystick etc.

  // Gets or registers new action of type T from
  // "/presentation_graphics_communication/input_manager.h".
  template <typename T>
  std::optional<T>* registerListeningFor();

private:
  presentation::Presentation& _presentation;

  std::unique_ptr<const platform::MouseKeyboardManager> _mouseKeyboardManager;
};

template <typename T>
std::optional<T>* InputManager::registerListeningFor() {
  return _presentation.registerAction<T>();
}

}  // namespace engine
