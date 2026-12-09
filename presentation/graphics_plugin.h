#pragma once

#include <cstdint>

#include "common/abstractions/contexts.h"
#include "common/abstractions/presentation_plugin.h"
#include "platform/system.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace presentation {

class GraphicsPlugin {
public:
  virtual ~GraphicsPlugin() = default;

  virtual common::PresentationPlugin& getPresentationPlugin() = 0;

  virtual std::unique_ptr<common::GraphicsContext> createGraphicsContext(
      const platform::System& system,
      std::shared_ptr<engine::PresentationGraphicsCommunication> cummunication) = 0;
};

}  // namespace presentation
