#include "engine/frame_composer_xr.h"

#include "engine/frame_composer.h"
#include "graphics/rendering_context.h"
#include "presentation/layer_composer_xr.h"

namespace engine {

FrameComposerXr::FrameComposerXr(presentation::LayerComposerXr& layerComposer) noexcept
  : _layerComposer(layerComposer) {}

void FrameComposerXr::renderLayer(
    graphics::RenderingContext& context, const LayerInfo& layerInfo, float deltaTime) {
  _layerComposer.renderProjectionLayer([&] {
    context.draw();
  });
}

}  // namespace engine
