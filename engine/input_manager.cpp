#include "engine/input_manager.h"

#include "presentation/presentation.h"
#include "platform/input_manager/mouse_keyboard_manager.h"

namespace engine {

InputManager::InputManager(presentation::Presentation& presentation) noexcept
  : _presentation(presentation) {}

void InputManager::setMouseKeyboardManager(
    std::unique_ptr<const platform::MouseKeyboardManager> mouseKeyboardManager) noexcept {
  _mouseKeyboardManager = std::move(mouseKeyboardManager);
}

const platform::MouseKeyboardManager* InputManager::getMouseKeyboardManager() const noexcept {
  return _mouseKeyboardManager.get();
}

}  // namespace engine
