#pragma once

#include "common/abstractions/graphics_context.h"
#include "common/abstractions/presentation.h"
#include "common/abstractions/presentation_plugin.h"
#include "platform/system.h"
#include "presentation/graphics_plugin.h"

namespace presentation {

class NativeSwapchainPresentation : public common::Presentation {
public:
  NativeSwapchainPresentation(
      const platform::System& system, std::unique_ptr<GraphicsPlugin> graphicsPlugin);

  std::unique_ptr<common::GraphicsContext> createGraphicsContext() override;

  engine::PresentationGraphicsCommunication& getPresentationGraphicsCommunicationLayer() override;

  bool pollActionsAndEvents() override;

  bool beginFrame() override;

  void endFrame() override;

  State getState() const noexcept override;

private:
  const void* registerActionImpl(std::type_index index) override {
    return nullptr;
  }

  const platform::System& _system;
  std::unique_ptr<GraphicsPlugin> _graphicsPlugin;
  common::PresentationPlugin& _presentationPlugin;
  std::shared_ptr<engine::PresentationGraphicsCommunication> _communicationLayer;
};

}  // namespace presentation
