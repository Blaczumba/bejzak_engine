#pragma once

#include "graphics/asset_manager.h"
#include "presentation/present_resources.h"

namespace graphics {

class RenderingContext {
public:
  virtual ~RenderingContext() = default;

  virtual void draw() = 0;

  virtual void initializeResources() = 0;

  virtual AssetManager* getAssetManager() = 0;

  virtual void waitCompleteExecution() const = 0;

  virtual void createPresentingResources(
      const presentation::PresentResources& presentResources) = 0;

  virtual void waitDeviceIdle() const = 0;
};

}  // namespace graphics
