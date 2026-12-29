#pragma once

#include <cstdint>

#include "presentation/present_resources.h"

namespace presentation {

class PresentationPlugin {
public:
  virtual ~PresentationPlugin() = default;

  virtual uint32_t acquireNextImage() = 0;

  virtual void present() const = 0;

  virtual PresentResources getPresentResources() = 0;
};

}  // namespace presentation
