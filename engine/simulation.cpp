#include "engine/simulation.h"

#include "engine/frame_composer.h"
#include "engine/input_manager.h"
#include "graphics/rendering_context.h"
#include "platform/events_manager/events_manager.h"
#include "platform/window/window.h"
#include "presentation/presentation.h"

namespace engine {

Simulation::Simulation(
    platform::Window& window, platform::EventsManager& eventsManager,
    graphics::RenderingContext& renderingContext, presentation::Presentation& presentation,
    FrameComposer& frameComposer, InputManager& inputManager) noexcept
  : _window(window), _eventsManager(eventsManager), _presentation(presentation),
    _frameComposer(frameComposer), _renderingContext(renderingContext),
    _inputManager(inputManager) {}

void Simulation::run() {
  presentation::FrameInfo frameInfo;
  while (!_window.shouldClose()) {
    _eventsManager.pollEvents();
    if (!_presentation.pollActionsAndEvents()) {
      continue;
    }

    const float deltaTime = _timer.tick();
    update(deltaTime);

    _renderingContext.waitCompleteExecution();

    _presentation.beginFrame(&frameInfo);
    update(frameInfo);
    if (frameInfo.shouldRender) {
      _frameComposer.renderLayer(_renderingContext, {}, deltaTime);
    }
    _presentation.endFrame();
  }
}

void Simulation::update(float deltaTime) {}

void Simulation::update(const presentation::FrameInfo& frameInfo) {}

}  // namespace engine
