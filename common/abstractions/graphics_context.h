#pragma once

#include "common/abstractions/asset_manager.h"
#include "common/abstractions/contexts.h"

namespace common {

class GraphicsContext {
public:
  virtual ~GraphicsContext() = default;

  virtual void draw() = 0;

  virtual void initializeResources() = 0;

  virtual AssetManager* getAssetManager() = 0;

  virtual void waitCompleteExecution() const = 0;

  virtual void createPresentingResources(const PresentResources& presentResources) = 0;

  virtual void waitDeviceIdle() const = 0;
};

}  // namespace common
