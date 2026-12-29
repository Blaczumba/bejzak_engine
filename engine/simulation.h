#pragma once

#include "engine/frame_composer.h"
#include "engine/input_manager.h"
#include "engine/timer.h"
#include "graphics/rendering_context.h"
#include "platform/events_manager/events_manager.h"
#include "platform/window/window.h"
#include "presentation/presentation.h"

namespace engine {

class Simulation {
public:
  Simulation(platform::Window& window, platform::EventsManager& eventsManager,
             graphics::RenderingContext& renderingContext, presentation::Presentation& presentation,
             FrameComposer& frameComposer, InputManager& inputManager) noexcept;

  void run();

private:
  void update(float deltaTime);

  void update(const presentation::FrameInfo& frameInfo);

  platform::Window& _window;
  platform::EventsManager& _eventsManager;
  presentation::Presentation& _presentation;
  FrameComposer& _frameComposer;
  graphics::RenderingContext& _renderingContext;

  InputManager& _inputManager;

  Timer _timer;
};

}  // namespace engine
