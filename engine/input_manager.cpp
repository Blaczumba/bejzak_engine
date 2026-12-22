#include "engine/input_manager.h"

#include <memory>
#include <utility>

#include "platform/input_manager/input_poller.h"
#include "platform/input_manager/mouse_keyboard_manager.h"
#include "xr/input_manager.h"

namespace engine {

void InputManager::pollInputEventsAndActions() {
  for (platform::InputPoller* inputPoller : _inputPollers) {
    inputPoller->pollInputEventsAndActions();
  }
}

void InputManager::setMouseKeyboardManager(
    std::unique_ptr<const platform::MouseKeyboardManager> mouseKeyboardManager) noexcept {
  _mouseKeyboardManager = std::move(mouseKeyboardManager);
}

const platform::MouseKeyboardManager* InputManager::getMouseKeyboardManager() const noexcept {
  return _mouseKeyboardManager.get();
}

const xr::InputManager* InputManager::getXrInputManager() const noexcept {
  return _xrInputManager;
}

}  // namespace engine
