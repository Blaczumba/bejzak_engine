#include "presentation/native_swapchain_presentation.h"

#include "presentation/graphics_plugin.h"
#include "vulkan/graphics_context/graphics_context.h"

namespace presentation {

NativeSwapchainPresentation::NativeSwapchainPresentation(
    const engine::System& system, std::unique_ptr<GraphicsPlugin> graphicsPlugin)
  : _system(system), _graphicsPlugin(std::move(graphicsPlugin)),
    _presentationPlugin(_graphicsPlugin->getPresentationPlugin()),
    _communicationLayer(engine::PresentationGraphicsCommunication::create(1)) {}

std::unique_ptr<common::GraphicsContext> NativeSwapchainPresentation::createGraphicsContext() {
  return _graphicsPlugin->createGraphicsContext(_system, _communicationLayer);
}

engine::PresentationGraphicsCommunication&
NativeSwapchainPresentation::getPresentationGraphicsCommunicationLayer() {
  return *_communicationLayer;
}

bool NativeSwapchainPresentation::pollActionsAndEvents() {
  return true;
}

bool NativeSwapchainPresentation::beginFrame() {
  _communicationLayer->setCurrentSwapchainImageIndex(_presentationPlugin.acquireNextImage());
  return true;
}

void NativeSwapchainPresentation::endFrame() {
  _presentationPlugin.present();
}

common::Presentation::State NativeSwapchainPresentation::getState() const noexcept {
  return common::Presentation::State::READY;
}

}  // namespace presentation
