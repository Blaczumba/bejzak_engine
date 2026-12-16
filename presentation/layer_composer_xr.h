#pragma once

#include <functional>

namespace presentation {

class LayerComposerXr {
public:
  virtual void renderProjectionLayer(std::function<void()>&& renderingLogic) = 0;
};

}  // namespace presentation
