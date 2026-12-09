#pragma once

#include "common/abstractions/presentation.h"
#include "engine/frame_composer.h"
#include "engine/input_manager.h"
#include "engine/timer.h"
#include "platform/window/window.h"

namespace engine {

class Simulation {
public:
  Simulation(platform::Window& window, common::Presentation& presentation,
             FrameComposer& frameComposer, InputManager& inputManager) noexcept;

  void run();

private:
  void update(float deltaTime);

  platform::Window& _window;
  common::Presentation& _presentation;
  FrameComposer& _frameComposer;
  std::unique_ptr<common::GraphicsContext> _graphicsContext;

  InputManager& _inputManager;

  Timer _timer;
};

}  // namespace engine
