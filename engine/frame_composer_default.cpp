#include "engine/frame_composer_default.h"

#include <glm/glm.hpp>
#include <tuple>

#include "common/abstractions/contexts.h"
#include "common/abstractions/graphics_context.h"
#include "common/camera/camera.h"
#include "common/camera/projection.h"
#include "common/math/engine_math.h"
#include "engine/frame_composer.h"
#include "engine/input_manager.h"
#include "platform/input_manager/mouse_keyboard_manager.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace engine {

FrameComposerDefault::FrameComposerDefault(
    PresentationGraphicsCommunication& communicationLayer, const InputManager& inputManager)
  : _communicationLayer(communicationLayer), _inputManager(inputManager) {}

void FrameComposerDefault::renderLayer(
    common::GraphicsContext& context, const LayerInfo& layerInfo, float deltaTime) {
  // To be removed:
  //_mouseKeyboardManager->setKeyboardCallback([&](Keyboard::Key key, int action) {
  //  switch (key) {
  //    case Keyboard::Key::Escape:
  //      _window->close();
  //      break;
  //  }
  //});

  static const auto [screenWidth, screenHeight] = std::tuple{1920, 1080};
  static Camera camera(PerspectiveProjection{glm::radians(45.0f), 1920.0f / 1080.f, 0.01f, 500.0f},
                       glm::vec3(0.0f), 5.5f, 0.01f);
  static glm::mat4 tempViewMat(1.0f);

  const platform::MouseKeyboardManager& mouseKeyboardManager =
      *_inputManager.getMouseKeyboardManager();
  camera.updateFromKeyboard(mouseKeyboardManager, deltaTime);
  glm::vec2 mousePos = mouseKeyboardManager.getMousePosition();
  const glm::vec3 viewDir = common::getWorldSpaceViewDirection(
      mousePos.x, mousePos.y, screenWidth, screenHeight, glm::inverse(tempViewMat),
      glm::inverse(camera.getProjectionMatrix()));
  _communicationLayer.setCameraContexts({
    common::CameraContext{camera.getPosition(),
                          mouseKeyboardManager.isPressed(platform::Keyboard::Key::R) ?
                              tempViewMat = camera.getViewMatrix() :
                              tempViewMat, camera.getProjectionMatrix(), viewDir}
  });
  _communicationLayer.setScreenPoses({
    {mousePos.x, mousePos.y}
  });
  context.draw();
}

}  // namespace engine
