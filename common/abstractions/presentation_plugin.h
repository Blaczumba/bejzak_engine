#pragma once

#include <cstdint>

#include "common/abstractions/contexts.h"

namespace common {

class PresentationPlugin {
public:
  virtual ~PresentationPlugin() = default;

  virtual uint32_t acquireNextImage() = 0;

  virtual void present() const = 0;

  virtual common::PresentResources getPresentResources() = 0;
};

}  // namespace common
