#pragma once

#include "engine/frame_composer.h"
#include "graphics/rendering_context.h"
#include "presentation/layer_composer_xr.h"

namespace engine {

class FrameComposerXr final : public FrameComposer {
public:
  FrameComposerXr(presentation::LayerComposerXr& layerComposer) noexcept;

  void renderLayer(
      graphics::RenderingContext& context, const LayerInfo& layerInfo, float deltaTime) override;

private:
  presentation::LayerComposerXr& _layerComposer;
};

}  // namespace engine
