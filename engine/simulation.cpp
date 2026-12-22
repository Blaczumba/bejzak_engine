#include "engine/simulation.h"

#include <memory>
#include <utility>

#include "common/abstractions/graphics_context.h"
#include "engine/frame_composer.h"
#include "engine/input_manager.h"
#include "platform/events_manager/events_manager.h"
#include "platform/window/window.h"
#include "presentation/presentation.h"

namespace engine {

Simulation::Simulation(platform::Window& window, platform::EventsManager& eventsManager,
                       std::unique_ptr<common::GraphicsContext> graphicsContext,
                       presentation::Presentation& presentation, FrameComposer& frameComposer,
                       InputManager& inputManager) noexcept
  : _window(window), _eventsManager(eventsManager), _presentation(presentation),
    _frameComposer(frameComposer), _graphicsContext(std::move(graphicsContext)),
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

    _graphicsContext->waitCompleteExecution();

    _presentation.beginFrame(&frameInfo);
    update(frameInfo);
    if (frameInfo.shouldRender) {
      _frameComposer.renderLayer(*_graphicsContext, {}, deltaTime);
    }
    _presentation.endFrame();
  }
}

void Simulation::update(float deltaTime) {}

void Simulation::update(const presentation::FrameInfo& frameInfo) {}

}  // namespace engine
