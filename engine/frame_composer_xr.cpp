#include "engine/frame_composer_xr.h"

namespace engine {

FrameComposerXr::FrameComposerXr(presentation::LayerComposerXr& layerComposer) noexcept
  : _layerComposer(layerComposer) {}

void FrameComposerXr::renderLayer(
    common::GraphicsContext& context, const LayerInfo& layerInfo, float deltaTime) {
  _layerComposer.renderProjectionLayer([&] {
    context.draw();
  });
}

}  // namespace engine
