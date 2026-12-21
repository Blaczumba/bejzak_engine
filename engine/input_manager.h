#pragma once

#include <cassert>

#include "platform/input_manager/input_poller.h"
#include "platform/input_manager/mouse_keyboard_manager.h"
#include "presentation/presentation.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"
#include "xr/input_manager.h"

namespace engine {

class InputManager {
public:
  InputManager() noexcept = default;

  void pollInputEventsAndActions();

  void setMouseKeyboardManager(
      std::unique_ptr<const platform::MouseKeyboardManager> mouseKeyboardManager) noexcept;

  template <typename XrInputManager>
  void setXrInputManager(XrInputManager& inputManager) noexcept;

  const platform::MouseKeyboardManager* getMouseKeyboardManager() const noexcept;

  const xr::InputManager* getXrInputManager() const noexcept;

  // TODO: Set and get other managers like gamepad, joystick etc.

private:
  std::unique_ptr<const platform::MouseKeyboardManager> _mouseKeyboardManager;
  xr::InputManager* _xrInputManager = nullptr;

  // TODO: Change to std::inplace_vector.
  std::vector<platform::InputPoller*> _inputPollers;
};

template <typename XrInputManager>
void InputManager::setXrInputManager(XrInputManager& inputManager) noexcept {
  assert(_xrInputManager == nullptr);
  _xrInputManager = &inputManager;
  _inputPollers.push_back(&inputManager);
}

}  // namespace engine
