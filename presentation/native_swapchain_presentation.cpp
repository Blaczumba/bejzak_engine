#include "presentation/native_swapchain_presentation.h"

#include "presentation/graphics_plugin.h"

namespace presentation {

NativeSwapchainPresentation::NativeSwapchainPresentation(
    const platform::System& system, common::PresentationPlugin& presentationPlugin)
  : _system(system), _presentationPlugin(presentationPlugin),
    _communicationLayer(engine::PresentationGraphicsCommunication::create(1)) {}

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

presentation::Presentation::State NativeSwapchainPresentation::getState() const noexcept {
  return presentation::Presentation::State::READY;
}

}  // namespace presentation
