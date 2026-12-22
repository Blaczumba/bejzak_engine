#pragma once

#include <memory>
#include <typeindex>

#include "common/abstractions/presentation_plugin.h"
#include "platform/system.h"
#include "presentation/presentation.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace presentation {

class NativeSwapchainPresentation : public Presentation {
public:
  NativeSwapchainPresentation(
      const platform::System& system, common::PresentationPlugin& presentationPlugin);

  engine::PresentationGraphicsCommunication& getPresentationGraphicsCommunicationLayer() override;

  bool pollActionsAndEvents() override;

  void beginFrame(FrameInfo* frameInfo) override;

  void endFrame() override;

private:
  const void* registerActionImpl(std::type_index index) override {
    return nullptr;
  }

  const platform::System& _system;
  common::PresentationPlugin& _presentationPlugin;
  std::shared_ptr<engine::PresentationGraphicsCommunication> _communicationLayer;
};

}  // namespace presentation
