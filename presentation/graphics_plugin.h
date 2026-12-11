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

  virtual std::unique_ptr<common::GraphicsContext> createGraphicsContext(
      const platform::System& system,
      engine::PresentationGraphicsCommunication& cummunicationLayer) = 0;
};

}  // namespace presentation
