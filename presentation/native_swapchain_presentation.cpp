#include "presentation/native_swapchain_presentation.h"

#include "common/abstractions/presentation_plugin.h"
#include "platform/system.h"
#include "presentation/presentation.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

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

void NativeSwapchainPresentation::beginFrame(FrameInfo* frameInfo) {
  _communicationLayer->setCurrentSwapchainImageIndex(_presentationPlugin.acquireNextImage());
  frameInfo->shouldRender = true;
}

void NativeSwapchainPresentation::endFrame() {
  _presentationPlugin.present();
}

}  // namespace presentation
