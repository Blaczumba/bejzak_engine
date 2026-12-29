#pragma once

#include <memory>

#include "graphics/rendering_context.h"
#include "platform/system.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace presentation {

class GraphicsContext {
public:
  virtual ~GraphicsContext() = default;

  virtual std::unique_ptr<graphics::RenderingContext> createRenderingContext(
      const platform::System& system,
      engine::PresentationGraphicsCommunication& cummunicationLayer) = 0;
};

}  // namespace presentation
