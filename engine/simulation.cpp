#include "engine/simulation.h"

#include "common/abstractions/presentation.h"

namespace engine {

Simulation::Simulation(platform::Window& window, common::Presentation& presentation,
                       FrameComposer& frameComposer, InputManager& inputManager) noexcept
  : _window(window), _presentation(presentation), _frameComposer(frameComposer),
    _graphicsContext(_presentation.createGraphicsContext()), _inputManager(inputManager) {}

void Simulation::run() {
  while (!_window.shouldClose()) {
    _window.pollEvents();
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
