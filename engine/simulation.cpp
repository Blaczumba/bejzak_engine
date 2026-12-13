#include "engine/simulation.h"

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
  while (!_window.shouldClose()) {
    _eventsManager.pollEvents();
    if (!_presentation.pollActionsAndEvents()) {
      continue;
    }

    const float deltaTime = _timer.tick();
    update(deltaTime);

    _graphicsContext->waitCompleteExecution();
    if (_presentation.beginFrame()) {
      _frameComposer.renderLayer(*_graphicsContext, {}, deltaTime);
    }
    _presentation.endFrame();
  }
}

void Simulation::update(float deltaTime) {}

}  // namespace engine
