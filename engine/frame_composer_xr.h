#pragma once

#include "common/abstractions/graphics_context.h"
#include "engine/frame_composer.h"
#include "presentation/layer_composer_xr.h"

namespace engine {

class FrameComposerXr final : public FrameComposer {
public:
  FrameComposerXr(presentation::LayerComposerXr& layerComposer) noexcept;

  void renderLayer(
      common::GraphicsContext& context, const LayerInfo& layerInfo, float deltaTime) override;

private:
  presentation::LayerComposerXr& _layerComposer;
};

}  // namespace engine
